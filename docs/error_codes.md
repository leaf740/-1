# 错误码与日志

## 1. 错误码

定义位置：`Core/Inc/error.hpp`

| 值 | 名称 | 典型场景 |
|---:|---|---|
| 0 | `Ok` | 成功 |
| 1 | `InvalidArgument` | 空指针、长度 0、DLC > 8 |
| 2 | `Timeout` | UART/CAN/I2C 等待超时 |
| 3 | `HardwareFault` | HAL 返回错误、外设初始化失败 |
| 4 | `NotInitialized` | 未初始化就调用 |
| 5 | `Busy` | 总线/外设忙 |
| 6 | `I2cNack` | I2C 从机无应答 |
| 7 | `DeviceNotFound` | WHO_AM_I 不匹配 |
| 8 | `CanTxTimeout` | CAN 无空邮箱（保留） |
| 9 | `CanBusOff` | CAN Bus-off（保留） |

> 当前 `CanF103::Send` 超时返回 `Timeout`，后续可细化为 `CanTxTimeout`。

## 2. `Status`

```cpp
struct Status {
    ErrCode code{ErrCode::Ok};
    bool IsOk() const;
    static Status Success();
    static Status Failure(ErrCode);
};
```

所有 `Init/Read/Write/Update` 返回 `Status`，调用方必须检查。

## 3. 日志接口

定义位置：`Core/Inc/log.hpp`

```cpp
enum class LogLevel { Debug, Info, Warn, Error };
class ILogSink {
    virtual void Write(const char* data, size_t len) = 0;
};
```

- `Log::SetSink()` 注入 UART sink。
- `LOG_INFO/LOG_WARN/LOG_ERROR` 格式化后写入 sink。
- 日志格式：`[级别] 错误码: 内容`。

示例：

```text
[I] Ok: app start
[I] Ok: mpu6050 ok
[W] DeviceNotFound: mpu6050 init failed
[E] I2cNack: i2c init failed
```

## 4. 错误传播

```text
BSP HAL 错误
→ Status/ErrCode
→ Module 返回 Status
→ Application 记录日志/调试变量
→ 决定继续、重试或安全停机
```

不允许：

- 空指针不检查。
- `while (HAL_xxx() != HAL_OK);` 无超时。
- 串口/总线失败后静默返回。
- 传感器掉线后继续返回旧数据且不标记。

## 5. 当前调试观测变量

| 变量 | 含义 |
|---|---|
| `g_imu_init_err` | MPU6050 初始化错误码 |
| `g_imu_err` | MPU6050 更新错误码 |
| `g_imu_ax/ay/az` | 加速度，单位 mg |
| `g_can_init_err` | CAN 初始化错误码 |
| `g_can_tx_err` | CAN 发送错误码 |
| `g_can_tx_count` | CAN 发送成功计数 |
| `g_can_rx_count` | CAN 接收计数 |
| `g_uart_rx_count` | UART 中断接收字节数 |
| `g_i2c_async_status` | I2C 中断读状态 |
| `g_i2c_async_who` | I2C 中断读回的 WHO_AM_I |

这些变量通过 Ozone `Watched Data` 查看，不依赖串口。
