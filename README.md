# AVD 电子纸驱动示例 | AVD E-Paper Display Demo

本仓库仅提供 **STM32 参考工程**，演示 AVD 电子纸模组的初始化、图像刷新和休眠流程。使用其他主控平台的客户，请参照 STM32 示例自行移植。

This repository provides an **STM32 reference project only**. Customers using other platforms are responsible for porting the example to their own hardware.

## STM32 示例 | STM32 Demo

| 模组型号 | 尺寸 | 分辨率 | 显示颜色 | 驱动 IC | 主控 | 示例工程 |
| --- | --- | --- | --- | --- | --- | --- |
| E0213A06 | 2.13 英寸 | 122 × 250 | 黑白 | UC8252C | STM32F103C8T6 | [源码与接线说明](./E0213Axx-UC8252c-STM32F103C8T6/) |

请先按工程说明核对模组版本和 OTP 波形配置，再使用 Keil MDK 打开工程。目录名中的 E0213Axx 表示产品系列，本示例适用于 **E0213A06**。

## 其他平台移植 | Porting to Other Platforms

请根据目标硬件适配 SPI 读写、GPIO 控制和延时函数。本示例中，SDA 引脚由读写共用，BUSY 为低电平时表示模组正忙。

Adapt the SPI, GPIO and delay functions to your platform. In this example, SDA is shared for reads and writes, and BUSY is active low.
