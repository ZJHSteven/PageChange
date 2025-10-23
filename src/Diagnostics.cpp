#include "Diagnostics.h"

#include <Arduino.h>

namespace {

/**
 * @brief 将统一的日志前缀打印到串口。
 *
 * 通过统一的格式 `[时间][级别]` 便于使用串口监视器检索。
 */
void printPrefix(const char* levelTag) {
  const unsigned long now = millis();
  Serial.print('[');
  Serial.print(now);
  Serial.print(F("]["));
  Serial.print(levelTag);
  Serial.print(F("] "));
}

/**
 * @brief 内部工具函数，用于处理 `__FlashStringHelper*` 字面量。
 *
 * 由于存放在 Flash 的字符串与 RAM 字符串类型不同，拆分为两个重载可避免重复代码。
 */
void printMessage(const __FlashStringHelper* message) {
  Serial.println(message);
}

void printMessage(const char* message) {
  Serial.println(message);
}

}  // namespace

namespace Diagnostics {

void begin(unsigned long baud) {
  Serial.begin(baud);
  while (!Serial) {
    // 在部分兼容板（如 USB CDC）上需要等待串口就绪；对 Blue Pill 则会立即返回。
  }
  // 初始化完成后输出第一条日志，确认串口链路正常。
  logInfo(F("串口日志系统已启动"));
}

void logInfo(const __FlashStringHelper* message) {
  printPrefix("INFO");
  printMessage(message);
}

void logInfo(const char* message) {
  printPrefix("INFO");
  printMessage(message);
}

void logWarn(const __FlashStringHelper* message) {
  printPrefix("WARN");
  printMessage(message);
}

void logWarn(const char* message) {
  printPrefix("WARN");
  printMessage(message);
}

void logError(const __FlashStringHelper* message) {
  printPrefix("ERROR");
  printMessage(message);
}

void logError(const char* message) {
  printPrefix("ERROR");
  printMessage(message);
}

[[noreturn]] void panic(const char* message) {
  printPrefix("PANIC");
  Serial.println(message);
  // flush 可以确保缓冲区数据真正发送到串口，便于在停机前读取错误信息。
  Serial.flush();
  while (true) {
    // 通过 LED 周期性闪烁也可增强可视化提示，此处为了简洁暂未加入。
    delay(1000);
  }
}

void logTimestamp() {
  Serial.print(F("[TIME] "));
  Serial.print(millis());
  Serial.println(F(" ms"));
}

}  // namespace Diagnostics
