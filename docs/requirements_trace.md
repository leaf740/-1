# 作业要求对应表

| 要求 | 实现位置 | 证据/说明 |
|---|---|---|
| 1. 封装 UART/USART、CAN、I2C | `BSP/Inc/iuart.hpp`、`ican.hpp`、`ii2c.hpp`；`BSP/Src/board_f103.cpp` | UART 阻塞写+中断读；CAN 阻塞发+接收；I2C 阻塞+中断读 |
| 2. 所购物资封装 | `Modules/Inc/mpu6050.hpp`、`Modules/Src/mpu6050.cpp` | MPU6050 初始化、更新、数据读取、错误码 |
| 3. 模块化、高扩展性 | `Application/`、`BSP/`、`Modules/` | App 不包含 HAL；换板只改 `BSP/Src` |
| 4. C++17 分层 | `CMakeLists.txt`、目录结构 | C++17、虚接口、`Status`、无异常 |
| 5. FreeRTOS 任务划分 | `Application/Src/app_main.cpp`、`docs/tasks.md` | 5 个任务，优先级/周期/栈/通信表 |
| 6. 统一错误码与日志 | `Core/Inc/error.hpp`、`Core/Inc/log.hpp` | `Status/ErrCode`、`ILogSink`、`LOG_*` |
| 7. 初始化/超时/校验失败明确返回 | 所有 BSP/Module 接口 | 返回 `Status`；CAN/UART/I2C 超时映射错误码 |
| 8. 第二块 STM32 最小移植 | `port/f411/`、`docs/porting.md` | F411 UART+TIM 模板；**未实测** |

## 当前完成度

- 主板 F103：UART/CAN/I2C/FreeRTOS/MPU6050 已实现并大部分验证。
- CAN Loopback：已验证 `g_can_tx_count` / `g_can_rx_count`。
- MPU6050：已验证合加速度约 1g。
- UART 中断回环、I2C 中断 WHO_AM_I：代码已实现，最终截图待补。
- F411：模板和步骤已准备，等待实际上电验证。

## 答辩建议展示顺序

1. 目录与分层依赖。
2. `grep` 证明 Application/Modules/BSP Inc 无 HAL。
3. UART 三种模式说明，现场回环。
4. I2C 读 MPU6050 数据。
5. CAN Loopback 计数。
6. FreeRTOS 任务表与栈/优先级理由。
7. F411 最小移植演示（硬件到货后）。
8. 错误注入：拔传感器、坏帧、超时。
