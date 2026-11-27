# 第二块 STM32 最小移植

> 当前状态：**未完成/未实测**。  
> 原因：手头只有 F103 主板，没有第二块不同型号的 STM32 开发板。  
> 本文给出可执行的移植步骤和接口约束，副板到货后按此实现。

## 1. 目标

在另一块不同型号的 STM32 上跑通：

1. UART 收发/回环。
2. 一个定时器周期中断（1 Hz 或 1 kHz）。
3. 使用与 F103 相同的 `IUart`、`IGpio`、`IDelay` 接口。
4. Application 的端口测试逻辑不为具体芯片改写。

## 2. 推荐副板

- STM32F411CEU6 Black Pill（Cortex-M4F，100 MHz，512KB Flash，128KB RAM）。
- 或 Nucleo-F401RE（板载 ST-Link）。
- 不要用第二块 F103，不满足“不同型号”。

## 3. 目录约定

```text
BSP/
├─ Inc/
│  └─ board.hpp              // 通用接口，不改
└─ Src/
   ├─ board_f103.cpp         // 主板
   └─ board_f411.cpp         // 副板
```

`board_f411.cpp` 实现同一个 `Board& GetBoard()`，只替换具体芯片。

## 4. CubeMX 配置

新建 F411 工程，只配置：

- RCC：HSE，系统时钟 100 MHz。
- SYS：Debug = Serial Wire，Timebase = TIM6（或空闲定时器）。
- USART1：115200，PA9/PA10。
- TIM2：1 Hz 更新中断（或 1 kHz，按测试需要）。
- GPIO：PC13 输出。
- 不需要 I2C/CAN/FreeRTOS（最小移植先跑裸机）。

生成 Makefile 或 CMake 工程，保留 `Core/`、`Drivers/`、启动文件、链接脚本。

## 5. 实现 `board_f411.cpp`

最小实现：

```cpp
class UartF411 final : public IUart {
    // HAL_UART_Transmit / HAL_UART_Receive_IT
};

class GpioF411 final : public IGpio {
    // HAL_GPIO_TogglePin
};

class DelayF411 final : public IDelay {
    // HAL_Delay
};
```

`Board` 目前包含 `uart/led/delay/i2c/can`。  
最小移植可以给 I2C/CAN 提供“未实现”占位：

```cpp
class NotSupportedI2c final : public II2c {
    // 所有方法返回 ErrCode::NotSupported
};
class NotSupportedCan final : public ICan {
    // 所有方法返回 ErrCode::NotSupported
};
```

或者新增一个 `MinimalBoard` 结构，只含 UART/GPIO/Delay，并写一个独立的 `PortTestMain()`。  
推荐后者，避免为了跑 UART 而实现无用的 I2C/CAN。

## 6. 最小测试程序

```cpp
extern "C" void PortTestMain(void) {
    Board& board = GetBoard();

    board.uart.Init(115200);

    static const uint8_t msg[] = "f411 uart ok\r\n";

    for (;;) {
        board.uart.Write(msg, sizeof(msg) - 1U, 100);
        board.led.Toggle();
        board.delay.Ms(1000);
    }
}
```

验收：

- 串口每 1 秒输出 `f411 uart ok`。
- LED 每 1 秒翻转。
- 定时器中断计数增加（可用 Ozone 看变量）。

## 7. CMake 选择板级实现

不要同时编译 `board_f103.cpp` 和 `board_f411.cpp`，否则 `GetBoard()` 重复定义。

```cmake
set(BOARD "f103" CACHE STRING "f103 or f411")

if(BOARD STREQUAL "f103")
    list(REMOVE_ITEM BSP_SOURCES
        "${CMAKE_SOURCE_DIR}/BSP/Src/board_f411.cpp")
else()
    list(REMOVE_ITEM BSP_SOURCES
        "${CMAKE_SOURCE_DIR}/BSP/Src/board_f103.cpp")
endif()
```

配置：

```powershell
cmake --preset Debug -DBOARD=f411
```

## 8. 主程序入口

`Core/Src/main.c` 只调用一个入口：

```c
extern void AppMain(void);
AppMain();
```

F411 最小移植可以：

- 方案 A：临时把 `AppMain` 换成 `PortTestMain`。
- 方案 B：在 `AppMain` 内用 `#ifdef BOARD_F411` 分支，只跑 UART/TIM 测试。
- 方案 C：新增 `Application/Src/port_test_main.cpp`，CMake 选择入口。

答辩时说明：**最小移植只验证 BSP 接口和板级初始化，不运行完整机器人应用。**

## 9. 移植检查表

- [ ] 时钟树配置正确，UART 波特率准确
- [ ] SWD 下载正常
- [ ] UART 回环正常
- [ ] TIM 周期中断正常
- [ ] `IUart/IGpio/IDelay` 接口未修改
- [ ] `board.hpp` 未修改
- [ ] `Application/` 和 `Modules/` 不包含 HAL
- [ ] 文档记录两块板的时钟、引脚、外设差异

## 10. 当前结论

- F103 主板：UART/CAN/I2C/FreeRTOS/MPU6050 已实现。
- F411 副板：代码骨架和步骤已准备，**等待硬件后实测**。
- 在副板到货前，不应声称“已完成移植”。
