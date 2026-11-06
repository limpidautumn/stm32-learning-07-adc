# stm32-learning-07-adc

STM32 练习代码 #07：模数转换（ADC）。

[English](./README.md) | [中文](./README.zh.md)

学会读取一路和多路模拟信号，用串口观察结果，并把热敏电阻的读数换算成温度。

## 概述

本项目是 [keysking 的 STM32 教程](https://space.bilibili.com/6100925/lists/1025423) 的随堂练习，运行在 [他的开发板](https://docs.keysking.com/docs/stm32/resourcePack/) 上。

程序每 50ms 通过 USART2 发送一行数据，包括 NTC 热敏电阻的即时温度和平滑温度、电位器读数、芯片内部温度以及内部参考电压。

### 1. 单路模拟量, 单次转换模式

Commit [fce19e1](https://github.com/limpidautumn/stm32-learning-07-adc/tree/fce19e1154074190bf081f1d5506606e4ab910ad).

每隔 50ms 触发一次 ADC2 转换，通过通道 5 对电位器电压进行采样，并通过 UART2 发送原始读数和换算后的电压。

### 2. 单路模拟量, 连续转换模式

Commit [0ec1cf2](https://github.com/limpidautumn/stm32-learning-07-adc/tree/0ec1cf2056f40120a1930cb0c63beb49d43977c8).

使 ADC2 工作在连续转换模式，每隔 50ms 通过 UART2 报告通道 5 的采样值及换算后的电压。

### 3. 多路扫描与 DMA

Commit [465b872](https://github.com/limpidautumn/stm32-learning-07-adc/tree/465b8727b2f1a05729a3ed84416fe3bac6412d67).

使 ADC1 工作在扫描模式 + 连续转换模式，持续转换：
1. 连接到 PA4 的 NTC 热敏电阻；
2. 连接到 PA5 的电位器；
3. 芯片内部温度传感器；
4. 内部参考电压。

构建 DMA 驱动的 ADC 抽象层：对 DMA 设计 ping-pong 缓冲区，捕获半传输完成和传输完成中断；对外展示稳定快照。

### 4. NTC 多项式拟合
Commit [4a01427](https://github.com/limpidautumn/stm32-learning-07-adc/tree/4a0142713d52b9e84d08eacadc67786bd845c46a).

新增 [Core/Inc/ntc.hpp](Core/Inc/ntc.hpp)，使用定点精度的两级 Horner 多项式递推，通过采样到的 ADC 码计算 NTC 电阻的对应温度。具体原理见 [docs/ntc.zh.md](docs/ntc.zh.md)。

无浮点数，无除法运算，资源占用极小。使用理想 NTC 电阻与 SAR ADC 时，在 -10°C 至 50°C 范围内，端到端误差不超过 ±0.035°C。

我制作了一个工具 [tools/ntc-polyfit](tools/ntc-polyfit/)，用于拟合多项式参数 [Core/Inc/ntc_coeff.hpp](Core/Inc/ntc_coeff.hpp)。具体原理见 [docs/ntc.zh.md](docs/ntc.zh.md) 及 [工具 README](tools/ntc-polyfit/README.zh.md)。拟合的估价函数可以写得更好，误差还能降低，但是对应的编写难度会上升。经取舍，保留现状。

## 代码架构

应用层手工代码为 `Core/Inc/*.hpp`、`Core/Src/*.cpp` 及 `CMakeLists.txt`；`main.c` 只在 "USER CODE" 区域调用 `AppSetup()` / `AppLoop()`，其余 CubeMX 生成文件未修改。

- `Adc<...>`: 多通道采样封装；`Setup()` 校准，`Start()` 开始转换，`Value<ADC_CHANNEL_X>()` 取最新值，`Loop()` 在出错后重新启动。
- `Ntc::Millidegrees(code)`: 把 NTC 的 ADC 读数换算成 m°C。
- `CycCnt`: 使用芯片内部的周期计数器作为软件时钟基准。
- `Pending`: 轻量延迟任务队列。
- `Iwdg`: 看门狗操作，由主循环刷新。

## 相关链接

### 教程原视频

[keysking](https://space.bilibili.com/6100925/) on BiliBili

- [ADC 模拟数字转换](https://www.bilibili.com/video/BV13SDWYsE8E/)
- [多通道 ADC & NTC 热敏电阻](https://www.bilibili.com/video/BV1QNz6YuE2x/)

### 项目内文档

- NTC 多项式递推流程与拟合目标: [docs/ntc.zh.md](./docs/ntc.zh.md)
- NTC 拟合工具说明: [tools/ntc-polyfit/README.zh.md](./tools/ntc-polyfit/README.zh.md)

### 个人笔记

- [ADC](https://github.com/limpidautumn/learning-notes/blob/main/notes/stm32/adc.md)
