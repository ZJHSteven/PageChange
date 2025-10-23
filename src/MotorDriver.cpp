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
  pinMode(pins_.in1, OUTPUT);
  pinMode(pins_.in2, OUTPUT);
  pinMode(pins_.enable, OUTPUT);
  stop();
}

void MotorDriver::requestRun(uint8_t speedPercent, unsigned long durationMs) {
  if (durationMs == 0) {
    stop();
    Diagnostics::logWarn(F("收到 0ms 运行请求，已直接停机"));
    return;
  }

  applyDirectionForward();
  applyPwm(speedPercent);
  running_ = true;
  stopDeadlineMs_ = millis() + durationMs;

  Diagnostics::logInfo(F("电机开始运行"));
}

void MotorDriver::update() {
  if (!running_) {
    return;
  }

  const unsigned long now = millis();
  if (static_cast<long>(now - stopDeadlineMs_) >= 0) {
    stop();
    Diagnostics::logInfo(F("电机运行时间到，已自动停机"));
  }
}

void MotorDriver::stop() {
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
  digitalWrite(pins_.in1, HIGH);
  digitalWrite(pins_.in2, LOW);
}

void MotorDriver::applyPwm(uint8_t speedPercent) const {
  analogWrite(pins_.enable, percentToPwm(speedPercent));
}
