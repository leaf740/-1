# work1 框架架构

## 1. 分层

```text
Application/
  app_main.cpp        任务创建、初始化、业务编排
  app.hpp             AppMain 对外入口

    ↓ 只依赖接口

BSP/Inc/
  iuart.hpp           UART 抽象接口
  ican.hpp            CAN 抽象接口
  ii2c.hpp            I2C 抽象接口
  igpio.hpp           GPIO 抽象接口
  idelay.hpp          延时抽象接口
  board.hpp           Board 聚合接口

    ↓ 由具体芯片实现

BSP/Src/
  board_f103.cpp      唯一允许直接调用 HAL 的文件
                      UartF103 / I2cF103 / CanF103 / GpioF103

Modules/
  mpu6050.hpp/.cpp    MPU6050 物资模块，只依赖 II2c

Core/
  Inc/error.hpp       错误码与 Status
  Inc/log.hpp         日志接口
  Inc/main.h          CubeMX 生成
  Src/main.c          HAL/CubeMX 初始化，调用 AppMain
```

## 2. 依赖规则

```text
Application → Modules → BSP/Inc 接口 → BSP/Src 实现 → HAL
```

- `Application/` 不包含 `stm32f1xx_hal.h`，不调用 `HAL_*`。
- `Modules/` 不包含 HAL，只依赖 `II2c` 等接口。
- `BSP/Inc/` 不包含 HAL 类型。
- 只有 `BSP/Src/board_f103.cpp` 可以直接使用 `HAL_*` 和芯片句柄。

检查命令：

```bash
grep -R "HAL_\|stm32f1xx_hal" Application Modules BSP/Inc
```

应无输出。

## 3. 初始化流程

```text
HAL_Init()
→ SystemClock_Config()
→ MX_GPIO_Init()
→ MX_USART1_UART_Init()
→ MX_I2C1_Init()
→ MX_CAN_Init()
→ AppMain()
    → UART/I2C/CAN Init
    → MPU6050 Init
    → 创建 FreeRTOS 队列/任务
→ osKernelStart()
```

## 4. 数据流

### UART

```text
USART1 RX 中断
→ UartF103::OnRxCplt()
→ 128 字节环形缓冲
→ UartTask::Read()
```

### I2C

```text
MPU6050
→ I2cF103::Read()（阻塞）
或
→ I2cF103::ReadAsync()（HAL_I2C_Master_Receive_IT）
→ HAL_I2C_MasterRxCpltCallback
→ 回调
```

### CAN

```text
CanTask::Send()
→ Loopback
→ CAN RX FIFO0
→ CanF103::OnRxPending()
→ 8 帧环形缓冲
→ CanTask::Receive()
```

### 传感器任务

```text
SensorTask 每 10ms
→ Mpu6050::Update()
→ 更新调试变量
→ xQueueOverwrite(g_imu_queue, &sample)
```

## 5. 设计取舍

- 使用虚接口而不是模板，便于新手理解和替换。
- 静态对象 + FreeRTOS 动态任务，未使用 `new/delete` 业务分配。
- 错误码统一为 `ErrCode`，不用异常。
- 日志通过 `ILogSink` 注入 UART，避免模块直接依赖串口。
- MPU6050 使用阻塞读写，I2C 异步接口保留给后续扩展。
- CAN 当前使用 Loopback 验证协议与任务链路，真实总线需要收发器。

## 6. 已知待改进

- CubeMX 生成的 `defaultTask` 仍存在，建议在 CubeMX 的 Tasks and Queues 中删除。
- `g_imu_queue` 由 SensorTask 写入，UartTask 周期消费并打印最新样本；尚未接入控制闭环。
- F411 移植代码尚未完成，见 `porting.md`。
- `CanF103::Send` 当前超时返回 `Timeout`，可细化为 `CanTxTimeout`。
