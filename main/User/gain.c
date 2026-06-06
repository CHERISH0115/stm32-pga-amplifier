#include "gain.h"

/* ============================================================
 * gain.c  —  程控增益控制实现
 * ============================================================ */

/* -------------------- 引脚定义 -------------------- */
#define GAIN_PORT       GPIOA
#define GAIN_PIN_A      GPIO_Pin_4   /* CD4051 A 位（bit0） */
#define GAIN_PIN_B      GPIO_Pin_5   /* CD4051 B 位（bit1） */
#define GAIN_PIN_C      GPIO_Pin_6   /* CD4051 C 位（bit2） */
#define GAIN_PIN_EXT    GPIO_Pin_7   /* 扩展位（bit3），用于第9~10档 */

#define GAIN_ALL_PINS   (GAIN_PIN_A | GAIN_PIN_B | GAIN_PIN_C | GAIN_PIN_EXT)

/* -------------------- 档位编码表 --------------------
 * 11档（0~10），每档对应4位二进制编码输出到 PA3..PA0
 * 外部电路根据编码选择对应 Rf 电阻网络。
 *
 * 编码即档位号本身（0~10），PA0~PA3 直接输出4位二进制。
 * ---------------------------------------------------- */
static const uint8_t gain_code[11] = {
    0,   /* Level 0 :  总增益  0 dB, 可控 -20 dB */
    1,   /* Level 1 :  总增益  4 dB, 可控 -16 dB */
    2,   /* Level 2 :  总增益  8 dB, 可控 -12 dB */
    3,   /* Level 3 :  总增益 12 dB, 可控  -8 dB */
    4,   /* Level 4 :  总增益 16 dB, 可控  -4 dB */
    5,   /* Level 5 :  总增益 20 dB, 可控   0 dB */
    6,   /* Level 6 :  总增益 24 dB, 可控  +4 dB */
    7,   /* Level 7 :  总增益 28 dB, 可控  +8 dB */
    8,   /* Level 8 :  总增益 32 dB, 可控 +12 dB */
    9,   /* Level 9 :  总增益 36 dB, 可控 +16 dB */
    10   /* Level10 :  总增益 40 dB, 可控 +20 dB */
};

/* -------------------- 私有变量 -------------------- */
static uint8_t s_current_level = 5; /* 上电默认 Level5 = 总增益 20dB */

/* ==================== 初始化 ==================== */

void Gain_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GAIN_ALL_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP; /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GAIN_PORT, &GPIO_InitStructure);

    /* 上电输出默认档位 */
    Gain_Set(s_current_level);
}

/* ==================== 设置增益档位 ==================== */

void Gain_Set(uint8_t level)
{
    uint8_t code;
    uint16_t odr;

    /* 限幅 */
    if (level > GAIN_LEVEL_MAX) level = GAIN_LEVEL_MAX;
    s_current_level = level;

    /* 取编码 */
    code = gain_code[level];

    /* 写 PA0~PA3，先清除再置位 */
    odr  = GAIN_PORT->ODR;
    odr &= ~(uint16_t)GAIN_ALL_PINS;         /* 清除 PA4~PA7 */
    if (code & 0x01) odr |= GAIN_PIN_A;
    if (code & 0x02) odr |= GAIN_PIN_B;
    if (code & 0x04) odr |= GAIN_PIN_C;
    if (code & 0x08) odr |= GAIN_PIN_EXT;
    GAIN_PORT->ODR = odr;
}

/* ==================== 查询接口 ==================== */

uint8_t Gain_GetLevel(void)
{
    return s_current_level;
}

int16_t Gain_LevelToTotalDB(uint8_t level)
{
    if (level > GAIN_LEVEL_MAX) level = GAIN_LEVEL_MAX;
    return (int16_t)level * GAIN_STEP_DB; /* 0, 4, 8, ..., 40 */
}

int16_t Gain_LevelToVgaDB(uint8_t level)
{
    return Gain_LevelToTotalDB(level) - GAIN_FIXED_DB; /* -20 ~ +20 */
}

/* ==================== 增减档位 ==================== */

void Gain_Increase(void)
{
    if (s_current_level < GAIN_LEVEL_MAX)
        Gain_Set(s_current_level + 1);
}

void Gain_Decrease(void)
{
    if (s_current_level > GAIN_LEVEL_MIN)
        Gain_Set(s_current_level - 1);
}
