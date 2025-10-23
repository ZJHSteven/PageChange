#include <Arduino.h>

// ---------------------------------------------------------------------------
// 引脚定义：根据实际接线修改下面的常量即可
// ---------------------------------------------------------------------------
const uint8_t PIN_PHOTO_SENSOR = PA0;  // 光电传感器信号脚，NPN 常开 → 遮挡时输出低电平
const uint8_t PIN_MOTOR_IN1 = PB0;     // L298N IN1：控制电机方向
const uint8_t PIN_MOTOR_IN2 = PB1;     // L298N IN2：控制电机方向
const uint8_t PIN_MOTOR_ENA = PA8;     // L298N ENA：需接到支持 PWM 的引脚

// ---------------------------------------------------------------------------
// 行为参数：可以按实验结果调整，初学者推荐先保守设置
// ---------------------------------------------------------------------------
const unsigned long MOTOR_RUN_DURATION_MS = 10000UL;  // 固定运行 10 秒，可微调纸张长度
const uint8_t MOTOR_SPEED_PERCENT = 70;               // PWM 占空比百分比，避免大电流冲击
const bool SENSOR_ACTIVE_LOW = true;                  // NPN 常开 → 低电平表示被遮挡

// ---------------------------------------------------------------------------
// 状态变量：记录流程进度
// ---------------------------------------------------------------------------
bool g_hasSeenInitialBlock = false;         // 是否已经看到第一次遮挡（对齐零点）
bool g_motorRunning = false;                // 电机是否正在运行
bool g_cycleFinished = false;               // 是否已经完成本轮送纸流程
unsigned long g_motorStopDeadline = 0UL;    // 计划停机的时间戳

// ---------------------------------------------------------------------------
// 工具函数
// ---------------------------------------------------------------------------

/**
 * @brief 将百分比占空比映射到 analogWrite 需要的 0-255 数值。
 *        说明：STM32 Arduino 内部同样使用 8 位分辨率，对初学者友好。
 */
uint8_t percentToPwm(uint8_t percent) {
  if (percent > 100) {
    percent = 100;
  }
  return static_cast<uint8_t>((percent * 255UL) / 100UL);
}

/**
 * @brief 读取光电传感器是否被遮挡。
 *        如果是 NPN 常开型号，遮挡时输出低电平，因此需要做逻辑翻转。
 */
bool isSensorBlocked() {
  const int rawLevel = digitalRead(PIN_PHOTO_SENSOR);
  const bool isHigh = (rawLevel == HIGH);
  return SENSOR_ACTIVE_LOW ? !isHigh : isHigh;
}

/**
 * @brief 启动电机：设置方向为“向前”并写入 PWM。
 */
void startMotor() {
  digitalWrite(PIN_MOTOR_IN1, HIGH);  // 约定向前方向：IN1 高、IN2 低
  digitalWrite(PIN_MOTOR_IN2, LOW);
  analogWrite(PIN_MOTOR_ENA, percentToPwm(MOTOR_SPEED_PERCENT));

  g_motorRunning = true;
  g_motorStopDeadline = millis() + MOTOR_RUN_DURATION_MS;
}

/**
 * @brief 停止电机：拉低控制脚并清空 PWM，避免发热。
 */
void stopMotor() {
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  analogWrite(PIN_MOTOR_ENA, 0);

  g_motorRunning = false;
}

// ---------------------------------------------------------------------------
// Arduino 生命周期
// ---------------------------------------------------------------------------
void setup() {
  // 1. 设置引脚模式：光电使用内部上拉，L298N 引脚为输出
  pinMode(PIN_PHOTO_SENSOR, INPUT_PULLUP);
  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  pinMode(PIN_MOTOR_ENA, OUTPUT);

  // 2. 上电时立刻关闭电机，避免模块上电瞬间抖动。
  stopMotor();
}

void loop() {
  const unsigned long now = millis();
  const bool blocked = isSensorBlocked();

  // 步骤 A：等待第一次遮挡，确认打印头（或挡片）已经压在光电开关上。
  if (!g_hasSeenInitialBlock) {
    if (blocked) {
      g_hasSeenInitialBlock = true;  // 记录零点，用于判断下一次释放
    }
    delay(5);  // 节流，避免无意义的高速轮询
    return;
  }

  // 步骤 B：如已完成流程，只需确保电机停转并保持监听。
  if (g_cycleFinished) {
    if (g_motorRunning && static_cast<long>(now - g_motorStopDeadline) >= 0) {
      stopMotor();
    }
    delay(5);
    return;
  }

  // 步骤 C：在看到挡片离开（释放）后，立即启动电机送纸。
  if (!g_motorRunning && !blocked) {
    startMotor();
  }

  // 步骤 D：到达预定时长后停止电机，标记流程结束。
  if (g_motorRunning && static_cast<long>(now - g_motorStopDeadline) >= 0) {
    stopMotor();
    g_cycleFinished = true;
  }

  // 统一延时，既能抑制抖动，又能保持响应速度。
  delay(5);
}
