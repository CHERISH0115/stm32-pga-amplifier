#ifndef __GAIN_H
#define __GAIN_H

#include "stm32f10x.h"

/* ============================================================
 * gain.h  —  程控增益控制（CD4051 多路选择器）
 *
 * 引脚定义：
 *   PA4 → CD4051 引脚 A（增益编码位0，LSB）
 *   PA5 → CD4051 引脚 B（增益编码位1）
 *   PA6 → CD4051 引脚 C（增益编码位2）
 *   PA7 → 扩展位（第二片CD4051选通 或 额外Rf网络）
 *
 *   注：PA0 已被 KEY_ENTER 占用，故从 PA4 起始
 *
 * 增益档位（共11档，步进4dB）：
 *   Level  0 → 总增益  0 dB  (可控级 -20 dB)
 *   Level  1 → 总增益  4 dB  (可控级 -16 dB)
 *   ...
 *   Level  5 → 总增益 20 dB  (可控级   0 dB)
 *   ...
 *   Level 10 → 总增益 40 dB  (可控级 +20 dB)
 *
 * 前置固定 +10 dB，输出固定 +10 dB，可控级范围 -20~+20 dB。
 * ============================================================ */

#define GAIN_LEVEL_MIN   0
#define GAIN_LEVEL_MAX   10
#define GAIN_STEP_DB     4       /* 每档步进 dB */
#define GAIN_FIXED_DB    20      /* 前置10+输出10 固定增益 */

/* ---------- 对外接口 ---------- */
void    Gain_Init(void);

/* 设置增益档位（0~10），自动限幅 */
void    Gain_Set(uint8_t level);

/* 获取当前档位 */
uint8_t Gain_GetLevel(void);

/* 将档位转换为总增益 dB 值（0~40） */
int16_t Gain_LevelToTotalDB(uint8_t level);

/* 将档位转换为可控级增益 dB 值（-20~+20） */
int16_t Gain_LevelToVgaDB(uint8_t level);

/* 增益+1档（含限幅） */
void    Gain_Increase(void);

/* 增益-1档（含限幅） */
void    Gain_Decrease(void);

#endif /* __GAIN_H */
