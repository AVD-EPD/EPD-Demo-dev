[全部尺寸](../../README.md#models) › [2.13″ 工程列表](../README.md) › E0213A06

# STM32F103 驱动 E0213A06 墨水屏

[接线与构建](#接线与构建) · [修改演示](#如何修改演示) · [移植提示](#移植提示) · [上板验收](#上板验收) · [版本记录](./CHANGELOG.md)

本例适用于 STM32F103C8T6 和 122 × 250 单色 E0213A06 模组。上电后检查 REV，播放三张黑白图片，然后让屏幕进入深度睡眠。复位开发板可重新播放。

> **适用范围**  请先核对模组版本和屏内 OTP 波形配置。程序检查 REV 标识 `42 57`，不会读取并验证整个 OTP。仅凭尺寸、分辨率或 REV 相同，无法确认其他屏幕兼容。
>
> **发布状态**  当前为候选版。自有代码及图片的授权范围见[许可说明](#许可说明)。

## 接线与构建

| 屏幕接口 | STM32F103C8T6 | 说明 |
| --- | --- | --- |
| CS | PB12 | 低电平选中 |
| SCK | PB13 | SPI2 时钟 |
| SDA | PB15 | 单线半双工，读写共用 |
| DC | PB3 | 低为命令，高为数据 |
| RST | PA8 | 低电平复位 |
| BUSY | PB4 | 低电平表示忙 |

表中是 MCU 与配套驱动板之间的信号连接，不是裸屏排线的引脚顺序。请按实际硬件确认供电与连接器引脚，共地后再通信。PB3、PB4 用作 GPIO，调试使用 SWD。

1. 用 Keil MDK 打开 [EPD-code.uvprojx](MDK-ARM/EPD-code.uvprojx)，选择 E0213A06。已用 Arm Compiler 5.06 update 7 编译。中文 C 源码和头文件按 GB2312 保存，Markdown 使用 UTF-8。编辑器没有 GB2312 选项时可用 GBK 打开，保存时请避免引入 GB2312 以外的字符。
2. 确认外部晶振为 12 MHz。系统时钟为 72 MHz，APB1 为 36 MHz。SPI2 使用模式 0，写 9 MHz，读 1.125 MHz。
3. 执行 Rebuild，生成 `MDK-ARM/EPD-code/E0213A06_Demo.hex`。使用 SWD 下载。USART1 的 TX 为 PA9，RX 为 PA10，串口参数为 115200、8N1。
4. 复位后观察 REV、每帧温度、刷新模式和 E5 的日志。本项目直接使用 Keil 工程，已包含所需的 HAL 和 CMSIS 子集，不需要通过 CubeMX 生成源码。

## 如何修改演示

以下代码在 GPIO、USART1 和 SPI2 初始化完成后执行。

```c
EPD_Init();
EPD_SelectWaveform(EPD_FULL);
EPD_DisplayImage(BW_ZY, ALL_W);
EPD_SelectWaveform(EPD_PARTIAL);
EPD_DisplayImage(BW_SX, BW_ZY);
EPD_SelectWaveform(EPD_PARTIAL);
EPD_DisplayImage(PT_122H_250V, BW_SX);
EPD_Sleep();
```

深度睡眠后要再次显示，先调用 `EPD_Init()`。若不能确定当前画面，按示例从全刷开始。屏幕休眠后 MCU 在循环中执行 `__WFI()`，本例没有配置整板低功耗模式。

在 [main.c](Core/Src/main.c) 中逐张写图。先用 `EPD_SelectWaveform()` 选择刷新模式，再调用 `EPD_DisplayImage(新图, 旧图)`。第一张以全白为旧图，后续每张的旧图都填上一张的新图。

| 帧 | 旧图 | 新图 | 模式 | 写入 0xE5 |
| --- | --- | --- | --- | --- |
| 1 | ALL_W | BW_ZY | 全刷 | T |
| 2 | BW_ZY | BW_SX | 局刷 | max(51, T + 50) |
| 3 | BW_SX | PT_122H_250V | 局刷 | max(51, T + 50) |

### 替换图片

1. 生成 122 × 250 的单色像素数据，按行排列，每字节高位在前，黑为 1，白为 0。每行最后一个字节仅使用最高两位，低六位补 0。不要包含 BMP 文件头或调色板。
2. 在 [pic.c](BSP/Picture/pic.c) 中定义 `const uint8_t` 数组，在 [pic.h](BSP/Picture/pic.h) 中添加对应的 `extern` 声明。每行 16 字节，250 行共 4000 字节。驱动会取反，白底数组应填 0x00。接口不接收长度参数，调用前请核对数组大小。
3. 替换当前帧的新图，同时替换下一帧的旧图。例如第二帧改用 `MY_IMAGE`，第三帧就应调用 `EPD_DisplayImage(PT_122H_250V, MY_IMAGE)`。

### 刷新模式与温度

这里的局刷切换波形，仍然传输完整的新旧两帧。本例使用 GC 和 DU 两组波形。每帧先确定模式，复位后读取内部温度，再将读数限制在 0~50 ℃ 得到 T。发送 0xE0 = 0x02 后，用上表计算的值写入 0xE5。50 仍属于 GC，局刷最低写 51。

0~50 ℃ 是查表值的限幅范围，实际工作温度以模组规格书为准。

本例要求有效 Bank 的温区分界为 `05 0A 14 1E 28 32 37 3C 46 50 5A`。GC 使用 TR0~TR5，DU 使用 TR6~TR11。两组分界并非完全对称，当前同一模式内六组 LUT 相同。此示例只调用屏内已有波形，不含 OTP 烧录程序。

## 代码阅读顺序

- [main.c](Core/Src/main.c) 完成板级初始化，依次显示三张图片，结束后等待中断。
- [E0213A06.c](BSP/EPD/E0213A06.c) 负责复位、检查 REV、读取有符号温度、选择波形和刷新。旧图写入 0x10，新图写入 0x13，0x12 开始刷新。最后发送 0x07 和 0xA5 进入睡眠。
- [spi.c](Core/Src/spi.c) 管理硬件 SPI2。读命令和响应共用一次片选，读取温度前等待 BUSY。REV 响应包含一个空字节。

## 目录与依赖

- Core 放置 STM32 初始化和外设接口。
- BSP/EPD 放置屏幕驱动，BSP/Picture 保存三张示例图片和全白底图。
- Drivers 保留本例需要的 STM32F1 HAL 和 CMSIS，扩展其他外设时需补齐对应模块并更新 HAL 配置。
- MDK-ARM 包含工程和启动文件。工程目标为 STM32F103C8，设备包为 Keil.STM32F1xx_DFP 2.4.1。

## 移植提示

- 更换 MCU 时，先适配 GPIO、毫秒延时、计时和 SPI。修改晶振时同步检查 `SystemClock_Config()`、`stm32f1xx_hal_conf.h` 中的 `HSE_VALUE` 和 SPI 分频。
- 写命令时 DC 为低，写参数和图像时 DC 为高。单线读回时，命令与响应之间保持 CS 为低，并释放 SDA。读完恢复发送方向。只接单向输出的转接板无法完成 REV 和温度读取。
- 本例使用阻塞式调用。通信失败、版本不符或 BUSY 超时会进入 `Error_Handler()`，关中断并停机。集成到业务程序时，应按系统需求处理超时和恢复。

## 上板验收

- 检查 REV 前两项日志为 42、57。失败时先检查屏幕版本、SDA 双向连接和时钟。
- 确认温度与环境相符。例如读回 0xFB 时应显示 -5，三帧温度相同时首帧 E5 为 0x00，后两帧为 0x33。19 ℃ 时分别为 0x13 和 0x45。
- 确认依次全刷一次、局刷两次，第三张停留且不回白。若局刷残影异常，先核对旧图与 OTP 波形。
- 常规 BUSY 等待上限为 30 秒，温度命令后的等待上限为 1 秒。超时后演示停止，检查接线和供电后复位重试。

### 根据串口日志排查

| 现象 | 优先检查 |
| --- | --- |
| 没有日志或串口乱码 | PA9 接串口适配器 RX、共地、115200 8N1、晶振频率 |
| `REV read failed` 或 `Unexpected panel revision` | PB15 双向通信、片选和屏幕版本，保留版本检查 |
| `Temperature read failed` | 0x40 后的 BUSY 信号和 SDA 输入方向 |
| `EPD BUSY timeout` | PB4 电平、复位波形、驱动板供电 |
| 首帧正常、后续残影明显 | 上一帧图像、E5 值和屏内波形配置 |

## 许可说明

保留 [STM32 HAL](Drivers/STM32F1xx_HAL_Driver/LICENSE.txt)、[CMSIS](Drivers/CMSIS/LICENSE.txt) 和 [STM32F1 设备支持](Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt) 各自的许可声明。HAL 与设备支持文件分别说明了软件包许可及其适用条件。Core 中的 ST 模板和启动文件保留原始声明。

当前未指定项目自有代码及示例图片的开源许可证。第三方组件的许可不代表对这些内容的授权。
