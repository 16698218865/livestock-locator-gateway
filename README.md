# 牛羊定位器网关（LoRa 汇聚 + 以太网 TCP 上报）

基于 STM32F103 + FreeRTOS 的畜牧定位系统网关节点：通过 LoRa（LLCC68）连续接收各定位节点数据，
经队列汇聚后由 W5500 以太网模块以 TCP 方式上报服务器，空闲时发送心跳保活。

## 硬件平台

| 模块 | 型号 | 接口 |
| --- | --- | --- |
| MCU | STM32F103 | 72MHz |
| LoRa | LLCC68 | SPI1 |
| 以太网 | W5500 | SPI2 |
| 调试串口 | USART1 | 115200 |

## 软件架构（FreeRTOS）

- `lora_rx_task`：LLCC68 连续接收模式，收到数据入消息队列；队列满直接丢弃，不阻塞接收
- `net_task`：阻塞等队列，有数据就 TCP 转发；3 秒无数据发心跳保活
- 串口日志用互斥量保护，避免多任务打印交错
- 提供 `vApplicationStackOverflowHook` / `vApplicationMallocFailedHook` 钩子

## 构建

Keil MDK（ARMCC v5）打开 `MDK-ARM/atguigu-project-location-gateway.uvprojx` 编译即可，
FreeRTOS 内核源码位于 `Middlewares/FreeRTOS-Kernel`。
