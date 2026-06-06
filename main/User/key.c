#include "key.h"

/* ============================================================
 * key.c  —  单按键驱动实现（PA15）
 *
 *   消抖时间  : 约 20ms（依赖主循环 20ms 调用一次 Key_Scan）
 *   长按阈值  : 约 1000ms（50次循环）
 *   短/长按   : 松开时才触发，避免短按也触发长按
 * ============================================================ */

/* -------------------- 引脚定义 -------------------- */
#define KEY_PORT    GPIOA
#define KEY_PIN     GPIO_Pin_15

#define KEY_PRESSED() (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET)

/* 长按计数阈值（20ms × 50 = 1000ms） */
#define LONG_PRESS_CNT  50

/* -------------------- 私有变量 -------------------- */
static uint8_t s_pressing   = 0;
static uint8_t s_debounce   = 0;
static uint8_t s_long_fired = 0;

/* ==================== 初始化 ==================== */

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* PA15 默认为 JTDI，禁用 JTAG 保留 SWD 后才能作普通 GPIO 使用 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = KEY_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY_PORT, &GPIO_InitStructure);
}

/* ==================== 按键扫描 ==================== */

/*
 * 调用频率：约 20ms/次（主循环固定节拍）
 *
 * 返回值语义：
 *   KEY_NONE  — 无事件
 *   KEY_SHORT — 短按（< 1s，松开后触发）
 *   KEY_LONG  — 长按（≥ 1s，松开后触发）
 */
KeyCode_t Key_Scan(void)
{
    if (KEY_PRESSED())
    {
        s_pressing = 1;
        s_debounce++;
        if (s_debounce >= LONG_PRESS_CNT)
            s_long_fired = 1;
        return KEY_NONE;
    }

    /* 松开 */
    if (s_pressing)
    {
        KeyCode_t result = KEY_NONE;

        if (s_debounce >= 1)   /* 消抖：至少保持1个周期 */
            result = s_long_fired ? KEY_LONG : KEY_SHORT;

        s_pressing   = 0;
        s_debounce   = 0;
        s_long_fired = 0;
        return result;
    }

    return KEY_NONE;
}
