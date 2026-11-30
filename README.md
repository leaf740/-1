# STM32F103 电控框架课程作业

这是我这次嵌入式课程作业的代码仓库。主板是 STM32F103C8T6（Blue Pill），副板是 STM32F411CEU6 Black Pill。

代码不是一步写完的，前期先把串口和 LED 跑通，再慢慢拆成 BSP、Modules、Application 三层。中间踩的坑和测试数据都写在 `docs/课程设计报告.md` 里。

## 已经做了什么

- UART：阻塞发送 + 中断接收（PA9/PA10 回环测试）
- CAN：阻塞发送 + Loopback 接收，Ozone 看 `g_can_tx_count` / `g_can_rx_count`
- I2C：阻塞读写 + 中断读，MPU6050 的 WHO_AM_I 测试
- MPU6050：读加速度，合加速度约 1g
- FreeRTOS：SensorTask、BlinkTask、CanTask、UartTask，外加 CubeMX 默认的 defaultTask
- 错误码 `ErrCode` / `Status`，日志 `ILogSink` + `LOG_*`
- F411：`port/f411/` 里有 UART + TIM2 的移植模板，但还没在板子上跑通

## 目录

```text
Application/    业务和任务
BSP/            板级接口和 F103 实现
Modules/        MPU6050
Core/           CubeMX 初始化、错误码、日志
port/f411/      F411 最小移植模板
docs/           课程设计报告和技术文档
video/          演示视频目录
```

## 编译

```powershell
cmake --preset Debug
cmake --build --preset Debug
```

输出：

```text
build/Debug/work1.elf
```

## 下载

用 J-Link + Ozone，或者 STM32CubeProgrammer：

```powershell
STM32_Programmer_CLI -c port=SWD -w build/Debug/work1.elf -v -rst
```

## 测试数据

```text
CAN:  tx=393  rx=392
IMU:  ax=8813 mg  ay=603 mg  az=-3888 mg
合加速度约 9.65 m/s²，约 0.98g
```

## 文档

- [课程设计报告](docs/课程设计报告.md)
- [任务划分](docs/tasks.md)
- [外设封装](docs/peripherals.md)
- [错误码和日志](docs/error_codes.md)
- [F411 移植](docs/porting.md)
- [测试记录](docs/test_report.md)
- [演示视频拍摄脚本](docs/demo_script.md)

## 演示视频

分成三段：

```text
video/demo_hardware.mp4
video/demo_hardware_2.mp4
video/demo_screen.mp4
```

视频都在 100MB 以下，直接提交，不用 Git LFS。说明见 `video/README.md`。

## 还没完成的

- USB-TTL（CH340）一直“设备描述符请求失败”，串口最终截图还没补。
- I2C 中断读 WHO_AM_I 的最终变量截图还没补。
- F411 板子刚到，移植模板写了，但还没下载验证。
- CubeMX 生成的 `defaultTask` 还没删。

## 仓库地址

```text
https://github.com/leaf740/-1
```
