#ifndef __OLED_H
#define __OLED_H

#include "stm32f10x.h"

/* ============================================================
 * oled.h  —  SSD1306 0.96寸 128×64 OLED 软件I2C驱动
 *
 * 引脚定义：
 *   SCL → PB6  （推挽输出）
 *   SDA → PB7  （推挽输出，软件模拟开漏）
 *
 * I2C 设备地址：0x78 (7bit地址0x3C, 写操作左移1位)
 * ============================================================ */

/* ---------- 屏幕参数 ---------- */
#define OLED_WIDTH   128
#define OLED_HEIGHT   64
#define OLED_PAGES     8   /* 64 / 8 */

/* ---------- 字体大小 ---------- */
#define OLED_FONT_6x8   1
#define OLED_FONT_8x16  2

/* ---------- 对外接口 ---------- */
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Fill(uint8_t data);
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/* 字符显示
 *   col  : 列像素坐标 0~127
 *   row  : 行（PAGE）坐标 0~7（对应像素行 0/8/16/24/32/40/48/56）
 *   size : OLED_FONT_6x8 或 OLED_FONT_8x16
 */
void OLED_ShowChar(uint8_t col, uint8_t row, char ch, uint8_t size);
void OLED_ShowString(uint8_t col, uint8_t row, const char *str, uint8_t size);
void OLED_ShowNum(uint8_t col, uint8_t row, int32_t num, uint8_t len, uint8_t size);
void OLED_ShowSignedNum(uint8_t col, uint8_t row, int32_t num, uint8_t len, uint8_t size);

/* 刷新缓冲区到屏幕（所有绘制均先写缓冲区，调用此函数后生效） */
void OLED_Refresh(void);

/* 单行反色（用于菜单选中项高亮）
 *   row : PAGE 行 0~7
 *   y2  : 结束PAGE行（含）
 */
void OLED_InvertRow(uint8_t row_start, uint8_t row_end);

#endif /* __OLED_H */
