# 演示视频拍摄脚本

我打算按这个顺序录，尽量一镜到底，不剪太多。

## 0:00–0:30 开头

- 镜头对着桌面：F103 主板、F411 副板、J-Link、接线。
- 说一句：这是我的 STM32F103 电控框架作业，主板 F103C8T6，副板 F411CEU6。
- 展示代码目录：Application、BSP、Modules、Core。

## 0:30–1:30 分层

- 打开 `Application/Src/app_main.cpp`，说明这里只调用 `board.uart`、`board.can`、`board.i2c`。
- 打开 `BSP/Src/board_f103.cpp`，说明只有这个文件里有 `HAL_`。
- 现场在终端跑：

```bash
grep -R "HAL_\|stm32f1xx_hal" Application Modules BSP/Inc
```

- 说明没有输出。

## 1:30–2:30 UART / CAN

- 展示 PA9-PA10 短接线。
- 打开 Ozone，Watched Data 展示 `g_uart_rx_count` 增加。
- 展示 `g_can_tx_count`、`g_can_rx_count`，说明是 Loopback。
- 说清楚：CAN 没接收发器，真实总线没测。

## 2:30–3:30 MPU6050

- 展示 MPU6050 接线：VCC、GND、PB6、PB7、AD0。
- Ozone 展示 `g_imu_init_err=0`、`g_imu_err=0`、`g_imu_ax/ay/az`。
- 把板子倾斜一下，数值变化。
- 说一句合加速度约 1g。

## 3:30–4:15 FreeRTOS

- 展示 `docs/tasks.md` 里的任务表。
- 说 SensorTask 10ms、CAN 100ms、UART 1000ms、Blink 500ms。
- 解释为什么 SensorTask 优先级最高、UartTask 最低。
- 提一下 `defaultTask` 是 CubeMX 自动生成的，后面要删。

## 4:15–5:00 F411

- 镜头对着 F411 板子，展示 J-Link 接线。
- 打开 `port/f411/README.md`，说明 CubeMX 配置和代码模板。
- 如果已经跑通：展示 `f411 uart ok` 串口输出和 `g_timer_count` 增加。
- 如果还没跑通：如实说“模板写好了，板子刚到，还没下载验证”，不要假装。

## 5:00 结尾

- 说一下还没做完的：USB-TTL 坏了、I2C 中断截图没补、F411 没上板。
- 说下一步计划。

## 注意

- 录之前先 `cmake --build --preset Debug`，确认 0 error。
- Ozone 的 Watched Data 提前加好，录的时候不要现找。
- 串口助手先打开，避免录的时候找不到 COM 口。
- 实物放 `video/demo_hardware.mp4` / `video/demo_hardware_2.mp4`，录屏放 `video/demo_screen.mp4`。
