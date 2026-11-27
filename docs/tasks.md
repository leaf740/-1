# FreeRTOS 任务划分

## 1. 任务表

配置前提：`configTICK_RATE_HZ = 1000`，`configTOTAL_HEAP_SIZE = 10240`。

| 任务 | 优先级 | 周期/触发 | 栈（字/字节） | 主要通信 | 职责 |
|---|---:|---|---:|---|---|
| `SensorTask` | 3 | 10 ms（100 Hz） | 256 / 1024 B | `g_imu_queue`（长度 1） | 读 MPU6050，更新最新样本 |
| `BlinkTask` | 2 | 500 ms | 128 / 512 B | 无 | 翻转 PC13，1 Hz 完整周期 |
| `CanTask` | 2 | 100 ms | 256 / 1024 B | CAN 环形缓冲 8 帧 | 发 0x123，轮询/接收 Loopback |
| `UartTask` | 1 | 1000 ms | 256 / 1024 B | UART 环形缓冲 128 B | 发 hello，读回环数据 |
| `defaultTask` | CubeMX 默认 | 1 ms `osDelay` | 128 / 512 B | 无 | CubeMX 生成，建议删除 |

> `xTaskCreate` 的栈单位是“字”，Cortex-M 上 1 字 = 4 字节。

## 2. 为什么这样划分

### SensorTask 优先级最高（3）

MPU6050 每 10ms 采样一次，周期最短。  
它只做 I2C 读和队列写入，不打印长日志，避免阻塞控制。

### CanTask 和 BlinkTask 优先级 2

CAN 100ms 一次，Blink 500ms 一次，都是软实时。  
Blink 只翻转 GPIO，执行时间极短；CAN 发送带超时，不会无限等。

### UartTask 优先级最低（1）

串口日志和 hello 是“尽力而为”，晚 1 秒不影响系统。  
UART 中断只把字节放进环形缓冲，不解析协议。

### defaultTask 建议删除

CubeMX 默认生成 `StartDefaultTask`，内容只是：

```c
for (;;) {
    osDelay(1);
}
```

它会占 512B 栈，并每 1ms 醒一次。  
在 CubeMX 的 `FREERTOS → Tasks and Queues` 中删除 `defaultTask`，可减少干扰。

## 3. 通信方式

| 数据/事件 | 机制 | 生产者 → 消费者 | 说明 |
|---|---|---|---|
| MPU6050 最新样本 | 队列 `g_imu_queue` | SensorTask → UartTask | 长度 1，`xQueueOverwrite` 保留最新，UartTask 每秒消费 |
| UART 接收字节 | 128 B 环形缓冲 | USART1 ISR → UartTask | `HAL_UART_Receive_IT` |
| CAN 接收帧 | 8 帧环形缓冲 | CAN ISR/FIFO → CanTask | `HasFrame()` 主动搬 FIFO |
| LED 状态 | GPIO | BlinkTask | 无共享数据 |
| 调试观测 | `volatile` 全局变量 | 任务 → Ozone | `g_imu_*`、`g_can_*`、`g_uart_rx_count` |

> 当前没有使用信号量/事件组；任务间大数据用环形缓冲/队列，调试量用 volatile 变量。  
> 后续可把 `g_imu_*` 调试变量改为队列消费，把错误汇总改为事件组。

## 4. 调度与中断

- `HAL` 时基使用 TIM4，FreeRTOS 使用 SysTick，两者分开。
- USART1、I2C1、CAN RX0 中断优先级设为 5，满足调用 FreeRTOS `FromISR` API 的要求。
- ISR 只做搬数据/置标志，不打印日志、不做浮点大计算。
- 周期任务使用 `vTaskDelayUntil`，避免累积漂移。
- 共享环形缓冲的读写指针为 `volatile uint16_t/uint8_t`，单生产者/单消费者。

## 5. 栈与堆

- 任务栈合计约 4.5 KB（不含 defaultTask）。
- `configTOTAL_HEAP_SIZE = 10240`，当前任务、队列和 TCB 可容纳。
- 实际项目应使用 `uxTaskGetStackHighWaterMark()` 检查余量，建议每个任务保留 30% 以上。

## 6. 如果重做

1. 删除 `defaultTask`。
2. 已把 SensorTask 的样本队列接到 UartTask；后续可再接 ControlTask 形成控制闭环。
3. 增加事件组汇总 IMU/CAN/UART 错误，由 MonitorTask 统一打印。
4. 用 `xTaskCreateStatic` 替代动态创建，便于确定性内存。
