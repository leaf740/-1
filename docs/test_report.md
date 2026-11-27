# 测试记录

## 1. 构建

```text
cmake --preset Debug
cmake --build --preset Debug
```

结果：**0 errors**

最近一次构建占用：

```text
RAM:   13920 B / 20 KB   67.97%
FLASH: 46696 B / 64 KB   71.25%
```

## 2. LED / FreeRTOS

| 项目 | 结果 | 说明 |
|---|---|---|
| 编译 | 通过 | 0 errors |
| 下载 | 通过 | J-Link + Ozone |
| 调度器 | 通过 | `CPU running`，任务计数增加 |
| LED | 通过 | `BlinkTask` 每 500ms 翻转，1 Hz 完整周期 |
| 任务创建 | 通过 | `g_can_task_created = 1`，各任务运行 |

## 3. CAN Loopback

| 项目 | 结果 |
|---|---|
| CAN 初始化 | 通过，`g_can_init_err = 0` |
| 发送 | 通过，`g_can_tx_count = 393` |
| 接收 | 通过，`g_can_rx_count = 392` |
| Loopback | 通过，无需收发器 |

发送与接收差 1 帧，属于最后一帧仍在 FIFO/发送过程中的正常现象。

## 4. MPU6050 / I2C

| 项目 | 结果 |
|---|---|
| WHO_AM_I | 通过，初始化无错误 |
| 阻塞读 | 通过，`g_imu_err = 0` |
| 加速度 | `ax=8813 mg, ay=603 mg, az=-3888 mg` |
| 合加速度 | `sqrt(8.813²+0.603²+(-3.888)²) ≈ 9.65 m/s² ≈ 0.98g` |
| 结论 | 数据有效，Z 轴方向取决于模块安装姿态 |

> `az` 不是固定 9806，因为板子不是水平放置；合加速度接近 1g 即正常。

## 5. UART

| 项目 | 结果 |
|---|---|
| 阻塞发送 | 代码已实现 |
| 中断接收 | 代码已实现，PA9-PA10 回环待最终截图 |
| 串口物理链路 | USB-TTL 模块故障，最终串口截图待补 |
| 调试观测 | `g_uart_rx_count` 可在 Ozone 查看 |

## 6. I2C 中断读

| 项目 | 结果 |
|---|---|
| `HAL_I2C_Master_Receive_IT` | 代码已实现 |
| I2C1 EV/ER NVIC | 代码中已使能 |
| WHO_AM_I 中断读 | 待最终确认 `g_i2c_async_status=0`、`g_i2c_async_who=104` |
| 失败码 | `I2cNack=6`、`Timeout=2`、`Busy=5` |

## 7. 第二块板

| 项目 | 结果 |
|---|---|
| F411 硬件 | 未到货/未连接 |
| 移植代码 | 方案与步骤已写入 `porting.md` |
| 实测 | **未完成** |

## 8. 已知问题

1. USB-TTL（CH340）未被电脑识别，串口最终截图待补。
2. CubeMX 重新生成会把 `INCLUDE_vTaskDelayUntil` 改回 0，需要重新设为 1。
3. CubeMX 默认 `defaultTask` 仍存在，建议删除。
4. `g_imu_queue` 由 SensorTask 生产、UartTask 消费，尚未接入控制闭环。
5. F411 最小移植未实测。

## 9. 复现步骤

```powershell
cd D:\STM32\work1
cmake --preset Debug
cmake --build --preset Debug
```

下载：

```text
build/Debug/work1.elf
```

Ozone 观察：

```text
g_imu_init_err
g_imu_err
g_imu_ax/ay/az
g_can_tx_count
g_can_rx_count
g_uart_rx_count
g_i2c_async_status
g_i2c_async_who
```
