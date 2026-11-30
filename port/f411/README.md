# F411 最小移植包

> 目标：F411CEU6 Black Pill 跑通 **UART 发送 + TIM2 1 Hz 中断 + LED**。
> 不跑 FreeRTOS、MPU6050、CAN。

## 1. 新建 CubeMX 工程

路径建议：

```text
D:\STM32\work1_f411
```

MCU：

```text
STM32F411CEUx
```

配置：

| 项目 | 值 |
|---|---|
| RCC HSE | Crystal/Ceramic Resonator，25 MHz |
| SYSCLK | 100 MHz（PLLM=25, PLLN=200, PLLP=2） |
| Debug | Serial Wire |
| Timebase | SysTick |
| USART1 | Asynchronous，115200，PA9/PA10 |
| TIM2 | Internal Clock，Prescaler 9999，Period 9999，NVIC 使能 |
| PC13 | GPIO_Output，User Label `LED` |
| Toolchain | Makefile 或 CMake |

生成后确认：

- `huart1`
- `htim2`
- `MX_USART1_UART_Init()`
- `MX_TIM2_Init()`
- `HAL_TIM_Base_Start_IT(&htim2)` 被调用

## 2. 复制接口文件

从 `work1` 复制到 `work1_f411`：

```text
Core/Inc/error.hpp
BSP/Inc/iuart.hpp
BSP/Inc/igpio.hpp
BSP/Inc/idelay.hpp
BSP/Inc/ii2c.hpp
BSP/Inc/ican.hpp
BSP/Inc/board.hpp
```

把本目录的：

```text
board_f411.cpp  → BSP/Src/board_f411.cpp
port_main.cpp   → Application/Src/port_main.cpp
```

> F411 工程里不要把 `board_f103.cpp` 也加进去，否则 `GetBoard()` 重复定义。

## 3. 修改 `Core/Src/main.c`

在 `USER CODE BEGIN Includes`：

```c
extern void PortTestMain(void);
```

在 `MX_TIM2_Init()` 和 `MX_USART1_UART_Init()` 后面：

```c
/* USER CODE BEGIN 2 */
HAL_TIM_Base_Start_IT(&htim2);
PortTestMain();
/* USER CODE END 2 */
```

## 4. 修改 `CMakeLists.txt`

加源文件：

```cmake
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    BSP/Src/board_f411.cpp
    Application/Src/port_main.cpp
)
```

加 include：

```cmake
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    BSP/Inc
    Core/Inc
)
```

确保 C++17：

```cmake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES LINKER_LANGUAGE CXX)
```

## 5. 编译

```powershell
cd D:\STM32\work1_f411
cmake --preset Debug
cmake --build --preset Debug
```

## 6. 下载与接线

J-Link：

```text
3.3V → 3.3
GND  → GND
SWDIO→ PA13
SWCLK→ PA14
RESET→ R（可选）
```

BOOT0=0。

串口：

```text
USB-TTL TX → PA10
USB-TTL RX → PA9
GND → GND
```

## 7. 验收

- LED 每 1 秒翻转（TIM2 中断里翻转）。
- Ozone `Watched Data` 看 `g_timer_count` 每秒 +1。
- 串口每 1 秒输出：

```text
f411 uart ok
```

## 8. 说明

- `StubI2c` / `StubCan` 返回 `NotSupported`，因为最小移植只验证 UART/TIM。
- `UartF411::Read` 也返回 `NotSupported`；本测试只做发送。
- 完整 Board 接口未改，后续可把 I2C/CAN 换成真实实现。
- 该包尚未在你的 F411 上实测；CubeMX 生成和下载由你完成。
