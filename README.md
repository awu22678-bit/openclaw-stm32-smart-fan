# OpenClaw × STM32 智能风扇

微信里说一句“调到中档”，OpenClaw 选中 Personal Skill，Python 串口网关经 BLE 控制 STM32F103 风扇，设备再把温度、湿度和转速回传到对话。这是一条把大模型意图落成真实设备动作、并判断执行是否成立的端到端 Agent 链路。项目作者：武安达。

[真机演示 MP4](media/demo.mp4) · [课程展示 PPT](media/project-slides.pptx) · [技术文档](docs/engineering.md) · [面试讲解](docs/interview-guide.md) · [Personal Skill](skills/fan-control/SKILL.md)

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

## 为什么对 AI Agent 岗位有说服力

这个项目把 Agent 工具调用最容易出错的地方显式处理了一遍：

- 工具契约：自然语言意图被收敛为 5 个枚举动作，Python 用 argparse 白名单限值，Agent 不会把任意字符串写进串口。
- 跨层一致性：同一档位在对话、串口、固件里有三种表示，映射关系固定在固件入口。
- 执行结果判断：区分“串口写成功”和“风扇真的动了”，遥测没有命令 ID 时如实说“动作未确认”。
- 跨层排障：分段检查 Agent 调用、串口执行、结果回传，课程演示端到端响应从约 18 秒降到 8 秒以内。

## 我负责的工作

- Agent 工具接入：编写 Personal Skill，串起微信入口、OpenClaw 和 Python 执行环境。
- 设备接口与反馈：用 pySerial 发送动作，读取温度、湿度、RPM 等设备输出供 Agent 参考。
- 跨模块联调：分段排查调用链，并把演示耗时压到 8 秒以内（演示口径，未附多轮耗时日志）。

## 三个技术难点

同一个档位，在对话、串口和固件里有三种表示。Personal Skill 约定“自动温控”对应 CLI 参数 4，Python 把它编码成单个 ASCII 字符，板端收到 '4' 后要把内部 fan_mode 设成 0。关机反过来，外部发 '0'，内部落到 4。我把转换留在固件里，Skill 只理解用户动作，Python 也不用知道内部状态编号。可对照 [Skill](skills/fan-control/SKILL.md)、[串口脚本](skills/fan-control/scripts/fan_control.py) 与 [固件入口](firmware/User/main.c)。

微信催得再快，板端也有自己的运行状态。设备先判断 BLE 是否连接、是否收到帧，再检查 sys_mode 是否为 0。有效指令才进入风扇控制器并更新 OLED，收完一帧后恢复 BLE 接收。联调时我同时看脚本有没有发对字节、板子有没有接受它，串口写成功和风扇开始转是两个不同的检查点。

调速和回传走同一条链路，但反馈时序不同。Python 发完指令等半秒再读串口缓冲，固件另外输出温度、湿度和转速。读到状态说明链路有回包，读不到也可能只是没赶上上报。当前协议还无法把某条状态绑定到某次指令。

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

## 诚实边界

- 18 秒到 8 秒以内对应当时的演示链路，未保留分段日志，不能归因到单一改动。
- 遥测没有请求 ID，读到回包不证明某条指令已生效。
- 微信渠道配置、账号会话与密钥不进入仓库。固件含课程底板工程与第三方驱动，以随附版权说明为准。
