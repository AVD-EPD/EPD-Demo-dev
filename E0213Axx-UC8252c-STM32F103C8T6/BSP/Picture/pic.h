#ifndef EPD_PIC_H
#define EPD_PIC_H

#include <stdint.h>

/* 单色位图，每像素 1 位。每行高位在前，122 个有效像素后补 6 个零，
   共 16 字节。250 行共 4000 字节。数组中 0 表示白，1 表示黑。
   EPD_WriteImage() 发送时统一取反，制作图片时不要重复取反。 */
extern const uint8_t PT_122H_250V[];

extern const uint8_t BW_ZY[];

extern const uint8_t BW_SX[];

extern const uint8_t ALL_W[];

#endif // !EPD_PIC_H
