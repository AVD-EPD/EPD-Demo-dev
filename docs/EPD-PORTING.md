# AVD 电子纸多型号开发手册

**交付目标**　每位开发者负责一个完整型号，提交一个可独立编译的工程。拿到任意两份同类型工程，维护者应能用相同的函数名找到初始化、选波形、写图、刷新和休眠的实现。

基准工程为 [2.13/E0213A06-AF-S](../2.13/E0213A06-AF-S/)。以下以 STM32 HAL、Keil 和单色全帧接口为基准。各型号独立编译，每个目标只链接一套 `EPD_*` 实现。

## 一、领到型号后，先确定改动范围

| 情况 | 保持一致 | 主要修改 |
| --- | --- | --- |
| 换尺寸，主控和接口不变 | 函数名、参数顺序、分层、演示结构 | 型号文件、尺寸、图片、控制器参数及工程引用 |
| 同尺寸换控制器或后缀 | 上层调用方式 | 核对复位、命令、RAM 布局、波形、温度、读回与休眠 |
| 换开发板或 SPI 外设 | 屏幕公共接口 | 时钟、引脚、外设初始化、SPI 收发和调试串口 |
| 只支持全刷 | 新图在前、旧图在后，保留演示顺序 | 每帧显式使用 `EPD_FULL`，说明不支持局刷 |
| 多色、多平面或不同位深 | 目录、模块职责和可复用的接口 | 先确定每个指针的数据布局与长度；若现有接口无法表达，先与维护者约定扩展签名 |

**判断原则**　同一主控、同一功能的工程，`main.c` 主要差异应集中在型号头文件、启动日志和确有必要的模式调整。若在 `main.c` 中出现控制器命令、温度换算或逐字节 SPI 写入，应先检查这些逻辑是否应放回驱动。

## 二、复制工程与改名

以下用 `MODEL` 表示目标型号的驱动短名。参考工程的完整型号是 `E0213A06-AF-S`，短名是 `E0213A06`。同一短名存在多个后缀时，保留独立的完整型号目录，避免相互覆盖。

| 文件或设置 | 参考工程 | 新工程处理 |
| --- | --- | --- |
| 工程目录 | `2.13/E0213A06-AF-S/` | `尺寸/完整型号/` |
| 模组源码、头文件 | `BSP/EPD/E0213A06.c`、`E0213A06.h` | 改为 `MODEL.c`、`MODEL.h`，同步头文件保护宏 |
| 型号头文件引用 | 驱动 .c、`Core/Src/main.c`、`BSP/Picture/pic.c` | 三处都改为目标头文件 |
| 图片资源 | `BSP/Picture/pic.c`、`pic.h`、`assets/` | 保留文件名，换成目标尺寸数据和原图 |
| Keil 工程 | `MDK-ARM/EPD-code.uvprojx` | 保留工程文件名；修改 Target、Output Name、驱动文件名及路径 |
| Keil 目标与输出 | `E0213A06`、`E0213A06_Demo` | `MODEL`、`MODEL_Demo` |
| 串口与文档 | 启动日志、README、CHANGELOG | 标注实际型号、主控、驱动板与验证状态 |

复制后在新目录搜索 `E0213A06`、`122`、`250`、`4000`，逐处确认。不要批量替换图片字节或寄存器常量。检查 Keil 的 `BSP/EPD` 和 `BSP/Picture` 分组，确保源文件来自新目录。

## 三、公共接口按此定义

以下声明来自 [E0213A06.h](../2.13/E0213A06-AF-S/BSP/EPD/E0213A06.h)。同功能接口沿用原有大小写、返回类型、参数类型和参数顺序。`MODEL` 只用于文件、工程和日志，公共函数继续使用 `EPD_` 前缀。

~~~c
#include <stdint.h>

typedef enum
{
    EPD_FULL = 0,
    EPD_PARTIAL = 1
} EPD_RefreshMode;

