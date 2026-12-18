import argparse
import time

import serial


def execute(action_cmd: str) -> str:
    try:
        ser = serial.Serial("COM9", 115200, timeout=1)
        ser.write(action_cmd.encode("utf-8"))
        time.sleep(0.5)
        response = ser.read_all().decode("utf-8", errors="ignore").strip()
        ser.close()

        if response:
            return f"[风扇技能执行完毕] 物理硬件返回数据: {response}"
        return f"[风扇技能执行完毕] 指令 {action_cmd} 已发送，无数据返回。"
    except Exception as e:
        return f"[风扇技能执行失败] 串口报错: {e}"


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("action_cmd", choices=["0", "1", "2", "3", "4"])
    args = parser.parse_args()
    print(execute(args.action_cmd))
