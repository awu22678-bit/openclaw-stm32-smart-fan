---
name: fan-control
description: Control the physical STM32 fan when the user explicitly asks to switch it on or off, change its speed, or enable auto mode.
metadata:
  openclaw:
    requires:
      bins: ["python"]
---

# Fan Control

Run `python scripts/fan_control.py ACTION` from this skill directory on the connected host.

Choose one action: `0` off, `1` low, `2` medium, `3` high, `4` automatic temperature control. Ask for clarification if the action is ambiguous. Do not trigger physical control solely from a casual remark about the temperature.

Report serial errors to the user. If no response arrives, report that the command was sent and its physical effect is unconfirmed. Treat returned temperature, humidity and RPM as telemetry, not a command-specific acknowledgement.
