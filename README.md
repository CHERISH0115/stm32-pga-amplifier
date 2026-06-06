# STM32 程控放大器

基于 STM32F103 与 AD630 的程控放大器（PGA）。通过单按键控制增益分级，OLED 实时显示当前增益、档位和带宽信息。

## 功能

- 增益分级控制：短按 +4dB（Level0~Level10，0~40dB），长按重置为默认 Level5（20dB）
- OLED 128×64 显示增益、档位、带宽
- 带宽 0 ~ 30 MHz

## 项目结构

```
main/
  User/        应用源码（main、gain 增益控制、key 按键、oled 显示）
  Start/       STM32F10x 启动文件与 CMSIS
  Project.uvprojx / .uvoptx   Keil MDK 工程
硬件/
  压控放大器最终版.epro        嘉立创 EDA 工程
  ProDoc_Board1_1_*.eprj2      EDA 工程文档
  板1.xlsx / 板2.xlsx          BOM 物料清单
```

## 构建

用 Keil MDK 打开 `main/Project.uvprojx` 编译。需自行引入 STM32F10x 标准外设库（StdPeriph_Lib）到 `Library/`。
