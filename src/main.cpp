#include <Arduino.h>

#include "Diagnostics.h"
#include "HardwareConfig.h"
#include "MotorDriver.h"
#include "PhotoSensor.h"

namespace {

/**
 * @brief 全局对象声明为匿名命名空间内的静态存储期变量，确保只在本翻译单元使用。
 */
PhotoSensor g_photoSensor(HardwareConfig::kPhotoSensorPin);
MotorDriver g_motor(HardwareConfig::kMotorPins);

/**
 * @brief 工作流程状态，用枚举避免魔法数字，直观表达当前待处理的步骤。
 */
enum class WorkflowState {
  kWaitForRelease,  ///< 等待光电开关从触发状态释放，准备开始一次送纸。
  kWaitForTrigger   ///< 等待光电开关重新被触发，代表纸张回到起点，可进入下一轮。
};

WorkflowState g_state = WorkflowState::kWaitForRelease;
unsigned long g_stateStartMs = 0;

/**
 * @brief 确保设备上电时光电开关已经被触发，否则提示用户检查。
 *
 * 初始逻辑来源于需求描述：“装在机器起点，上电后应先触发再释放”。若长时间未触发，
 * 极有可能是接线错误或开关故障，需要立即停机排查。
 */
void ensureSensorActiveOnBoot() {
  Diagnostics::logInfo(F("检查光电开关初始状态..."));
  const unsigned long startMs = millis();

  while (!g_photoSensor.isActive()) {
    // 不断刷新传感器状态，以获取最新电平。
    g_photoSensor.update();
    if ((millis() - startMs) > HardwareConfig::kStartupSensorTimeoutMs) {
      Diagnostics::panic("上电后光电开关未触发，请检查定位与接线。");
    }
    // 适当延时降低 CPU 占用，同时与主循环保持一致的节奏。
    delay(HardwareConfig::kMainLoopIntervalMs);
  }

  // 清理初始化过程中可能产生的边沿事件，防止进入主循环后误判。
  g_photoSensor.consumeTriggerEvent();
  g_photoSensor.consumeReleaseEvent();

  Diagnostics::logInfo(F("光电开关已触发，处于初始参考位。"));
}

/**
 * @brief 处理光电开关释放事件：驱动电机送纸。
 */
void handleReleaseEvent() {
  Diagnostics::logInfo(F("检测到光电开关释放，启动送纸电机。"));

  if (g_motor.isRunning()) {
    Diagnostics::logWarn(F("电机仍在运行，忽略重复释放事件。"));
    return;
  }

  g_motor.requestRun(HardwareConfig::kMotorSpeedPercent,
                     HardwareConfig::kMotorRunDurationMs);
}

/**
 * @brief 在等待光电开关重新触发期间执行安全检查。
 *
 * 若超时仍未触发，打印警告提示人工介入，避免无限等待导致设备卡顿。
 */
void monitorReengageTimeout() {
  const unsigned long now = millis();
  if ((now - g_stateStartMs) > HardwareConfig::kSensorReengageTimeoutMs) {
    Diagnostics::logWarn(F("等待光电重新触发超时，请检查纸张是否到位。"));
    g_stateStartMs = now;  // 重置计时，防止持续刷屏。
  }
}

}  // namespace

void setup() {
  Diagnostics::begin(HardwareConfig::kSerialBaudRate);
  Diagnostics::logInfo(F("系统启动，准备初始化硬件..."));

  g_photoSensor.begin();
  g_motor.begin();

  ensureSensorActiveOnBoot();
  g_stateStartMs = millis();

  Diagnostics::logInfo(F("初始化完成，等待光电释放以开始送纸流程。"));
}

void loop() {
  // 定期刷新传感器与电机状态，确保状态机运行。
  g_photoSensor.update();
  g_motor.update();

  switch (g_state) {
    case WorkflowState::kWaitForRelease:
      if (g_photoSensor.hasReleaseEvent()) {
        g_photoSensor.consumeReleaseEvent();
        handleReleaseEvent();
        g_state = WorkflowState::kWaitForTrigger;
        // 记录状态切换时刻，供超时检测使用。
        g_stateStartMs = millis();
      }
      break;

    case WorkflowState::kWaitForTrigger:
      if (g_photoSensor.hasTriggerEvent()) {
        g_photoSensor.consumeTriggerEvent();
        Diagnostics::logInfo(F("光电开关重新触发，流程复位完毕。"));
        g_state = WorkflowState::kWaitForRelease;
        // 记录回到起点后的时间，为下一次释放做准备。
        g_stateStartMs = millis();
      } else {
        monitorReengageTimeout();
      }
      break;
  }

  // 為防止极端情况下事件未被消费，额外清理一次，避免卡死。
  if (g_state == WorkflowState::kWaitForRelease && g_photoSensor.hasTriggerEvent()) {
    // 在等待释放阶段收到触发事件说明状态已准备好，可直接清零避免重复进入。
    g_photoSensor.consumeTriggerEvent();
  }
  if (g_state == WorkflowState::kWaitForTrigger && g_photoSensor.hasReleaseEvent()) {
    // 同理，等待触发阶段若再次收到释放事件可视为干扰信号，清除后重新等待。
    g_photoSensor.consumeReleaseEvent();
  }

  // 统一的循环间隔控制，兼顾响应速度与 CPU 占用。
  delay(HardwareConfig::kMainLoopIntervalMs);
}
