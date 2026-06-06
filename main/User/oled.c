#include "oled.h"
#include "font.h"
#include <string.h>
#include <stdlib.h>

/* ============================================================
 * oled.c  —  SSD1306 128×64 软件 I2C 驱动实现
 * ============================================================ */

/* -------------------- 引脚操作宏 -------------------- */
#define OLED_SCL_PORT   GPIOB
#define OLED_SDA_PORT   GPIOB
#define OLED_SCL_PIN    GPIO_Pin_6
#define OLED_SDA_PIN    GPIO_Pin_7

#define OLED_SCL_H()    GPIO_SetBits(OLED_SCL_PORT, OLED_SCL_PIN)
#define OLED_SCL_L()    GPIO_ResetBits(OLED_SCL_PORT, OLED_SCL_PIN)
#define OLED_SDA_H()    GPIO_SetBits(OLED_SDA_PORT, OLED_SDA_PIN)
#define OLED_SDA_L()    GPIO_ResetBits(OLED_SDA_PORT, OLED_SDA_PIN)

/* SSD1306 I2C 写地址 */
#define OLED_I2C_ADDR   0x78

/* -------------------- GRAM 缓冲区 -------------------- */
/* 128列 × 8页，每字节对应一列中8个像素 */
static uint8_t OLED_GRAM[OLED_PAGES][OLED_WIDTH];

/* ==================== 软件 I2C 底层 ==================== */

static void I2C_Delay(void)
{
    /* 约 5us 延时，72MHz 下约 360 个空指令 */
    uint8_t i = 10;
    while (i--);
}

static void I2C_Start(void)
{
    OLED_SDA_H();
    OLED_SCL_H();
    I2C_Delay();
    OLED_SDA_L();   /* SDA 下降沿（SCL 高期间）= START */
    I2C_Delay();
    OLED_SCL_L();
}

static void I2C_Stop(void)
{
    OLED_SDA_L();
    OLED_SCL_H();
    I2C_Delay();
    OLED_SDA_H();   /* SDA 上升沿（SCL 高期间）= STOP */
    I2C_Delay();
}

static void I2C_WriteByte(uint8_t byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        if (byte & 0x80)
            OLED_SDA_H();
        else
            OLED_SDA_L();
        byte <<= 1;
        I2C_Delay();
        OLED_SCL_H();
        I2C_Delay();
        OLED_SCL_L();
    }
    /* ACK：释放SDA等待从机拉低，此处忽略ACK检测 */
    OLED_SDA_H();
    I2C_Delay();
    OLED_SCL_H();
    I2C_Delay();
    OLED_SCL_L();
}

/* ==================== SSD1306 命令/数据发送 ==================== */

/* 发送控制字节 + 1字节命令 */
static void OLED_WriteCmd(uint8_t cmd)
{
    I2C_Start();
    I2C_WriteByte(OLED_I2C_ADDR); /* 从机地址+写 */
    I2C_WriteByte(0x00);           /* Co=0, D/C#=0 → 命令流 */
    I2C_WriteByte(cmd);
    I2C_Stop();
}

/* 发送控制字节 + 1字节数据 */
static void OLED_WriteData(uint8_t data)
{
    I2C_Start();
    I2C_WriteByte(OLED_I2C_ADDR);
    I2C_WriteByte(0x40);           /* Co=0, D/C#=1 → 数据流 */
    I2C_WriteByte(data);
    I2C_Stop();
}

/* ==================== GPIO 初始化 ==================== */

static void OLED_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = OLED_SCL_PIN | OLED_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;  /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    OLED_SCL_H();
    OLED_SDA_H();
}

/* ==================== SSD1306 初始化序列 ==================== */

