# OpenClaw × STM32 智能风扇

## 项目描述

我独立完成了这套基于 OpenClaw 与 STM32 的微信远程智能风扇课程项目。用户在微信发出自然语言指令后，OpenClaw 通过自定义 Skill 将意图映射为关机、低速、中速、高速或自动温控。Python 网关校验动作参数，经 BLE 串口发送给 STM32F103ZE。板端通过 PWM 调速，并将实测转速和温湿度回传至微信。课程演示中，端到端响应时间从约 **18 秒降至 8 秒以内**。

[真机演示](media/demo.mp4) · [课程展示](media/project-slides.pptx) · [工程文档](docs/engineering.md)

## 项目中职责

1. 编写 OpenClaw Personal Skill，定义触发条件和五种动作的参数映射，联调微信入口与工具调用。
2. 实现 Python 串口网关，用白名单校验动作参数，完成 BLE 指令下发和遥测读取。联调 STM32 端的档位切换、PWM 调速、OLED 显示和状态回传。
3. 分段排查 Agent 调用、串口执行和结果回传的耗时，结合真机动作、OLED 显示和转速变化验证控制效果。

## 实现

| 环节 | 代码入口 |
| --- | --- |
| OpenClaw 将微信指令映射为关机、低速、中速、高速或自动温控 | [风扇 Skill](skills/fan-control/SKILL.md) |
| Python 校验动作参数，发送串口指令并读取遥测 | [串口脚本](skills/fan-control/scripts/fan_control.py) |
| STM32 切换档位、更新 OLED、回传设备状态 | [板端入口](firmware/User/main.c) |

目前的遥测回包没有命令 ID，真机验收要同时看档位、OLED 或转速变化。

## 快速验证

需要 Keil MDK、STM32F103ZE、风扇、BLE 串口连接，以及可运行该 Skill 的 OpenClaw 环境。

1. 用 Keil 打开 [固件工程](firmware/Projects/MDK-ARM/atk_f103.uvprojx)，核对硬件接线后编译、烧录。
2. 在 OpenClaw 主机安装 `pyserial`，把串口脚本中的 `COM9` 改为实际端口。进入 Skill 目录，执行 `python scripts/fan_control.py 2`，先确认风扇切到中档。
3. 将 Skill 放到 OpenClaw 的工作区，在已配置的微信渠道发送同一条指令，核对调用参数、物理动作和微信回复。

[动作编号、时序和排查方法](docs/engineering.md) · [固件随附版权说明](firmware/readme.txt)

## 当前限制

仓库不附微信渠道配置。演示未保留分段耗时日志。仓库整理版的固件尚未重新在 Keil 和实物板上复测。
