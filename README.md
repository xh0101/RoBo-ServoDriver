# RoBo 中期考核 · 舵机驱动

基于 STM32F103C8 的舵机驱动工程，使用 Keil MDK 开发。

## 目录说明

- `User/` — 主程序与中断文件
- `Hardware/` — 外设驱动：PWM、Servo、Serial、Protocol、OLED、Key、LED
- `Library/` — STM32F10x 标准外设库
- `Start/` — 启动文件
- `System/` — 系统文件

## 编译

使用 Keil MDK 打开 `Project.uvprojx` 即可编译。

编译产物（`Objects/`、`Listings/`、`DebugConfig/`）与个人界面配置（`.uvguix.*`）已通过 `.gitignore` 排除。
