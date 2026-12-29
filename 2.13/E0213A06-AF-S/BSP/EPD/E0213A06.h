#ifndef E0213A06_H
#define E0213A06_H

#include <stdint.h>

/* 有效宽度 122 像素，每行补齐到 16 字节，共 250 行。 */
#define EPD_ROW_BYTES   16U
#define EPD_ROWS        250U
#define EPD_FRAME_BYTES (EPD_ROW_BYTES * EPD_ROWS)

typedef enum
{
    /** GC 全刷，本例用于首帧清屏和末帧显示 AVD。 */
    EPD_FULL = 0,
    /** DU 局刷，仍需传入完整的新旧两帧。 */
    EPD_PARTIAL = 1
} EPD_RefreshMode;

/**
 * @brief 复位屏幕，等待空闲并检查版本标识。
 * @pre 已初始化 GPIO、调试串口和 SPI2。
 * @note 版本检查失败时进入 Error_Handler()。深度睡眠后再次显示前需重新初始化。
 */
void EPD_Init(void);
/** @brief 最后一帧刷新完成后让屏幕进入深度睡眠，保留当前画面。 */
void EPD_Sleep(void);

/**
 * @brief 读取屏内传感器温度。
 * @return 有符号温度（摄氏度），未按波形表范围限幅。
 * @note EPD_SelectWaveform() 会自动测温，正常刷新无需额外调用。
 */
int8_t EPD_ReadTemperature(void);
/**
 * @brief 每帧写图前调用一次，复位、测温、选择波形并开启驱动电源。
 * @param mode EPD_FULL 选择 GC 全刷，EPD_PARTIAL 选择 DU 局刷。
 */
void EPD_SelectWaveform(EPD_RefreshMode mode);
/**
 * @brief 写入两帧数据，触发刷新并等待完成，随后关闭驱动电源。
 * @param[in] new_dat 要显示的新图，长度为 EPD_FRAME_BYTES。
 * @param[in] old_dat 刷新前的画面，长度同上。本例首帧全刷使用 ALL_W。
 * @pre 本帧已调用 EPD_SelectWaveform()，传入空指针会停止演示，调用方需保证每个数组至少有 4000 字节。
 * @note 局刷依赖像素的前后状态。旧图应与当前画面一致，否则可能出现残影。
 */
void EPD_DisplayImage(const uint8_t *new_dat, const uint8_t *old_dat);

#endif
