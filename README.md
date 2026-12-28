![AVD 电子纸显示模组 · STM32 参考设计](./assets/avd-epd.svg)

<h1 align="center">AVD 电子纸驱动示例</h1>

<p align="center"><b>STM32 Demo</b>　·　<a href="#models">选择模组</a>　·　<a href="#start">快速点屏</a>　·　<a href="#port">平台移植</a>　·　<a href="#help">技术反馈</a></p>

本仓库提供 AVD 电子纸模组的 **STM32 示例工程**。您可以用示例验证接线与显示效果，也可以参照源码，将初始化、刷新和休眠流程移植到自己的硬件上。

**Only STM32 demos are provided.** For other platforms, please adapt the hardware interfaces to your target MCU and verify the display on your board.

<a id="models"></a>
## 01　选择模组 · Find your display

请按屏幕标签上的**完整型号**选择工程。即使尺寸和分辨率相同，不同版本的模组也可能使用不同的初始化参数和波形。

| 模组型号 / Model | 尺寸 | 分辨率 | 显示 | 驱动 IC | STM32 工程 |
| :--- | :---: | :---: | :---: | :--- | :--- |
| **E0213A06** | 2.13″ | 122 × 250 | 黑白 | UC8252C | [STM32F103C8T6 ↗](./E0213Axx-UC8252c-STM32F103C8T6/) |

<!-- 新增型号时，在上表最后一行下方插入一行，按实际工程填写。链接路径大小写须与目录完全一致。
| **模组型号** | 尺寸 | 分辨率 | 显示颜色 | 驱动 IC | [主控型号 ↗](./工程目录名/) |
-->

> [!NOTE]
> 工程目录中的 `E0213Axx` 是系列标识。当前示例适用于 **E0213A06**，使用前请核对模组版本和屏内 OTP 波形配置。

<a id="start"></a>
## 02　快速点屏 · Quick start

以 **E0213A06** 为例，复位后应依次显示三张黑白图片，随后屏幕进入深度睡眠。再次复位开发板即可重播。

| 步骤 | 操作 |
| :--- | :--- |
| **1　获取工程** | [下载仓库 ZIP](https://github.com/AVD-EPD/EPD-Demo/archive/refs/heads/main.zip) 并解压，保留完整目录结构。 |
| **2　连接硬件** | 对照[接线与构建说明](./E0213Axx-UC8252c-STM32F103C8T6/README.md)连接主控和配套驱动板。接线表中的信号对应驱动板接口，裸屏排线请查阅模组规格书。 |
| **3　编译烧录** | 在 Keil MDK 中打开 `MDK-ARM/EPD-code.uvprojx`，选择 `E0213A06`，执行 Rebuild 后通过 SWD 下载。 |
| **4　验证刷新** | 检查三张图片是否按顺序显示。需要查看刷新日志时，使用 USART1，串口参数设为 `115200，8N1`。 |

[查看演示流程 main.c →](./E0213Axx-UC8252c-STM32F103C8T6/Core/Src/main.c)　·　[查看版本记录 →](./E0213Axx-UC8252c-STM32F103C8T6/CHANGELOG.md)

<a id="port"></a>
## 03　其他平台移植 · Porting guide

**其他主控平台由客户自行移植。** 建议先用目标主控跑通一次全刷，再验证局刷和休眠唤醒。以下接口细节针对上面的 2.13 英寸示例。

<details>
<summary><b>展开查看移植检查表 · SPI / GPIO / 刷新时序</b></summary>

- **SPI 读写**　使用模式 0。SDA 由读写共用，读取数据前需切换传输方向。
- **GPIO**　核对 CS、DC、RST 和 BUSY 的引脚映射。BUSY 为低电平时表示模组正忙。
- **延时与复位**　用目标平台的定时函数替换原延时接口，保留示例的复位时序和等待条件。
- **图像刷新**　首次显示从全刷开始。局刷时将上一次显示的图片作为旧图传入。深度睡眠后再次显示前，先调用 `EPD_Init()`。

</details>

<a id="help"></a>
## 04　技术反馈 · Support

若显示异常，请在 [GitHub Issues](https://github.com/AVD-EPD/EPD-Demo/issues) 中提供**模组完整型号和版本、主控型号、使用的示例及异常现象**。附上屏幕照片或串口日志有助于定位问题。公开提交前请移除客户信息及保密内容。

When reporting an issue, include the module revision, MCU, demo version and observed behavior. A display photo or serial log can help reproduce the issue.
