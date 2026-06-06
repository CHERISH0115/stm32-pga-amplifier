#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* ============================================================
 * key.h  —  单按键驱动
 *
 * 引脚定义（上拉输入，低电平有效）：
 *   KEY → PA15
 *
 * 注意：PA15 默认为 JTDI，Key_Init 内部会禁用 JTAG（保留 SWD）
 *
 * 按键功能说明：
 *   短按（< 1s）→ 增益 +4dB，到顶后循环归零
 *   长按（≥ 1s）→ 重置为默认增益（Level5 = 20dB）
 * ============================================================ */

typedef enum {
    KEY_NONE  = 0,
    KEY_SHORT = 1,   /* 短按，松开时触发 */
    KEY_LONG  = 2    /* 长按（≥1s），松开时触发 */
} KeyCode_t;

void      Key_Init(void);
KeyCode_t Key_Scan(void);  /* 需在主循环以 20ms 周期调用 */

#endif /* __KEY_H */
