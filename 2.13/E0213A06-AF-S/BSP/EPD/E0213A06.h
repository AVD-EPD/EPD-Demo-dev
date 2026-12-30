#ifndef E0213A06_H
#define E0213A06_H

#include <stdint.h>

/* Each of the 250 rows contains 122 visible pixels padded to 16 bytes. */
#define EPD_ROW_BYTES   16U
#define EPD_ROWS        250U
#define EPD_FRAME_BYTES (EPD_ROW_BYTES * EPD_ROWS)

typedef enum
{
    /** GC full refresh clears the first frame and displays AVD on the last frame. */
    EPD_FULL = 0,
    /** DU partial refresh still requires both complete frames. */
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
 * @brief Read the internal panel temperature sensor.
 * @return Signed temperature in degrees Celsius, without clamping to the waveform table range.
 * @note EPD_SelectWaveform() reads the temperature automatically during normal updates.
 */
int8_t EPD_ReadTemperature(void);
/**
 * @brief Call once before writing each frame to reset the panel, read the temperature, select the waveform, and power on the driver.
 * @param mode EPD_FULL selects GC full refresh and EPD_PARTIAL selects DU partial refresh.
 */
void EPD_SelectWaveform(EPD_RefreshMode mode);
/**
 * @brief Write both frames, trigger a refresh, wait for completion, then power off the driver.
 * @param[in] new_dat New image to display (EPD_FRAME_BYTES bytes).
 * @param[in] old_dat Previous image of the same size. The demo uses ALL_W for the first full refresh.
 * @pre Call EPD_SelectWaveform() for this frame first. Each buffer must hold at least 4000 bytes. A null pointer stops the demo.
 * @note Partial refresh depends on pixel transitions. Match the old frame to the displayed image to avoid ghosting.
 */
void EPD_DisplayImage(const uint8_t *new_dat, const uint8_t *old_dat);

#endif
