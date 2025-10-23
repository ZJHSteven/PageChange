#include "PhotoSensor.h"

#include <Arduino.h>

PhotoSensor::PhotoSensor(uint8_t pin, bool activeLow, unsigned long debounceMs)
    : pin_(pin), activeLow_(activeLow), debounceMs_(debounceMs) {}

void PhotoSensor::begin() {
  pinMode(pin_, INPUT_PULLUP);
  // 读取第一次状态作为稳定状态基准，避免由于初始电平导致的误判。
  const bool initialActive = normalizeLevel(digitalRead(pin_));
  currentActive_ = initialActive;
  pendingActive_ = initialActive;
  lastStableActive_ = initialActive;
  // 使用当前毫秒计数初始化时间戳，方便后续消抖。
  lastChangeTime_ = millis();
}

void PhotoSensor::update() {
  // 每次循环都读取一次原始电平，并立即根据配置转换为“是否触发”的语义。
  const bool rawActive = normalizeLevel(digitalRead(pin_));

  // 若发现电平发生变化，记录潜在的新状态，并刷新时间戳开始计时。
  if (rawActive != pendingActive_) {
    pendingActive_ = rawActive;
    lastChangeTime_ = millis();
  }

  // 若状态稳定时间尚未超过设定的消抖阈值，则暂时不确认状态变化。
  const unsigned long now = millis();
  if ((now - lastChangeTime_) < debounceMs_) {
    return;
  }

  // 当状态稳定足够长时间，正式确认状态切换，并生成对应的“触发/释放”事件。
  if (pendingActive_ != currentActive_) {
    lastStableActive_ = currentActive_;
    currentActive_ = pendingActive_;

    if (!lastStableActive_ && currentActive_) {
      triggerEvent_ = true;
    } else if (lastStableActive_ && !currentActive_) {
      releaseEvent_ = true;
    }
  }
}

bool PhotoSensor::isActive() const {
  return currentActive_;
}

bool PhotoSensor::hasReleaseEvent() const {
  return releaseEvent_;
}

void PhotoSensor::consumeReleaseEvent() {
  releaseEvent_ = false;
}

bool PhotoSensor::hasTriggerEvent() const {
  return triggerEvent_;
}

void PhotoSensor::consumeTriggerEvent() {
  triggerEvent_ = false;
}

bool PhotoSensor::normalizeLevel(int rawLevel) const {
  const bool rawHigh = (rawLevel == HIGH);
  return activeLow_ ? !rawHigh : rawHigh;
}
