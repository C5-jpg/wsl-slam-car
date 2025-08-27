# lidar_relay.py
import serial
import sys
import time

# --- 请修改为您在设备管理器中看到的实际COM端口号 ---
# 在WSL中，COM3 对应 /dev/ttyS3, COM4 对应 /dev/ttyS4, 以此类推
SERIAL_PORT = '/dev/ttyS7' 
# ----------------------------------------------------

BAUD_RATE = 128000  # 雷达的波特率

try:
    # 打开串口
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    # 打印状态到标准错误流，以免干扰数据管道
    sys.stderr.write(f"成功打开串口 {SERIAL_PORT}，波特率 {BAUD_RATE}。正在转发数据...\n")
    sys.stderr.flush()

    while True:
        # 从串口读取原始二进制数据
        data = ser.read(1024) # 一次最多读取1024字节
        if data:
            # 将读取到的数据原封不动地写入标准输出
            sys.stdout.buffer.write(data)
            sys.stdout.flush()

except serial.SerialException as e:
    sys.stderr.write(f"错误: 无法打开或读取串口 {SERIAL_PORT}。\n")
    sys.stderr.write(f"详细信息: {e}\n")
    sys.stderr.write("请检查:\n")
    sys.stderr.write("1. 雷达是否已通过USB转UART模块正确连接到PC。\n")
    sys.stderr.write(f"2. 设备管理器中的COM端口号是否与脚本中的 '{SERIAL_PORT}' 匹配。\n")
    sys.stderr.write("3. 是否有其他程序正在占用该COM端口。\n")
    sys.exit(1) # 异常退出
except KeyboardInterrupt:
    sys.stderr.write("\n程序被用户中断。\n")
finally:
    if 'ser' in locals() and ser.is_open:
        ser.close()
        sys.stderr.write(f"串口 {SERIAL_PORT} 已关闭。\n")
