# AGENTS 变更记录

## 2025-10-23

- feat(config): 新增 `include/HardwareConfig.h` 集中管理光电传感器、电机、串口等硬件常量，方便初学者快速调整引脚与参数。
- feat(diagnostics): 引入 `include/Diagnostics.h` 与 `src/Diagnostics.cpp`，提供统一的串口日志、错误与停机处理接口。
- feat(sensor): 封装 `PhotoSensor`（`include/PhotoSensor.h`/`src/PhotoSensor.cpp`），实现光电传感器的消抖、状态查询与边沿事件管理。
- feat(motor): 新增 `MotorDriver` 模块，封装 L298N 电机启停逻辑与运行时长控制。
- feat(app): 重写 `src/main.cpp`，构建基于状态机的送纸流程，串联传感器、日志、电机模块并加入超时保护。
- docs(comments): 在关键源文件中补充教学向中文行内注释，帮助初学者理解状态机、消抖与 PWM 控制实现细节。
- refactor(app): 根据用户要求改写为单文件简化版 `src/main.cpp`，直接在循环内处理光电信号与定时停机，保留详尽教学注释。
- chore(cleanup): 删除模块化头文件与源文件，项目回归最小可运行单文件结构，便于初学者理解。
