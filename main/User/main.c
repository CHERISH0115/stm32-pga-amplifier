#include "stm32f10x.h"
#include "oled.h"
#include "key.h"
#include "gain.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
 * main.c  —  AD630 程控放大器主程序（单键版本）
 *
 * 按键定义：
 *   KEY → PA15
 *
 * 操作逻辑：
 *   短按（< 1s）: 增益 +4dB，到 Level10（40dB）后循环回 Level0
 *   长按（≥ 1s）: 重置为默认 Level5（20dB）
 *
 * OLED 128×64 布局：
 *   Row0   : "== AD630 PGA =="       (6×8)
 *   Line   : 像素行9 分割线
 *   Row2~3 : " +20 dB"              (8×16 大字，居中)
 *   Row4   : "VGA:+0dB    Lv:05"    (6×8)
 *   Row5   : "BW : 0 ~ 30 MHz"      (6×8)
 *   Row6   : "Step: 4 dB/gear"      (6×8)
 *   Row7   : "Sht:+4dB Lng:Rst"     (6×8 提示)
 * ============================================================ */

/* ==================== 延时工具 ==================== */

static void Delay_us(uint32_t us)
{
    uint32_t i = us * 18;
    while (i--);
}

static void Delay_ms(uint32_t ms)
{
    while (ms--)
        Delay_us(1000);
}

/* ==================== 主界面绘制 ==================== */

static void Draw_Main(void)
{
    uint8_t level    = Gain_GetLevel();
    int16_t total_db = Gain_LevelToTotalDB(level);
    int16_t vga_db   = Gain_LevelToVgaDB(level);
    char    buf[24];

    OLED_Clear();

    OLED_ShowString(4, 0, "== AD630 PGA ==", OLED_FONT_6x8);
    OLED_DrawLine(0, 9, 127, 9);

    snprintf(buf, sizeof(buf), "%+3d dB", (int)total_db);
    OLED_ShowString(36, 2, buf, OLED_FONT_8x16);

    snprintf(buf, sizeof(buf), "VGA:%+3ddB", (int)vga_db);
    OLED_ShowString(0, 4, buf, OLED_FONT_6x8);
    snprintf(buf, sizeof(buf), "Lv:%02d", (int)level);
    OLED_ShowString(78, 4, buf, OLED_FONT_6x8);

    OLED_ShowString(0, 5, "BW : 0 ~ 30 MHz", OLED_FONT_6x8);
    OLED_ShowString(0, 6, "Step: 4 dB/gear", OLED_FONT_6x8);
    OLED_ShowString(0, 7, "Sht:+4dB Lng:Rst", OLED_FONT_6x8);
}

/* ==================== main ==================== */

int main(void)
{
    OLED_Init();
    Key_Init();
    Gain_Init();

    /* 开机 Logo */
    OLED_Clear();
    OLED_ShowString(16, 0, "AD630 PGA",      OLED_FONT_8x16);
    OLED_ShowString(8,  2, "Programmable",   OLED_FONT_8x16);
    OLED_ShowString(4,  4, "Gain Amplifier", OLED_FONT_6x8);
    OLED_ShowString(10, 6, "BW: 0~30 MHz",   OLED_FONT_6x8);
    OLED_Refresh();
    Delay_ms(1500);

    uint8_t need_draw = 1;

    while (1)
    {
        KeyCode_t key = Key_Scan();

        if (key == KEY_SHORT)
        {
            /* 到顶后循环归零 */
            if (Gain_GetLevel() >= GAIN_LEVEL_MAX)
                Gain_Set(GAIN_LEVEL_MIN);
            else
                Gain_Increase();
            need_draw = 1;
        }
        else if (key == KEY_LONG)
        {
            Gain_Set(5);   /* 重置为 20dB */
            need_draw = 1;
        }

        if (need_draw)
        {
            Draw_Main();
            OLED_Refresh();
            need_draw = 0;
        }

        Delay_ms(20);
    }
}
