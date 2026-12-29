[全部尺寸](../../README.md#models) › [2.13″ 工程列表](../README.md) › E0213A06

# STM32F103 驱动 E0213A06-AF-S 墨水屏

[预期画面](#预期画面) · [准备工作](#准备工作) · [常见问题](#常见问题) · [接线与构建](#接线与构建) · [修改演示](#如何修改演示) · [移植提示](#移植提示) · [上板验收](#上板验收) · [版本记录](./CHANGELOG.md)

本例适用于 STM32F103C8T6 和 122 × 250 单色 E0213A06 模组。上电后核对模组版本，播放三张黑白图片，然后让屏幕进入深度睡眠。复位开发板可重新播放。

> **适用范围**  本例使用屏内预先存储的刷新波形（OTP）。若无法确认版本，请向 AVD 技术人员提供屏幕背面和排线标识照片。程序只做基本兼容性检查，无法确认其他屏幕兼容。
>
> **发布状态**  当前为候选版。自有代码及图片的授权范围见[许可说明](#许可说明)。

## 预期画面

上电或复位后先全刷白屏，再按下表从左到右显示。前三帧每次刷新完成后等待 **1.5 秒**，然后开始下一帧的准备工作。实际切换时间还包括测温、传输和屏幕刷新。最后屏幕进入深度睡眠，保留 AVD 画面。

| 第 2 帧 · 局刷 | 第 3 帧 · 局刷 | 第 4 帧 · 全刷 |
| :---: | :---: | :---: |
| ![苹果](assets/APPLE.png) | ![鲸鱼](assets/WHALE.png) | ![AVD 标识](assets/AVD.png) |
| `APPLE` | `WHALE` | `AVD` |

预览按 122 × 250 的取模方向展示，逆时针旋转 90° 即可横向阅读。图片源文件见 [assets](assets/)，对应数组见 [pic.c](BSP/Picture/pic.c)。

## 准备工作

- **屏幕与驱动板**　E0213A06-AF-S 和配套驱动板。驱动板的 SDA 必须支持双向通信，程序会通过它读取版本和温度。
- **开发板**　STM32F103C8T6，外部晶振 **12 MHz**。若晶振频率不同，先按[移植提示](#移植提示)修改时钟配置。
- **下载与调试**　支持 SWD 的下载器。可选用串口适配器查看日志，单看演示画面无需连接串口。
- **开发环境**　Keil MDK，示例使用 Arm Compiler 5.06 update 7 和 Keil.STM32F1xx_DFP 2.4.1。工程已包含所需 HAL 和 CMSIS 文件，无需运行 CubeMX。

## 接线与构建

### 1. 断电接线

下表适用于配套驱动板。**请勿将裸屏排线直接接到 STM32。** 接线前请按驱动板规格书确认供电电压、逻辑电平和接口方向。无法确认时请先联系 AVD 技术人员。

```text
STM32F103C8T6          配套驱动板
        PB12 ────────→ CS
        PB13 ────────→ SCK
        PB15 ←───────→ SDA
         PB3 ────────→ DC
         PA8 ────────→ RST
         PB4 ←──────── BUSY
         GND ───────── GND
```

箭头表示信号方向。驱动板电源按其规格书单独核对，图中未画出供电线。

| 屏幕接口 | STM32F103C8T6 | 说明 |
| --- | --- | --- |
| 电源输入（如 VCC） | 按驱动板规格供电 | 请核对实际接口标识及额定电压 |
| GND | GND | 开发板与驱动板共地 |
| CS | PB12 | 低电平选中 |
| SCK | PB13 | SPI2 时钟 |
| SDA | PB15 | 单线半双工，读写共用 |
| DC | PB3 | 低为命令，高为数据 |
| RST | PA8 | 低电平复位 |
| BUSY | PB4 | 低电平表示忙 |

### 2. 编译工程

1. 解压后，在 Keil MDK 中打开 [MDK-ARM/EPD-code.uvprojx](MDK-ARM/EPD-code.uvprojx)，选择目标 `E0213A06`。
2. 执行 **Rebuild**，确认编译结果为 0 个错误。生成文件为 `MDK-ARM/EPD-code/E0213A06_Demo.hex`。

### 3. 下载并复位

1. 连接下载器与开发板的 SWD 接口。PB3、PB4 已用于屏幕控制，调试请选择 SWD。
2. 核对接线后上电，在 Keil 的 **Options for Target → Debug** 中选择对应下载器，将调试端口设为 **SW** 或 **SWD**。
3. 如需查看日志，将 PA9（TX）连接到串口适配器 RX 并共地。串口设置为 115200 波特率、8 位数据、无校验、1 位停止位。仅查看日志时无需连接 PA10（RX）。
4. 执行 **Flash → Download**，下载成功后按开发板复位键，对照[预期画面](#预期画面)。

## 上板验收

- 确认日志显示 `Panel check passed`。失败时先检查屏幕版本、SDA 双向连接和时钟。
- 确认温度与环境相符。
- 确认串口依次输出 `Frame 1` 至 `Frame 4`，模式依次为 GC、DU、DU、GC。屏幕先清白，再显示苹果、鲸鱼，最后保留 AVD。若局刷残影异常，先核对旧图与 OTP 波形。
- 常规 BUSY 等待上限为 30 秒，温度命令后的等待上限为 1 秒。超时后演示停止，检查接线和供电后复位重试。

## 常见问题

| 屏幕现象 | 建议操作 |
| --- | --- |
| 一直白屏或保留上次的画面 | 复位开发板并查看串口。先检查供电、共地和接线，再按下表排查版本读取。 |
| 停在苹果或鲸鱼画面 | 若一直没有下一帧，请检查最后一条串口日志。 |
| 停在 AVD 画面，断电后仍有画面 | 这是预期结果。电子纸断电后可保留画面，重新上电或复位可再次演示。 |
| 换图后出现错行或黑白颠倒 | 先换回原图验证，再检查每行是否为 16 字节、黑色是否编码为 0。 |

### 根据串口日志排查

| 现象 | 优先检查 |
| --- | --- |
| 没有日志或串口乱码 | PA9 接串口适配器 RX、共地、115200 8N1、晶振频率 |
| `Panel check failed` 或 `Unexpected panel revision` | PB15 双向通信、片选和屏幕版本，不要跳过版本检查 |
| `Temperature read failed` | 测温时的 BUSY 信号和 SDA 输入方向 |
| `EPD BUSY timeout` | PB4 电平、复位波形、驱动板供电 |
| 首帧正常、后续残影明显 | 上一帧图像、刷新模式和屏内波形配置 |

## 驱动接口

| 调用 | 用途 |
| --- | --- |
| `EPD_Init()` | 初始化屏幕并检查版本，深度睡眠后再次显示前也要调用。 |
| `EPD_SelectWaveform(mode)` | 每次写图前选择全刷（`EPD_FULL`）或局刷（`EPD_PARTIAL`）。 |
| `EPD_DisplayImage(new_dat, old_dat)` | 第一个参数传入要显示的图片，第二个参数传入上一张图片。 |
| `EPD_Sleep()` | 让屏幕进入深度睡眠，保留最后一张画面。 |

## 如何修改演示

[main.c](Core/Src/main.c) 在初始化 GPIO、USART1 和 SPI2 后执行以下流程。修改文件顶部的 `EPD_FRAME_INTERVAL_MS` 即可统一调整等待时间，单位为毫秒。

```c
#define EPD_FRAME_INTERVAL_MS 1500U

EPD_Init();
EPD_SelectWaveform(EPD_FULL);
EPD_DisplayImage(ALL_W, ALL_W);
HAL_Delay(EPD_FRAME_INTERVAL_MS);
EPD_SelectWaveform(EPD_PARTIAL);
EPD_DisplayImage(APPLE, ALL_W);
HAL_Delay(EPD_FRAME_INTERVAL_MS);
EPD_SelectWaveform(EPD_PARTIAL);
EPD_DisplayImage(WHALE, APPLE);
HAL_Delay(EPD_FRAME_INTERVAL_MS);
EPD_SelectWaveform(EPD_FULL);
EPD_DisplayImage(AVD, WHALE);
EPD_Sleep();
```

`EPD_DisplayImage(新图, 旧图)` 的第二个参数应与上一帧画面一致。上电时无法确认屏幕内容，示例以全白为旧图先全刷清屏。屏幕休眠后 MCU 循环执行 `__WFI()`，没有配置整板低功耗模式。再次显示前需调用 `EPD_Init()`。

### 替换图片

1. 准备 122 × 250 的单色图片。按从上到下、从左到右的顺序取模，高位在前，**白为 1，黑为 0**。每行有 16 字节，最后一个字节的高两位为像素，低六位补 1。全白帧填 `0xFF`。驱动直接发送数据，不取反。
2. 在 [pic.c](BSP/Picture/pic.c) 中定义 `const uint8_t MY_IMAGE[]`，只放像素数据，不含文件头或调色板。在文件末尾追加 `CHECK_FRAME(MY_IMAGE);`，编译时会核对长度是否为 4000 字节。保留空方括号，以免数组自动补零掩盖长度错误。
3. 在 [pic.h](BSP/Picture/pic.h) 中声明 `extern const uint8_t MY_IMAGE[];`。大小写必须与定义一致。
4. 同步更新当前帧的新图和下一帧的旧图。例如替换苹果时，将两次局刷改为以下调用，保留前后的全刷和休眠步骤。

```c
EPD_SelectWaveform(EPD_PARTIAL);
EPD_DisplayImage(MY_IMAGE, ALL_W);
HAL_Delay(EPD_FRAME_INTERVAL_MS);

EPD_SelectWaveform(EPD_PARTIAL);
EPD_DisplayImage(WHALE, MY_IMAGE);
HAL_Delay(EPD_FRAME_INTERVAL_MS);
```

### 刷新模式与温度

这里的局刷切换波形，仍然传输完整的新旧两帧。本例使用 GC 和 DU 两组波形。每帧根据温度和刷新模式选择波形。

0~50 ℃ 是查表值的限幅范围，实际工作温度以模组规格书为准。

此示例只调用屏内已有波形，不含 OTP 烧录程序。

## 代码阅读顺序

- [main.c](Core/Src/main.c) 完成板级初始化，依次显示三张图片，结束后等待中断。
- [E0213A06.c](BSP/EPD/E0213A06.c) 负责复位、核对模组版本、读取有符号温度、选择波形和刷新。演示结束后进入睡眠。
- [spi.c](Core/Src/spi.c) 管理硬件 SPI2。读命令和响应共用一次片选，读取温度前等待 BUSY。

## 目录与依赖

本项目的 Core、BSP 源文件和 Markdown 文档使用 UTF-8。若中文注释显示异常，请将编辑器编码设为 UTF-8。

- Core 放置 STM32 初始化和外设接口。
- BSP/EPD 放置屏幕驱动，BSP/Picture 保存三张示例图片和全白底图。
- Drivers 保留本例需要的 STM32F1 HAL 和 CMSIS，扩展其他外设时需补齐对应模块并更新 HAL 配置。
- MDK-ARM 包含工程和启动文件。工程目标为 STM32F103C8，设备包为 Keil.STM32F1xx_DFP 2.4.1。

## 移植提示

本例系统时钟为 72 MHz，APB1 为 36 MHz。SPI2 使用模式 0，写 9 MHz，读 1.125 MHz。

- 更换 MCU 时，先适配 GPIO、毫秒延时、计时和 SPI。修改晶振时同步检查 `SystemClock_Config()`、`stm32f1xx_hal_conf.h` 中的 `HSE_VALUE` 和 SPI 分频。
- 写命令时 DC 为低，写参数和图像时 DC 为高。单线读回时，命令与响应之间保持 CS 为低，并释放 SDA。读完恢复发送方向。只接单向输出的转接板无法完成模组版本和温度读取。
- 本例使用阻塞式调用。通信失败、版本不符或 BUSY 超时会进入 `Error_Handler()`，关中断并停机。集成到业务程序时，应按系统需求处理超时和恢复。

## 许可说明

保留 [STM32 HAL](Drivers/STM32F1xx_HAL_Driver/LICENSE.txt)、[CMSIS](Drivers/CMSIS/LICENSE.txt) 和 [STM32F1 设备支持](Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt) 各自的许可声明。HAL 与设备支持文件分别说明了软件包许可及其适用条件。Core 中的 ST 模板和启动文件保留原始声明。

项目自有程序代码采用 [MIT 许可证](../../LICENSE)。AVD 名称与标识、示例 PNG 和对应的图片数组不在该许可范围内。如需在其他产品中使用这些素材，请先联系 AVD 确认授权。