void OLED_Init(void)
{
    uint8_t i;

    OLED_GPIO_Init();

    /* 上电等待 */
    for (i = 0; i < 200; i++) { I2C_Delay(); }

    OLED_WriteCmd(0xAE); /* 关显示 */
    OLED_WriteCmd(0x20); /* 内存寻址模式 */
    OLED_WriteCmd(0x10); /*   水平寻址 → 页寻址（0x10）*/
    OLED_WriteCmd(0xB0); /* 设置页起始地址 Page0 */
    OLED_WriteCmd(0xC8); /* COM 扫描方向：从上到下 */
    OLED_WriteCmd(0x00); /* 列低4位起始地址 = 0 */
    OLED_WriteCmd(0x10); /* 列高4位起始地址 = 0 */
    OLED_WriteCmd(0x40); /* 显示起始行 = 0 */
    OLED_WriteCmd(0x81); /* 对比度设置 */
    OLED_WriteCmd(0xFF); /*   最大对比度 */
    OLED_WriteCmd(0xA1); /* 段重映射（左右镜像） */
    OLED_WriteCmd(0xA6); /* 正常显示（非反色） */
    OLED_WriteCmd(0xA8); /* 多路复用率 */
    OLED_WriteCmd(0x3F); /*   64 行 */
    OLED_WriteCmd(0xA4); /* 全局显示开（跟随RAM） */
    OLED_WriteCmd(0xD3); /* 显示偏移 */
    OLED_WriteCmd(0x00); /*   0偏移 */
    OLED_WriteCmd(0xD5); /* 时钟分频/振荡器频率 */
    OLED_WriteCmd(0xF0); /*   最高频率 */
    OLED_WriteCmd(0xD9); /* 预充电周期 */
    OLED_WriteCmd(0x22);
    OLED_WriteCmd(0xDA); /* COM 引脚硬件配置 */
    OLED_WriteCmd(0x12);
    OLED_WriteCmd(0xDB); /* VCOMH 反选电平 */
    OLED_WriteCmd(0x20);
    OLED_WriteCmd(0x8D); /* 电荷泵设置 */
    OLED_WriteCmd(0x14); /*   使能电荷泵 */
    OLED_WriteCmd(0xAF); /* 开显示 */

    OLED_Clear();
    OLED_Refresh();
}

/* ==================== 刷新 GRAM 到屏幕 ==================== */

void OLED_Refresh(void)
{
    uint8_t page, col;
    for (page = 0; page < OLED_PAGES; page++)
    {
        OLED_WriteCmd(0xB0 + page); /* 设置页地址 */
        OLED_WriteCmd(0x00);         /* 列低4位 = 0 */
        OLED_WriteCmd(0x10);         /* 列高4位 = 0 */
        for (col = 0; col < OLED_WIDTH; col++)
        {
            OLED_WriteData(OLED_GRAM[page][col]);
        }
    }
}

/* ==================== 基础绘制函数 ==================== */

void OLED_Clear(void)
{
    memset(OLED_GRAM, 0, sizeof(OLED_GRAM));
}

void OLED_Fill(uint8_t data)
{
    memset(OLED_GRAM, data, sizeof(OLED_GRAM));
}

/* 画点
 *   x : 0~127  y : 0~63  t : 1=亮 0=灭
 */
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t)
{
    uint8_t page, bit;
    if (x >= OLED_WIDTH || y >= OLED_HEIGHT) return;
    page = y / 8;
    bit  = y % 8;
    if (t)
        OLED_GRAM[page][x] |=  (1 << bit);
    else
        OLED_GRAM[page][x] &= ~(1 << bit);
}

/* 画水平线 / 竖线 / 斜线（Bresenham）*/
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2)
{
    int16_t dx = (int16_t)x2 - x1;
    int16_t dy = (int16_t)y2 - y1;
    int16_t sx = (dx > 0) ? 1 : -1;
    int16_t sy = (dy > 0) ? 1 : -1;
    int16_t ax = (dx > 0) ? dx : -dx;
    int16_t ay = (dy > 0) ? dy : -dy;
    int16_t err, e2;
    int16_t cx = x1, cy = y1;

    if (ax > ay) { err = ax / 2; }
    else          { err = ay / 2; }

    while (1)
    {
        OLED_DrawPoint((uint8_t)cx, (uint8_t)cy, 1);
        if (cx == x2 && cy == y2) break;
        e2 = err;
        if (ax >= ay) {
            err -= ay;
            cx  += sx;
            if (e2 < ay) { err += ax; cy += sy; }
        } else {
            err -= ax;
            cy  += sy;
            if (e2 < ax) { err += ay; cx += sx; }
        }
    }
}