void EPD_Init(void);
int8_t EPD_ReadTemperature(void);
void EPD_SelectWaveform(EPD_RefreshMode mode);
void EPD_DisplayImage(const uint8_t *new_dat, const uint8_t *old_dat);
void EPD_Sleep(void);
~~~

| 函数 | 调用时机与完成条件 |
| --- | --- |
| `EPD_Init` | 板级初始化完成后调用。复位、等待就绪，按型号要求检查版本。深度睡眠后再次使用前重新初始化。 |
| `EPD_ReadTemperature` | 参考型号返回有符号摄氏温度。由波形选择流程调用，主程序无需重复读取。无传感器时说明温度来源，不返回伪造读数。 |
| `EPD_SelectWaveform` | 每帧写图前调用一次，完成该帧需要的模式选择和上电准备。不能把不支持的模式当作成功。 |
| `EPD_DisplayImage` | 参数依次为目标图、上一帧图。参考实现要求两个指针非空，均指向完整帧。刷新结束并完成必要的关电步骤后返回。 |
| `EPD_Sleep` | 最后一帧完成后调用，让屏幕保留画面。主控是否休眠由主程序另行决定。 |

**保留接口语义。** 不要给每个型号各自起名为 `EPD_ShowPic`、`Display_BMP` 或 `MODEL_Display`。若模组不需要旧图，可在驱动内部省略旧图写入，主程序仍按统一方式传参。没有对应硬件能力的可选操作，在型号说明里写清差异，避免空函数假装支持。

## 四、主程序按这个顺序调用

下方节选自 [main.c](../2.13/E0213A06-AF-S/Core/Src/main.c)。复制整个参考工程时保留文件后面的时钟配置和错误处理。移植到新型号时替换头文件与启动日志。

~~~c
/* E0213A06-AF-S: clear (GC), APPLE (DU), WHALE (DU), AVD (GC), sleep. */
#include "main.h"
#include <stdio.h>

/* 板级外设 */
#include "gpio.h"
#include "spi.h"
#include "usart.h"

/* 屏幕驱动和图片资源 */
#include "E0213A06.h"
#include "pic.h"

#define EPD_FRAME_INTERVAL_MS 1500U

void SystemClock_Config(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();
    MX_SPI2_Init();

    printf("E0213A06 display demo\r\n");
    EPD_Init();

    /* EPD_DisplayImage(new image, previous image). */
    printf("Frame 1\r\n");
    EPD_SelectWaveform(EPD_FULL);
    EPD_DisplayImage(ALL_W, ALL_W);
    HAL_Delay(EPD_FRAME_INTERVAL_MS);

    printf("Frame 2\r\n");
    EPD_SelectWaveform(EPD_PARTIAL);
    EPD_DisplayImage(APPLE, ALL_W);
    HAL_Delay(EPD_FRAME_INTERVAL_MS);

    printf("Frame 3\r\n");
    EPD_SelectWaveform(EPD_PARTIAL);
    EPD_DisplayImage(WHALE, APPLE);
    HAL_Delay(EPD_FRAME_INTERVAL_MS);

    printf("Frame 4\r\n");
    EPD_SelectWaveform(EPD_FULL);
    EPD_DisplayImage(AVD, WHALE);

    EPD_Sleep();

    /* 不再回白或重复刷新。屏幕休眠后保留最后一帧。 */
    for (;;) { __WFI(); }
}
~~~

**最容易写反的地方**　从苹果换到鲸鱼时，应用层调用 `EPD_DisplayImage(WHALE, APPLE)`。E0213A06 驱动先发送旧图 APPLE，再发送新图 WHALE。形参顺序与总线写入顺序分别遵循公共接口和具体控制器协议。

每帧从刷新结束开始计时，参考等待为 1500 毫秒，实际画面切换还包含下一帧的准备与刷新时间。若替换中间一张图，下一次调用的第二个参数也要改。刷新失败后不能把失败的目标图当作已显示画面。

