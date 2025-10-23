#pragma once

#include <Arduino.h>

#include "HardwareConfig.h"

/**
 * @file PhotoSensor.h
 * @brief 光电开关输入模块，负责消抖、状态判别与边沿事件生成。
 *
 * 模块化动机：
 * - 统一封装主动上拉、反转逻辑等细节，主流程只需关心“当前是否被触发”“是否产生释放事件”等语义。
 * - 便于将来替换为其他类型（霍尔、微动开关等）而仅修改实现，不影响调用者。
 * - 提供事件消费接口（consume），防止主循环重复处理同一边沿。
 */
class PhotoSensor {
 public:
  /**
   * @brief 构造函数。
   *
   * @param pin 传感器信号引脚。
   * @param activeLow 若为 true 表示低电平触发。
   * @param debounceMs 消抖时间，单位毫秒。
   */
  PhotoSensor(uint8_t pin,
              bool activeLow = HardwareConfig::kPhotoSensorActiveLow,
              unsigned long debounceMs = HardwareConfig::kPhotoSensorDebounceMs);

  /**
   * @brief 初始化 GPIO 模式。
   *
   * 使用 `INPUT_PULLUP` 让内部上拉提供参考电位，可避免悬空造成的随机翻转。
   */
  void begin();

  /**
   * @brief 更新内部状态，应在主循环的每一次迭代调用。
   *
   * 函数负责读取原始电平，按照消抖时间确认稳定状态，并记录边沿。
   */
  void update();

  /**
   * @brief 返回当前是否处于“被触发”状态。
   */
  bool isActive() const;

  /**
   * @brief 返回最近一次更新是否捕获到“释放”边沿（从触发→未触发）。
   *
   * 调用者在处理完该事件后，应当调用 `consumeReleaseEvent()` 清除标记。
   */
  bool hasReleaseEvent() const;

  /**
   * @brief 清除释放事件标记，避免重复处理。
   */
  void consumeReleaseEvent();

  /**
   * @brief 返回最近一次更新是否捕获到“触发”边沿（从未触发→触发）。
   *
   * 可用于检测回到起点等场景。
   */
  bool hasTriggerEvent() const;

  /**
   * @brief 清除触发事件标记。
   */
 void consumeTriggerEvent();

 private:
  bool normalizeLevel(int rawLevel) const;

  const uint8_t pin_;
  const bool activeLow_;
  const unsigned long debounceMs_;

  // 以下状态变量用于记录当前的稳定状态、待确认状态以及时间戳，以支持消抖逻辑。
  bool currentActive_{false};
  bool pendingActive_{false};
  bool lastStableActive_{false};
  unsigned long lastChangeTime_{0};

  // 事件标记在被主流程读取并消费后会被重置，确保不会重复触发同一动作。
  bool triggerEvent_{false};
  bool releaseEvent_{false};
};
