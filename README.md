# OpenClaw × STM32 智能风扇

通过微信向 OpenClaw 发送自然语言指令，由 Personal Skill 调用 Python 串口网关，经 BLE 透传控制 STM32F103 风扇，并将设备返回的状态带回对话。项目作者：武安达。

[真机演示 MP4](media/demo.mp4) · [课程展示 PPT](media/project-slides.pptx) · [技术文档](docs/engineering.md) · [Personal Skill](skills/fan-control/SKILL.md)

## 我负责的工作

- **Agent 工具接入**：编写 Personal Skill，把自然语言控制收敛为五个枚举动作，串起微信入口、OpenClaw 和 Python 执行环境。
- **设备接口与反馈**：用 pySerial 将动作发送到本机串口，联调 BLE 和 STM32 的风扇模式切换。读取温湿度、RPM 等设备输出，供 Agent 回复时参考。
- **跨模块联调**：分段排查 Agent 调用、串口执行和结果回传。课程演示中，端到端控制响应由约 **18 秒降至 8 秒以内**。这是演示口径，未附多轮耗时日志。

## 实现中的三个难点

**同一个档位，在对话、串口和固件里有三种表示。** 我在 Personal Skill 里约定“自动温控”对应 CLI 参数 `4`，Python 把它编码成单个 ASCII 字符，板端收到 `'4'` 后却要把内部 `fan_mode` 设成 `0`。关机刚好反过来，外部发 `'0'`，内部落到 `4`。我把这层转换留在固件里，Skill 只需要理解用户动作，Python 也不用知道 STM32 的内部状态编号。可对照 [Skill](skills/fan-control/SKILL.md)、[串口脚本](skills/fan-control/scripts/fan_control.py) 与 [固件入口](firmware/User/main.c)。

**微信催得再快，板端也有自己的运行状态。** 设备先判断 BLE 是否连接、是否收到帧，再检查 `sys_mode == 0`。有效指令才进入风扇控制器并更新 OLED，收完一帧后恢复 BLE 接收。联调时我同时看脚本有没有发对字节、板子有没有接受它。串口写成功和风扇开始转是两个不同的检查点。

**调速和回传走的是同一条链路，但反馈时序不同。** Python 发完指令等半秒再读串口缓冲，固件另外输出温度、湿度和 RPM。读到状态说明链路有回包，读不到也可能只是没有赶上上报。原型的实际成果是跑通调速与遥测回传；当前协议还无法把某条状态绑定到某次指令。

### 展示材料里的个人贡献

我编写并配置 Personal Skill，写 Python 串口适配，把两端的动作编码和板端状态机接起来。[真机视频](media/demo.mp4) 是我用来演示微信指令落到物理风扇的验收材料。[原始 PPT](media/project-slides.pptx) 是课程汇报材料，配合源码说明系统组成与联调结果。18 秒到 8 秒以内对应当时的演示链路，现存脚本的 0.5 秒是读缓冲前的等待，不是整条链路的计时结果。公开用的 Skill 说明补充了触发与反馈边界。

## 仓库结构

| 路径 | 内容 |
| --- | --- |
| [skills/fan-control](skills/fan-control/) | Personal Skill 和 Python 串口适配脚本 |
| [firmware](firmware/) | STM32F103ZE 固件、Keil 工程与随附驱动 |
| [docs](docs/) | 调用链、协议、复现和故障定位 |
| [media](media/) | 原始真机视频及课程展示 PPT |

适合展示的岗位能力：Agent 工具契约设计、外部系统接入、执行结果判断、跨层故障定位与真机验收。
