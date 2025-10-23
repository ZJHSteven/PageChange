#pragma once

#include <Arduino.h>

#include "HardwareConfig.h"
#include "Diagnostics.h"

/**
 * @file MotorDriver.h
 * @brief L298N 电机驱动封装，负责方向控制与定时停止。
 *
 * 设计考虑：
 * - L298N 支持双向驱动，但当前需求仅需单向送纸。依然保留方向接口，方便未来扩展为回退功能。
 * - 通过 `requestRun` 在指定时间段内运行，避免主循环里出现长时间 delay，保持程序响应能力。
 * - 使用百分比表示 PWM 占空比，对初学者更直观。
 */
class MotorDriver {
 public:
  /**
   * @brief 构造函数。
   *
   * @param pins L298N 引脚布局。
   */
  explicit MotorDriver(const HardwareConfig::MotorPins& pins);

  /**
   * @brief 初始化 GPIO 模式并关闭电机。
   */
  void begin();

  /**
   * @brief 以预设方向与占空比启动电机，并在指定时长后自动停止。
   *
   * @param speedPercent 占空比（0-100），会在函数内部限制范围。
   * @param durationMs 运行时长（毫秒）。若传入 0 将立即停止。
   */
  void requestRun(uint8_t speedPercent, unsigned long durationMs);

  /**
   * @brief 主循环中周期调用，用于检查是否到期并执行停机。
   */
  void update();

  /**
   * @brief 手动立即停机。
   */
  void stop();

  /**
   * @brief 当前是否正在运行。
   */
  bool isRunning() const;

 private:
  void applyDirectionForward() const;
  void applyPwm(uint8_t speedPercent) const;

  HardwareConfig::MotorPins pins_;
  // 运行状态标记与计划停机时间戳配合 update() 实现“定时停止”。
  bool running_{false};
  unsigned long stopDeadlineMs_{0};
};
