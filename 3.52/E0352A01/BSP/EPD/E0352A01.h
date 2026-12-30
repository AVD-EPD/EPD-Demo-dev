#ifndef E0352A01_H
#define E0352A01_H

#include <stdint.h>

/* 240 x 360, 1 bit per pixel, 30 bytes per row. */
#define EPD_ROW_BYTES   30U
#define EPD_ROWS        360U
#define EPD_FRAME_BYTES (EPD_ROW_BYTES * EPD_ROWS)

typedef enum
{
    /** GC full refresh. OTP 0xE5 = ambient temperature, 0~50 C. */
    EPD_FULL = 0,
    /** DU partial refresh. OTP 0xE5 = ambient + 50. Both frames are still full size. */
    EPD_PARTIAL = 1
} EPD_RefreshMode;

/**
 * @brief Reset the panel, wait until idle, and check the version ID.
 * @pre Initialize GPIO, the debug UART, and SPI2 first.
 * @note A failed version check calls Error_Handler(). Reinitialize after deep sleep before updating the display.
 */
void EPD_Init(void);
/** @brief Put the panel into deep sleep after the last refresh. The image remains visible. */
void EPD_Sleep(void);

/**
 * @brief Return the ambient temperature used to select an OTP waveform table.
 * @return Signed temperature in degrees Celsius.
 * @note This demo does not read the UC8253 sensor. It returns the assumed ambient
 *       value used for 0xE5. Do not treat the result as a live measurement.
 */
int8_t EPD_ReadTemperature(void);
/**
 * @brief Call once before writing each frame to reset the panel and select the OTP waveform.
 * @param mode EPD_FULL selects GC and EPD_PARTIAL selects DU (ambient + 50).
 */
void EPD_SelectWaveform(EPD_RefreshMode mode);
/**
 * @brief Write both frames and trigger a refresh with 0x17 = 0xA5.
 * @param[in] new_dat New image to display (EPD_FRAME_BYTES bytes).
 * @param[in] old_dat Previous image of the same size. The demo uses ALL_W for the first full refresh.
 * @pre Call EPD_SelectWaveform() for this frame first. Each buffer must hold at least 10800 bytes. A null pointer stops the demo.
 * @note Partial refresh depends on pixel transitions. Match the old frame to the displayed image to avoid ghosting.
 */
void EPD_DisplayImage(const uint8_t *new_dat, const uint8_t *old_dat);

#endif