/* 画空心矩形 */
void OLED_DrawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    OLED_DrawLine(x,     y,     x+w-1, y);
    OLED_DrawLine(x,     y+h-1, x+w-1, y+h-1);
    OLED_DrawLine(x,     y,     x,     y+h-1);
    OLED_DrawLine(x+w-1, y,     x+w-1, y+h-1);
}

/* ==================== 字符显示 ==================== */

/* 显示单个字符
 *   col  : 起始列像素 0~127
 *   row  : 起始页行  0~7
 *   size : OLED_FONT_6x8 / OLED_FONT_8x16
 */
void OLED_ShowChar(uint8_t col, uint8_t row, char ch, uint8_t size)
{
    uint8_t c = (uint8_t)ch - 0x20; /* 字库从空格开始 */
    uint8_t i;

    if (size == OLED_FONT_8x16)
    {
        /* 上半页（row行） */
        if (row < OLED_PAGES)
        {
            for (i = 0; i < 8 && (col + i) < OLED_WIDTH; i++)
                OLED_GRAM[row][col + i] = Font8x16[c][i];
        }
        /* 下半页（row+1行） */
        if ((row + 1) < OLED_PAGES)
        {
            for (i = 0; i < 8 && (col + i) < OLED_WIDTH; i++)
                OLED_GRAM[row + 1][col + i] = Font8x16[c][i + 8];
        }
    }
    else /* OLED_FONT_6x8 */
    {
        if (row < OLED_PAGES)
        {
            for (i = 0; i < 6 && (col + i) < OLED_WIDTH; i++)
                OLED_GRAM[row][col + i] = Font6x8[c][i];
        }
    }
}

/* 显示字符串 */
void OLED_ShowString(uint8_t col, uint8_t row, const char *str, uint8_t size)
{
    uint8_t char_width = (size == OLED_FONT_8x16) ? 8 : 6;
    while (*str)
    {
        OLED_ShowChar(col, row, *str, size);
        col += char_width;
        if (col + char_width > OLED_WIDTH)
        {
            col  = 0;
            row += (size == OLED_FONT_8x16) ? 2 : 1;
        }
        str++;
    }
}

/* 显示无符号整数（固定宽度，前补空格）*/
void OLED_ShowNum(uint8_t col, uint8_t row, int32_t num, uint8_t len, uint8_t size)
{
    char buf[12];
    int8_t i;
    uint8_t char_width = (size == OLED_FONT_8x16) ? 8 : 6;

    /* 转字符串，右对齐 */
    uint32_t unum = (num < 0) ? (uint32_t)(-num) : (uint32_t)num;
    for (i = (int8_t)(len - 1); i >= 0; i--)
    {
        buf[i] = '0' + (unum % 10);
        unum /= 10;
    }
    buf[len] = '\0';

    for (i = 0; i < (int8_t)len; i++)
    {
        OLED_ShowChar(col + (uint8_t)i * char_width, row, buf[i], size);
    }
}

/* 显示有符号整数（带 +/- 号）*/
void OLED_ShowSignedNum(uint8_t col, uint8_t row, int32_t num, uint8_t len, uint8_t size)
{
    uint8_t char_width = (size == OLED_FONT_8x16) ? 8 : 6;
    if (num >= 0)
        OLED_ShowChar(col, row, '+', size);
    else
        OLED_ShowChar(col, row, '-', size);
    OLED_ShowNum(col + char_width, row, (num < 0) ? -num : num, len, size);
}

/* ==================== 行反色（菜单选中高亮）==================== */

void OLED_InvertRow(uint8_t row_start, uint8_t row_end)
{
    uint8_t r, c;
    if (row_end >= OLED_PAGES) row_end = OLED_PAGES - 1;
    for (r = row_start; r <= row_end; r++)
        for (c = 0; c < OLED_WIDTH; c++)
            OLED_GRAM[r][c] ^= 0xFF;
}
