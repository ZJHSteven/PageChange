#include "PhotoSensor.h"

#include <Arduino.h>

PhotoSensor::PhotoSensor(uint8_t pin, bool activeLow, unsigned long debounceMs)
    : pin_(pin), activeLow_(activeLow), debounceMs_(debounceMs) {}

void PhotoSensor::begin() {
  pinMode(pin_, INPUT_PULLUP);
  const bool initialActive = normalizeLevel(digitalRead(pin_));
  currentActive_ = initialActive;
  pendingActive_ = initialActive;
  lastStableActive_ = initialActive;
  lastChangeTime_ = millis();
}

void PhotoSensor::update() {
  const bool rawActive = normalizeLevel(digitalRead(pin_));

  if (rawActive != pendingActive_) {
    pendingActive_ = rawActive;
    lastChangeTime_ = millis();
  }

  const unsigned long now = millis();
  if ((now - lastChangeTime_) < debounceMs_) {
    return;
  }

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
