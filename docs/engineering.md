# 工程实现与联调

武安达独立完成的嵌入式课程项目。微信里说“调到中档”，OpenClaw 要选对 Personal Skill，脚本要发对字节，STM32 还得处于能接收远程指令的模式。我把这几段接通以后，用真机检查风扇动作和状态回传。[真机演示](../media/demo.mp4) · [课程 PPT](../media/project-slides.pptx)

## 最容易接错的是自动挡和关机

我把“自动温控”在 [Personal Skill](../skills/fan-control/SKILL.md) 里定义为动作 `4`。[Python 脚本](../skills/fan-control/scripts/fan_control.py) 通过 argparse 把参数限制在五种动作内，再经 COM 串口发送 ASCII 字符。板端已有自己的状态编号，外部的 `'4'` 要转换成内部的 `fan_mode = 0`，外部的 `'0'` 则要转换成 `fan_mode = 4`。这两处如果直接把字符转为数字，自动与关机会互换。[板端命令处理](../firmware/User/main.c#L245-L266)

## 风扇没动，先确定停在哪一段

我联调时分开看 OpenClaw 调用、BLE／串口执行和结果回传。直接运行 Python 脚本可以绕过微信和模型，单独检查设备接口。到达板端后，还要看 BLE 连接、接收帧和 `sys_mode` 门控。有效动作会更新风扇控制和 OLED，再重新开启 BLE 接收。这也是为什么排查时要同时看物理动作和对话结果。真机视频用于展示最终连通效果，课程 PPT 用于汇报系统实现。

## 从微信到真机

```mermaid
sequenceDiagram
    participant U as 微信
    participant A as OpenClaw
    participant S as Personal Skill
    participant P as Python / pySerial
    participant M as BLE → STM32
    U->>A: 风扇调到中档
    A->>S: 识别意图并选择动作 2
    S->>P: fan_control.py 2
    P->>M: COM 串口发送 ASCII 2
    M-->>P: 可读到设备遥测
    P-->>A: 脚本输出执行结果
    A-->>U: 回复操作结果
```

OpenClaw 负责选择 Skill 和调用脚本。Skill 的说明定义工具适用条件和动作映射，Python CLI 使用 argparse 限制入参；固件负责检查设备模式并切换风扇。微信接入使用演示环境已有渠道配置，仓库不包含账号会话、密钥或个人运行配置。

## 工具与设备契约

| ASCII | 业务动作 |
| --- | --- |
| 0 | 关闭 |
| 1 | 低速 |
| 2 | 中速 |
| 3 | 高速 |
| 4 | 自动温控 |

脚本使用 115200 波特率，原演示串口为 COM9，发送后等待 0.5 秒读取当前缓冲。固件在对应运行模式下消费 BLE 帧首字节。状态输出形如 `=> Status: T:26C, H:55%, RPM:1200`，数值仅作格式示例。

当前遥测没有命令 ID，可能来自周期上报。收到一行状态可说明通信链路有数据，不能单独证明这条指令已生效。脚本提示“已发送，无数据返回”时，应向用户描述为设备动作未确认。真机验收需要同时观察风扇、OLED 或转速变化。请求级 ACK、关联 ID 和超时状态是后续可补充的能力。

## 搭建与验收

1. 用 Keil MDK 打开 [atk_f103.uvprojx](../firmware/Projects/MDK-ARM/atk_f103.uvprojx)，目标芯片为 STM32F103ZE。按实际硬件连接风扇与 BLE 模块，编译并烧录。此发布包尚未重新在 Keil 和实物板上验证。
2. 在 OpenClaw 主机安装 `python -m pip install pyserial`。建立 BLE 串口连接，确认 COM 号，将脚本中的 COM9 改为实际值。
3. 将 `skills/fan-control` 放入目标 OpenClaw 工作区的 `skills/` 目录，确认 Agent 可发现该 Skill 且有权运行本地 Python。先从 Skill 目录运行 `python scripts/fan_control.py 2`，确认真机动作及可能的状态输出。
4. 在已配置的微信渠道发送“风扇调到中档”。依次观察 Skill 选择、脚本输出、板端动作及微信回复。再验证关机、自动挡、串口断开和无回传的表现。

## 联调如何体现 Agent 工程能力

| 观察到的现象 | 优先检查 |
| --- | --- |
| 微信能收到回复但风扇没动 | Skill 是否命中、脚本是否真的执行、动作参数是否正确 |
| 直接执行脚本也失败 | COM 号、端口占用、配对状态、115200 波特率 |
| 有串口输出但档位不变 | BLE 帧首字节、固件 sys_mode 门控、风扇实际状态 |
| 板端已动作但微信迟迟不回复 | 脚本等待窗口、Agent 读取工具结果和渠道回包耗时 |

课程演示记录为约 18 秒降至 8 秒以内。复测时建议分别打点微信消息进入、Skill 调用、串口写入、板端动作、状态读取和微信回复，记录多个回合。现有材料未保留分段日志，无法将改善量归因到某一项具体改动。

固件包含课程底板工程及第三方驱动，以随附版权说明为准。项目展示文件保留原始素材。

## 动作收敛是 Agent 工具的安全边界

模型输出在这个项目里被当作不可信输入处理。Personal Skill 的 description 只描述触发条件和五个动作，Python 用 argparse 的 choices 拒绝越界参数，固件只消费 BLE 帧首字节，三层都把动作限定在白名单内。这样即使出现提示注入或意图误判，影响面也不会超出“关、低、中、高、自动”五种动作。这个设计说明 Agent 工具不能把模型输出直接拼进 shell 或串口，而要在每一层重新校验。

## 后续演进

当前版本是打通链路和遥测回传的原型。要把它变成可观测、可验证的 Agent 工具，下一步依次是：给指令加请求 ID 并在回包里带回同一 ID；把工具改成带 JSON schema 的接口，统一校验和错误码；补上超时、重试和分段打点日志；设备侧增加鉴权。完成这些后，“这条指令是否生效”就可以由系统判断，而不是靠人观察风扇。
