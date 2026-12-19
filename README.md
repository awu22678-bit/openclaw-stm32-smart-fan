# OpenClaw × STM32 智能风扇

微信里说一句“调到中档”，OpenClaw 选中 Personal Skill，Python 串口网关经 BLE 控制 STM32F103 风扇，设备再把温度、湿度和转速回传到对话。这是一条把大模型意图落成真实设备动作、并判断执行是否成立的端到端 Agent 链路。项目作者：武安达。

[真机演示 MP4](media/demo.mp4) · [课程展示 PPT](media/project-slides.pptx) · [技术文档](docs/engineering.md) · [面试讲解](docs/interview-guide.md) · [Personal Skill](skills/fan-control/SKILL.md)

## 项目描述

独立完成的嵌入式课程项目。用户通过微信发送自然语言指令，OpenClaw 调用自定义 Skill，经 Python 网关和 BLE 串口控制 STM32F103。板端执行调速，再上报温度、湿度和转速。

| 功能 | 验收时看什么 |
| --- | --- |
| 自然语言控制 | 关机、低速、中速、高速和自动温控五种动作 |
| 设备反馈 | 看风扇或 OLED 状态是否变化，再查微信回复中的设备遥测 |
| 响应优化 | 课程演示记录的端到端响应从约 18 秒缩短至 8 秒以内 |

[先看真机演示](media/demo.mp4) · [快速验证](#快速验证) · [工程文档](docs/engineering.md)

## 一条指令如何走到风扇

```mermaid
flowchart LR
    A[微信自然语言] --> B[OpenClaw Agent]
    B --> C[Personal Skill fan-control]
    C --> D[Python pySerial COM 串口]
    D --> E[BLE 透传]
    E --> F[STM32F103 风扇与 OLED]
    F -->|温度 / 湿度 / RPM| D
    D --> C --> B --> A
```

## 个人贡献与关键实现

- 定义并编写 OpenClaw Personal Skill，将自然语言意图映射到五种支持的动作。Python 使用白名单校验参数，通过 pySerial 发送串口指令。
- 完成 STM32 固件与 BLE 联调。在板端转换外部档位和内部模式编号，通过 PWM 调速，并回传温湿度和转速。
- 分段定位 Agent 调用、串口执行和结果回传的耗时。判断一次指令是否执行时，分别查看串口写入、板端动作和回复。

动作映射、时序和故障定位示例见[工程实现与联调](docs/engineering.md)。

## 仓库结构

| 路径 | 内容 |
| --- | --- |
| [skills/fan-control](skills/fan-control/) | Personal Skill 和 Python 串口适配脚本 |
| [firmware](firmware/) | STM32F103ZE 固件、Keil 工程与随附驱动 |
| [docs](docs/) | 调用链、协议、复现、故障定位与面试讲解 |
| [media](media/) | 真机演示视频与课程展示 PPT |

## 快速验证

1. 用 Keil MDK 打开 [atk_f103.uvprojx](firmware/Projects/MDK-ARM/atk_f103.uvprojx)，按实际硬件连接风扇与 BLE 模块，编译并烧录。
2. 在 OpenClaw 主机执行 `python -m pip install pyserial`，确认 BLE 串口 COM 号并把脚本里的 COM9 改成实际值。
3. 把 `skills/fan-control` 放进目标 OpenClaw 工作区的 `skills/` 目录，先直接跑 `python scripts/fan_control.py 2` 确认真机动作。
4. 在已配置的微信渠道发送“风扇调到中档”，依次观察 Skill 选择、脚本输出、板端动作和微信回复。

## 复现条件与已知限制

- 18 秒到 8 秒以内对应当时的演示链路，未保留分段日志，不能归因到单一改动。
- 遥测没有请求 ID，读到回包不证明某条指令已生效。
- 微信渠道配置、账号会话与密钥不进入仓库。固件含课程底板工程与第三方驱动，以随附版权说明为准。
