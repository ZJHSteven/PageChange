#pragma once

#include <Arduino.h>

/**
 * @file Diagnostics.h
 * @brief 简单的统一日志与故障处理接口。
 *
 * 设计要点：
 * - 将串口输出、错误处理集中到一个模块，避免在业务逻辑里散布 `Serial.print` 语句，便于今后替换为更完整的日志系统。
 * - 提供 Info / Warn / Error 等分级接口，新手可以从日志文字快速理解当前状态。
 * - 提供 `panic` 在遇到不可恢复硬件故障时阻塞主循环，防止设备继续运行造成损坏。
 */
namespace Diagnostics {

/**
 * @brief 初始化串口日志系统。
 *
 * @param baud 波特率，默认值建议从 HardwareConfig::kSerialBaudRate 传入。
 */
void begin(unsigned long baud);

/**
 * @brief 输出普通提示信息（INFO 级别）。
 */
void logInfo(const __FlashStringHelper* message);
void logInfo(const char* message);

/**
 * @brief 输出警告信息（WARN 级别），用于提示潜在风险。
 */
void logWarn(const __FlashStringHelper* message);
void logWarn(const char* message);

/**
 * @brief 输出错误信息（ERROR 级别），用于记录异常或故障。
 */
void logError(const __FlashStringHelper* message);
void logError(const char* message);

/**
 * @brief 输出致命错误并停机。
 *
 * 通过在串口连续输出错误描述并进入无限循环，让维护人员能够察觉到不可恢复的问题。
 */
[[noreturn]] void panic(const char* message);

/**
 * @brief 辅助函数：格式化时间戳（毫秒）并输出。
 *
 * 便于在日志中记录相对于上电的时间，帮助排查时序问题。
 */
void logTimestamp();

}  // namespace Diagnostics
