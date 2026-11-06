# stm32-learning-07-adc
STM32 practice code #07: Analog-to-Digital Convertion.

<!-- Contains AI-generated content. -->

[English](./README.md) | [中文](./README.zh.md)

Learn to read one or more analog signals, observe the results over the serial port, and convert thermistor readings into temperature.

## Overview

This project is a hands-on exercise from [keysking's STM32 tutorial](https://space.bilibili.com/6100925/lists/1025423), running on [his development board](https://docs.keysking.com/docs/stm32/resourcePack/).

Every 50 ms, the program sends one line of data over USART2. This line includes the NTC thermistor's current and smoothed temperatures, the potentiometer reading, the chip's internal temperature, and the internal reference voltage.

### 1. Single Analog Input, Single-Conversion Mode

Commit [fce19e1](https://github.com/limpidautumn/stm32-learning-07-adc/tree/fce19e1154074190bf081f1d5506606e4ab910ad).

Every 50 ms, it triggers one ADC2 conversion to sample the potentiometer voltage on channel 5, then sends the raw reading and the converted voltage over UART2.

### 2. Single Analog Input, Continuous-Conversion Mode

Commit [0ec1cf2](https://github.com/limpidautumn/stm32-learning-07-adc/tree/0ec1cf2056f40120a1930cb0c63beb49d43977c8).

ADC2 runs in continuous-conversion mode. Every 50 ms, it reports the channel 5 sample and the converted voltage over UART2.

### 3. Multi-Channel Scan and DMA

Commit [465b872](https://github.com/limpidautumn/stm32-learning-07-adc/tree/465b8727b2f1a05729a3ed84416fe3bac6412d67).

ADC1 runs in scan mode and continuous-conversion mode, continuously converting:

1. the NTC thermistor connected to PA4;
2. the potentiometer connected to PA5;
3. the chip's internal temperature sensor;
4. the internal reference voltage.

I built a DMA-driven ADC abstraction layer. It uses ping-pong buffers for DMA, captures the half-transfer-complete and transfer-complete interrupts, and exposes a stable snapshot to the rest of the program.

### 4. NTC Polynomial Fitting

Commit [4a01427](https://github.com/limpidautumn/stm32-learning-07-adc/tree/4a0142713d52b9e84d08eacadc67786bd845c46a).

Added [Core/Inc/ntc.hpp](Core/Inc/ntc.hpp). It uses two-stage fixed-point Horner polynomial recurrences to calculate the temperature corresponding to the NTC resistance from the sampled ADC code. See [docs/ntc.md](docs/ntc.md) for details.

There is no floating point and no division, so resource usage is very small. With an ideal NTC resistor and SAR ADC, the end-to-end error is no more than ±0.035°C from -10°C to 50°C.

I also made a tool, [tools/ntc-polyfit](tools/ntc-polyfit/), to fit the polynomial parameters in [Core/Inc/ntc_coeff.hpp](Core/Inc/ntc_coeff.hpp). See [docs/ntc.md](docs/ntc.md) and the [tool README](tools/ntc-polyfit/README.md) for details. The fitting cost function could be improved to reduce the error further, but doing so would make it harder to write. After weighing the trade-off, I kept the current version.

## Code Architecture

The hand-written application code is in `Core/Inc/*.hpp`, `Core/Src/*.cpp`, and `CMakeLists.txt`. `main.c` only calls `AppSetup()` / `AppLoop()` inside the "USER CODE" sections; the rest of the CubeMX-generated files are unchanged.

- `Adc<...>`: multi-channel sampling wrapper; `Setup()` calibrates, `Start()` starts conversions, `Value<ADC_CHANNEL_X>()` returns the latest value, and `Loop()` restarts after an error.
- `Ntc::Millidegrees(code)`: converts an NTC ADC reading to m°C.
- `CycCnt`: uses the chip's internal cycle counter as the software clock reference.
- `Pending`: a lightweight delayed-task queue.
- `Iwdg`: watchdog operations, refreshed by the main loop.

## Related Links

### Original Tutorial Videos

[keysking](https://space.bilibili.com/6100925/) on BiliBili

- [ADC: Analog-to-Digital Conversion](https://www.bilibili.com/video/BV13SDWYsE8E/)
- [Multi-Channel ADC & NTC Thermistor](https://www.bilibili.com/video/BV1QNz6YuE2x/)

### Project Documentation

- NTC polynomial recurrence process and fitting objective: [docs/ntc.md](./docs/ntc.md)
- NTC fitting tool documentation: [tools/ntc-polyfit/README.md](./tools/ntc-polyfit/README.md)

### Personal Notes

- [ADC](https://github.com/limpidautumn/learning-notes/blob/main/notes/stm32/adc.md)
