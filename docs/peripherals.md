# 外设封装与模式

## 1. UART

接口：`BSP/Inc/iuart.hpp`  
实现：`UartF103`（`BSP/Src/board_f103.cpp`）

| 模式 | 实现 | 适用场景 |
|---|---|---|
| 阻塞写 | `HAL_UART_Transmit` | 日志、短命令、初始化阶段 |
| 中断读 | `HAL_UART_Receive_IT` + 128B 环形缓冲 | 命令输入、变长数据、低/中波特率 |
| DMA | 未实现 | 高波特率、大块数据；可作为后续扩展 |

当前验证方式：

- PA9 与 PA10 短接回环。
- Ozone 看 `g_uart_rx_count` 是否每秒增加。

## 2. CAN

接口：`BSP/Inc/ican.hpp`  
实现：`CanF103`

| 模式 | 实现 | 适用场景 |
|---|---|---|
| 阻塞发送 | `HAL_CAN_AddTxMessage` + 空邮箱等待超时 | 控制命令、低频报文 |
| 中断/轮询接收 | RX FIFO0 + 8 帧环形缓冲 | 电机反馈、传感器报文 |
| Loopback | `CAN_MODE_LOOPBACK` | 无收发器自测 |
| DMA | bxCAN 不支持数据 DMA | 不适用 |

当前验证方式：

- `CanTask` 每 100ms 发 `0x123`。
- Ozone 看 `g_can_tx_count` 与 `g_can_rx_count` 增加。

真实总线需要：

- SN65HVD230（3.3V）或带电平转换的收发器。
- 两端 120Ω 终端电阻。
- 共地、CANH/CANL 双绞线。

## 3. I2C

接口：`BSP/Inc/ii2c.hpp`  
实现：`I2cF103`

| 模式 | 实现 | 适用场景 |
|---|---|---|
| 阻塞读写 | `HAL_I2C_Master_Transmit/Receive` | 初始化、WHO_AM_I、短寄存器 |
| 中断读 | `HAL_I2C_Master_Receive_IT` + 回调 | 传感器数据、避免长时间阻塞 |
| DMA | 未实现 | 大块数据；F1 上需注意 DMA 通道和时序 |

当前验证方式：

- 写 `0x75`，中断读 1 字节。
- Ozone 看 `g_i2c_async_status = 0`、`g_i2c_async_who = 104 (0x68)`。

## 4. GPIO / 延时

- `IGpio`：LED 翻转，PC13。
- `IDelay`：`HAL_Delay`，仅用于初始化和简单测试；FreeRTOS 任务内应使用 `vTaskDelay`。

## 5. 统一错误处理

- 所有接口返回 `Status`。
- HAL 的 `HAL_TIMEOUT/HAL_BUSY/HAL_ERROR` 映射为 `Timeout/Busy/HardwareFault/I2cNack`。
- 调用方记录错误码，不静默继续。

## 6. 适用场景总结

- 短、低频、初始化：阻塞。
- 事件驱动、低/中速：中断 + 环形缓冲。
- 高吞吐、大块数据：DMA（当前未实现，作为扩展）。
- CAN 经典外设：阻塞发送 + 中断接收，不用 DMA。
