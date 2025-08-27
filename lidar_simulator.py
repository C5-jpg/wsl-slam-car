import sys
import time
import struct
import math

def create_lidar_packet(start_angle_deg, end_angle_deg, num_points, distance_mm):
    """
    生成一帧模拟的雷达数据包，符合 0x55AA 协议
    """
    # 1. 包头
    header = b'\x55\xAA'
    packet_type = b'\x00' # 假设包类型为0
    sample_count = num_points.to_bytes(1, 'little')

    # 2. 角度信息 (原始值 = 角度 * 64 * 2)
    start_angle_raw = int(start_angle_deg * 64 * 2)
    end_angle_raw = int(end_angle_deg * 64 * 2)
    
    # 3. 校验和 (这里简单设置为0)
    checksum = b'\x00\x00'

    # 组装包头部分
    packet = header + packet_type + sample_count + \
             struct.pack('<H', start_angle_raw) + \
             struct.pack('<H', end_angle_raw) + \
             checksum

    # 4. 生成测量点数据 (距离 = 原始值 * 4)
    for i in range(num_points):
        # 使用传入的动态距离
        distance_raw = int(distance_mm * 4)
        packet += struct.pack('<H', distance_raw)
        
    return packet

if __name__ == "__main__":
    # --- 修复：让模拟数据动态变化 ---
    # 初始距离为 2000mm (2米)
    current_distance = 2000.0

    while True:
        try:
            # 每次循环都使用新的 current_distance
            packet = create_lidar_packet(0.0, 180.0, 100, current_distance)
            
            # 将数据包写入标准输出
            sys.stdout.buffer.write(packet)
            sys.stdout.flush()
            
            # 更新距离，模拟机器人向前移动 (每次移动 10mm)
            current_distance -= 10.0
            
            # 如果离墙太近，就重置距离
            if current_distance < 500:
                current_distance = 2000.0
            
            # 模拟雷达的扫描频率 (例如10Hz，即每0.1秒一帧)
            time.sleep(0.1)
        except KeyboardInterrupt:
            # 允许用户通过 Ctrl+C 停止脚本
            break
        except BrokenPipeError:
            # 如果管道的另一端（C程序）关闭了，脚本也会正常退出
            break
