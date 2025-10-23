#include "MotorDriver.h"

#include <Arduino.h>

namespace {

/**
 * @brief 将 0-100 的百分比映射到 0-255 的 PWM 占空比。
 */
uint8_t percentToPwm(uint8_t percent) {
  percent = percent > 100 ? 100 : percent;
  return static_cast<uint8_t>((percent * 255UL) / 100UL);
}

}  // namespace

MotorDriver::MotorDriver(const HardwareConfig::MotorPins& pins) : pins_(pins) {}

void MotorDriver::begin() {
  // 配置所有 L298N 控制脚为输出模式，防止上电后浮空导致误动作。
  pinMode(pins_.in1, OUTPUT);
  pinMode(pins_.in2, OUTPUT);
  pinMode(pins_.enable, OUTPUT);
  // 通过 stop() 保证上电后立即停止电机，形成可预测的初始状态。
  stop();
}

void MotorDriver::requestRun(uint8_t speedPercent, unsigned long durationMs) {
  if (durationMs == 0) {
    stop();
    Diagnostics::logWarn(F("收到 0ms 运行请求，已直接停机"));
    return;
  }

  // 送纸任务只需要一个方向，先强制设置为正向；如需回退可在此扩展。
  applyDirectionForward();
  // 将百分比占空比转换为 0-255 的 PWM 数值并写入 ENA。
  applyPwm(speedPercent);
  // 标记为运行状态，并计算出停止的绝对时间点，便于 update() 轮询。
  running_ = true;
  stopDeadlineMs_ = millis() + durationMs;

  Diagnostics::logInfo(F("电机开始运行"));
}

void MotorDriver::update() {
  if (!running_) {
    return;
  }

  const unsigned long now = millis();
  // 使用 (now - stopDeadlineMs_) 的符号判断是否超时，避免 millis() 溢出导致的比较问题。
  if (static_cast<long>(now - stopDeadlineMs_) >= 0) {
    stop();
    Diagnostics::logInfo(F("电机运行时间到，已自动停机"));
  }
}

void MotorDriver::stop() {
  // 拉低 IN1/IN2 同时关闭 PWM，占空比置零可减少电路发热。
  digitalWrite(pins_.in1, LOW);
  digitalWrite(pins_.in2, LOW);
  analogWrite(pins_.enable, 0);
  running_ = false;
  stopDeadlineMs_ = 0;
}

bool MotorDriver::isRunning() const {
  return running_;
}

void MotorDriver::applyDirectionForward() const {
  // L298N 正向驱动：IN1=HIGH, IN2=LOW；若希望反向，可在调用端交换这两个电平。
  digitalWrite(pins_.in1, HIGH);
  digitalWrite(pins_.in2, LOW);
}

void MotorDriver::applyPwm(uint8_t speedPercent) const {
  // analogWrite 会调用对应定时器产生 PWM 波形，实际频率由核心库决定。
  analogWrite(pins_.enable, percentToPwm(speedPercent));
}
