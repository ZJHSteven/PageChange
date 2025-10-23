#pragma once

#include <Arduino.h>

/**
 * @file HardwareConfig.h
 * @brief 针对单轴送纸装置的硬件管脚与运行参数集中定义。
 *
 * 设计说明：
 * 1. 将硬件相关的常量集中放在独立头文件里，便于初学者在同一位置完成硬件适配，避免散落在多个源文件难以维护。
 * 2. 所有常量均使用 constexpr，编译期即可确定，既可提高性能，也能在编译阶段发现拼写错误。
 * 3. 不同 STM32F103C8 开发板的丝印略有差异，实际引脚请按照手上开发板核对后再修改本文件。
 */
namespace HardwareConfig {

/**
 * @brief NPN 常开型光电开关信号引脚。
 *
 * 默认示例使用 PA0 作为数字输入脚。如果实际接线不同，可自行修改为对应 Arduino 核心中的引脚名称，
 * 例如 PB5、PC13 等。建议选择具备上拉/下拉能力的普通 GPIO，避免与 SWD、USB 等功能脚冲突。
 */
constexpr uint8_t kPhotoSensorPin = PA0;

/**
 * @brief 光电开关是否为低电平代表“被触发”。
 *
 * NPN 常开（NO）光电开关在未感应时输出悬空 / 高电平，在感应目标后内部三极管导通将信号线拉低，
 * 因此此处默认 true。若使用的是 PNP 或者常闭型号，可改为 false。
 */
constexpr bool kPhotoSensorActiveLow = true;

/**
 * @brief 光电输入的抗抖动时间（毫秒）。
 *
 * 机械安装或干扰可能导致信号在状态切换时抖动，通过简单的时间滤波减少误触发。
 * 10~20ms 对大多数光电传感器足够，如需极高响应速度可酌情降低。
 */
constexpr unsigned long kPhotoSensorDebounceMs = 15UL;

/**
 * @brief L298N 驱动模块与步进/直流电机的引脚封装。
 *
 * L298N 通常需要 IN1、IN2 控制方向，ENA 控制 PWM 速度。为了便于扩展，此处使用结构体统一传递。
 * 注意：ENA 必须接到支持 PWM (analogWrite) 的引脚。
 */
struct MotorPins {
  uint8_t in1;
  uint8_t in2;
  uint8_t enable;
};

/**
 * @brief 默认电机引脚映射。
 *
 * - IN1 → PB0
 * - IN2 → PB1
 * - ENA → PA8 (TIM1_CH1，支持 PWM)
 *
 * 如果你将电机驱动接到不同引脚，请修改此结构体的成员值。
 */
constexpr MotorPins kMotorPins{PB0, PB1, PA8};

/**
 * @brief 电机运行的目标持续时间（毫秒）。
 *
 * 当检测到光电开关从“被触发”转为“释放”时，驱动电机的持续时间。
 * 初始值 1500ms 仅为示例，实际项目应通过试运行调整。
 */
constexpr unsigned long kMotorRunDurationMs = 1500UL;

/**
 * @brief 电机 PWM 占空比（百分比）。
 *
 * L298N 模块需要一定的 PWM 占空比才能带动负载。对大多数 12V 小电机，60~80% 是比较温和的起步值。
 * 如果出现打滑或力矩不足，可逐渐上调；若噪声和震动较大，可适当降低。
 */
constexpr uint8_t kMotorSpeedPercent = 70U;

/**
 * @brief 主循环的最小迭代间隔（毫秒）。
 *
 * 主循环通过 delay 实现简单的节拍控制，防止无谓占用 CPU。5ms 足够检测人手操作的光电开关。
 */
constexpr unsigned long kMainLoopIntervalMs = 5UL;

/**
 * @brief 串口波特率。
 *
 * 统一放置在配置文件中便于快速调整，同时确保错误日志、调试信息输出一致。
 */
constexpr unsigned long kSerialBaudRate = 115200UL;

/**
 * @brief 传感器在上电后允许保持触发状态的最长时间（毫秒）。
 *
 * 用于检测传感器是否损坏或接线错误。例如上电后 5 秒内仍保持触发代表可能卡死。
 */
constexpr unsigned long kStartupSensorTimeoutMs = 5000UL;

/**
 * @brief 电机在一次运行结束后，等待传感器重新触发的超时时间（毫秒）。
 *
 * 如果超过该时间仍未重新触发，说明纸张未归位，可打印错误日志提示人工干预。
 */
constexpr unsigned long kSensorReengageTimeoutMs = 8000UL;

}  // namespace HardwareConfig