## 五、驱动内部怎么拆分

对照 [E0213A06.c](../2.13/E0213A06-AF-S/BSP/EPD/E0213A06.c)。只在驱动文件内使用的函数保留 `static`，不放入公共头文件。以下是参考型号的调用关系，括号中的具体步骤按目标控制器实现。

~~~text
EPD_Init
  ├─ EPD_Reset
  ├─ EPD_WaitBusy
  └─ EPD_CheckRevision → EPD_SPI_ReadFrame

EPD_SelectWaveform(mode)
  ├─ 检查 mode，复位并等待就绪
  ├─ EPD_ReadTemperature → EPD_SPI_ReadFrame
  ├─ EPD_GetWaveformValue(mode, temperature)
  └─ 写波形配置，开启驱动电源并等待就绪

EPD_DisplayImage(new_dat, old_dat)
  ├─ 检查指针
  ├─ EPD_WriteImage(0x10, old_dat)
  ├─ EPD_WriteImage(0x13, new_dat)
  └─ EPD_Update → 上电、刷新、关电，各阶段等待就绪

EPD_Sleep → 发送深度睡眠命令及参数
~~~

| 参考工程内部函数 | 目标型号的改动点 |
| --- | --- |
| `static void EPD_Reset(void)` | 复位电平、脉宽、释放后的时序 |
| `static void EPD_WaitBusy(void)` | BUSY 有效电平与超时。用计时差判断超时，故障时终止本次流程。 |
| `static void EPD_CheckRevision(void)` | 读回协议、空字节、有效字段和版本判断。无读回能力时记录替代验证方式。 |
| `static uint8_t EPD_GetWaveformValue(EPD_RefreshMode mode, int8_t temperature)` | 参考型号将温度映射到 GC 或 DU 波形。目标型号按自身波形表实现。 |
| `static void EPD_WriteImage(uint8_t command, const uint8_t *image)` | RAM 命令、起始地址、传输长度、方向、位序与极性 |
| `static void EPD_Update(void)` | 实际上电、刷新、关电命令和各阶段等待条件 |

不要直接复制版本字节、温度偏移、OTP 表、复位次数、命令值或超时值。目标型号不具备某个步骤时，按实际协议组织内部调用，不强行发送参考型号的命令。

## 六、板级接口与命名

| 位置 | 沿用的名称 | 职责 |
| --- | --- | --- |
| `Core/Inc/main.h` | `EPD_SPI_CS_Pin`、`EPD_DC_Pin`、`EPD_Reset_Pin`、`EPD_Busy_Pin` 及相应的 `_GPIO_Port` | 端口、引脚映射 |
| `Core/Inc/gpio.h` | `EPD_CS_H/L`、`EPD_DC_H/L`、`EPD_Reset_H/L`、`EPD_BUSY_STATUS` | 控制线电平和 BUSY 采样；H/L 表示两条宏，例如 `EPD_CS_H` 与 `EPD_CS_L` |
| `Core/Src/spi.c` | `SPI2_Write_Cmd`、`SPI2_Write_Data`、`EPD_SPI_ReadFrame` | 片选、DC、速率、方向及收发 |
| `Core/Src/usart.c` | `MX_USART1_UART_Init`、`fputc` | 调试串口和日志输出 |
| `Core/Src/main.c` | `SystemClock_Config`、`Error_Handler` | 系统时钟与演示错误处理 |

参考 [spi.h](../2.13/E0213A06-AF-S/Core/Inc/spi.h) 的原型如下。

~~~c
void SPI2_Write_Cmd(uint8_t value);
void SPI2_Write_Data(uint8_t value);
HAL_StatusTypeDef EPD_SPI_ReadFrame(uint8_t cmd, uint8_t *frame,
                                    uint16_t length, uint8_t wait_busy);
~~~

