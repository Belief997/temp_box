# temp_box_v2

便携恒温盒固件：CH32V003F4U6（QFN20，3V3），NTC 测温 + 加热片闭环、保温定时、高温档、按键交互、RGB 指示、电量检测、待机唤醒。

需求见 `doc/spec.md`，设计与任务分解见 `doc/plan.md`。

## 目录

```
prj/CH32V003F4U/          MRS 工程（Core/ Peripheral/ Startup/ Ld/ Debug/ 工程文件）
  User/
    main.c        初始化与调度循环
    app_config.h  全部可调宏
    board.*       引脚与 GPIO/EXTI
    tick.*        毫秒时基
    adc.*         ADC 单次采样
    ntc_table.h   NTC 查表（-40~60 ℃，脚本生成）
    thermal.*     温度换算、加热滞环
    battery.*     电量采样与分级
    knob.*        旋钮档位
    led.*         RGB 效果
    key.*         按键事件
    power.*       关机/待机/唤醒
    app.*         系统状态机与会话定时
    factory_test.* 厂测模式
    debug_mode.*  调试模式
tools/gen_ntc_table.py   重新生成 ntc_table.h
build.ps1                命令行构建
```

## 构建

MRS 直接打开 `prj/CH32V003F4U` 工程（.project / .cproject / .template）。

命令行（MRS3 自带工具链）：

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1                                   # 默认：正式版
powershell -ExecutionPolicy Bypass -File build.ps1 -LogEnabled 0                     # 发布版
powershell -ExecutionPolicy Bypass -File build.ps1 -TimeScale 60                     # 定时加速
powershell -ExecutionPolicy Bypass -File build.ps1 -DebugMode 1                      # 调试模式
powershell -ExecutionPolicy Bypass -File build.ps1 -FactoryTest 1                    # 厂测版
```

输出 `prj/CH32V003F4U/obj/CH32V003F4U.elf/.hex`。串口 log：PD5，115200。

重新生成 NTC 查表：

```powershell
python tools/gen_ntc_table.py > prj/CH32V003F4U/User/ntc_table.h
```

## 交互摘要

| 操作 | 行为 |
|---|---|
| 短按 + 2.5 s 内长按 | 开机 / 关机（单独长按不开机；长按达 1.5 s 立即动作，不等释放；关机配对的短按不会触发单击加热/重置） |
| 独立长按 | 进入高温档（闪一下红灯；达上限快闪 3 min 后回落） |
| 短按 | 常温档：重读旋钮、重置保温定时，闪一次橘黄；高温档：与长按等效重新触发高温（闪一下红灯） |
| 双击 | LED 快闪 3 次显示电量（无历史值才测量） |

旋钮：P1 不定时，P2 8 min，P3 15 min。LED：加热常亮，高温保温快闪，其余未加热慢闪；颜色均按常温档 22~28 ℃ 判色（低蓝 / 区间绿 / 高红）；电量低红 / 中黄 / 高绿；开机白色常亮至首次测温；高温触发闪一下红，常温短按闪一次橘黄。

## 调试模式

`-DebugMode 1`（或 `app_config.h` 中 `DEBUG_MODE=1`）：上电直接进入调试循环，强制关闭制热使能（CTRL_VH=0），LED 蓝色常亮指示系统处于开机状态，日志输出 `DBG START` / `DBG ON LED=BLUE HEATER=OFF`。模块调试代码统一放在 `debug_mode.c`。

## 厂测模式

`-FactoryTest 1`（或 `app_config.h` 中 `FACTORY_TEST=1`）：上电即测试，不进入待机。

- 0~8 s：LED 红/绿/蓝/黄每 500 ms 轮转
- 8 s 后：LED×3、CTRL_VH、BAT_ADC_CTRL 每 2 s 整体翻转
- 每 1 s 打印 `FT ADC ... KNOB=.. KEY=..`（NTC/旋钮/电池 ADC 原始值、档位、按键状态）
- 所有动作均有 `FT ...` 英文日志

## 状态

M0~M4 代码已完成并通过命令行编译（调试版 Flash 约 11.8 KB，RAM 约 0.58 KB；发布版约 6.2 KB / 0.45 KB），阈值与极性仍需上板标定。当前 `app_config.h` 默认启用正式模式；调试/厂测需显式开启对应宏。