`length` 包括协议要求的空字节。参考工程读版本传 `wait_busy = 0`，读温度传 `1`。单线读回期间维持片选，读完或失败都释放片选并恢复写方向。换 SPI 外设时同步修改初始化函数、句柄、引脚、时钟、底层收发函数和调用点，保持 `EPD_*` 上层接口稳定。

## 七、图像数据按型号重新生成

- 模组头文件统一提供 `EPD_ROW_BYTES`、`EPD_ROWS`、`EPD_FRAME_BYTES`。对按行补齐到整字节的单色图，行字节数为 `(写入宽度 + 7) / 8` 的整数商。帧长度为行字节数乘行数。控制器要求额外对齐时按实际跨度计算。
- 参考型号每行 16 字节，共 250 行、4000 字节。高位在前，白 1、黑 0，行尾补六个 1，驱动不取反。其他型号逐项确认。换尺寸要重新生成四组数组，包括全白图。
- `pic.h` 仅声明，`pic.c` 负责定义和编译期检查。两处都使用空方括号，让编译器按初始化数据推断长度。标识符大小写必须一致。

~~~c
/* BSP/Picture/pic.h */
extern const uint8_t ALL_W[];
extern const uint8_t APPLE[];
extern const uint8_t WHALE[];
extern const uint8_t AVD[];
~~~

在 `pic.c` 的全部数组定义后保留以下检查。每增加一个同格式数组，追加一行检查。

~~~c
#define CHECK_FRAME(name) typedef char name##_size_check[(sizeof(name) == EPD_FRAME_BYTES) ? 1 : -1]

CHECK_FRAME(ALL_W);
CHECK_FRAME(APPLE);
CHECK_FRAME(WHALE);
CHECK_FRAME(AVD);
~~~

该检查只验证总字节数。还应将数据按实际行跨度解码，与 PNG 逐像素比较，并上板确认旋转方向、边缘、黑白和残影。

## 八、多人并行开发与交接

建议每位负责人在自己的型号目录内完成开发，使用独立分支。公共模板、首页和尺寸索引由一位维护者汇总，减少多人同时修改同一张表产生的冲突。若发现公共接口需要调整，先列出旧签名、新签名和受影响型号，确认后再同步。

### 负责人提交前逐项检查

- [ ] 工程目标、启动日志、头文件和驱动源文件都指向本型号，单独复制型号目录可以完整构建。
- [ ] 与基准工程对比公共声明、主程序调用顺序和新旧图参数，说明所有功能差异。
- [ ] 每张图片有长度检查，源图与数组对应。三次等待统一使用间隔宏。
- [ ] 按实际硬件验证上电、复位、波形、显示顺序、末帧保持和再次唤醒。未测项标注“未验证”。
- [ ] 验证异常路径可结束等待，通信失败后不会继续发送下一帧。
- [ ] 附型号 README、CHANGELOG、原图、必要依赖和许可声明，不包含构建缓存及个人路径。

- [ ] 用测试副本删去一个图片字节，确认编译检查报错。恢复后完整构建，记录警告数、Flash 和 RAM 占用。
- [ ] 使用 UTF-8 保存自有源码及文档，工程使用相对路径。检查首页、尺寸索引、型号说明和图片链接的大小写。
- [ ] 检查待提交文件，排除个人路径、密钥、客户资料和未经授权的素材。第三方组件保留原许可，图片和标识的使用范围见[许可说明](../2.13/E0213A06-AF-S/README.md#许可说明)。

### 可直接复制的交接单

~~~text
完整型号 / 负责人 / 分支：
参考工程版本或提交号：
主控、驱动板、规格书版本：
工程路径、Keil 目标、工具链：
分辨率、行跨度、帧长度、颜色编码：
支持的刷新模式、演示顺序与等待时间：
与 E0213A06 的差异（接口 / 协议 / 波形 / 取模）：
干净构建结果（错误、警告、Flash、RAM）：
实机验证结果、日志或照片：
未验证项、已知限制：
~~~

型号说明可从 [README 模板](model-readme-template.md) 开始填写。
