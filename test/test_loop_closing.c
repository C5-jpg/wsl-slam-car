#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include "CoreSLAM.h"

#define TEST_SCAN_SIZE 682

// 串口属性设置函数 (保持不变)
int set_serial_attributes(int fd, int speed) {
    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) { fprintf(stderr, "FATAL ERROR: from tcgetattr: %s\n", strerror(errno)); return -1; }
    cfsetospeed(&tty, (speed_t)speed); cfsetispeed(&tty, (speed_t)speed);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~CSIZE; tty.c_cflag |= CS8;
    tty.c_cflag &= ~PARENB; tty.c_cflag &= ~CSTOPB; tty.c_cflag &= ~CRTSCTS;
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_oflag &= ~OPOST;
    tty.c_cc[VMIN] = 0; tty.c_cc[VTIME] = 1;
    if (tcsetattr(fd, TCSANOW, &tty) != 0) { fprintf(stderr, "FATAL ERROR: from tcsetattr: %s\n", strerror(errno)); return -1; }
    return 0;
}

// ===================================================================
// ================ 最终版数据包解析函数 (带数据累积) =================
// ===================================================================
int accumulate_and_parse_scan(int fd, ts_scan_t *final_scan)
{
    static unsigned char buffer[4096];
    static int buffer_len = 0;
    static ts_scan_t accumulating_scan;
    static int scan_started = 0;
    int start_idx = -1;

    int bytes_read = read(fd, buffer + buffer_len, sizeof(buffer) - buffer_len);
    if (bytes_read <= 0) return -1;
    buffer_len += bytes_read;

    // 循环处理缓冲区中所有可能的数据包
    while (1) {
        start_idx = -1;
        for (int i = 0; i < buffer_len - 1; ++i) {
            if (buffer[i] == 0xAA && buffer[i+1] == 0x55) {
                start_idx = i;
                break;
            }
        }

        if (start_idx == -1) return -1; // 缓冲区中没有完整的包头

        if (buffer_len < start_idx + 10) return -1;

        unsigned char packet_type = buffer[start_idx + 2];
        int sample_count = buffer[start_idx + 3];
        int packet_len = 10 + sample_count * 2;

        if (buffer_len < start_idx + packet_len) return -1;

        unsigned short start_angle_raw = *(unsigned short*)&buffer[start_idx + 4];
        float start_angle = (start_angle_raw >> 1) / 64.0;

        // 判断是否是新的一圈扫描的开始
        if (packet_type == 0x01 || (scan_started && start_angle < 1.0)) { // 0x01是启动包, 或者角度回滚到0附近
            if (scan_started && accumulating_scan.nb_points > 10) { // 如果上一圈有足够的数据点
                memcpy(final_scan, &accumulating_scan, sizeof(ts_scan_t)); // 复制完整的一圈数据
                accumulating_scan.nb_points = 0; // 重置累积器
                scan_started = 0;
                 // 从缓冲区移除已处理的数据包并返回成功
                memmove(buffer, buffer + start_idx + packet_len, buffer_len - (start_idx + packet_len));
                buffer_len -= (start_idx + packet_len);
                return 0; 
            }
            accumulating_scan.nb_points = 0; // 开始新的一圈
            scan_started = 1;
        }

        if (scan_started) {
            unsigned short end_angle_raw = *(unsigned short*)&buffer[start_idx + 6];
            float end_angle = (end_angle_raw >> 1) / 64.0;
            float angle_diff = end_angle - start_angle;
            if (angle_diff < 0) angle_diff += 360.0;

            for (int i = 0; i < sample_count; ++i) {
                if (accumulating_scan.nb_points >= TEST_SCAN_SIZE) break;
                unsigned short distance_raw = *(unsigned short*)&buffer[start_idx + 10 + i * 2];
                int distance = distance_raw / 4;

                if (distance > 10) {
                    float angle = start_angle;
                    if (sample_count > 1) angle = start_angle + (angle_diff / (float)(sample_count - 1)) * i;
                    if (angle >= 360.0) angle -= 360.0;

                    accumulating_scan.value[accumulating_scan.nb_points] = distance;
                    // 直接使用角度值，CoreSLAM内部会处理
                    accumulating_scan.x[accumulating_scan.nb_points] = 0; // x,y会在ts_build_scan中计算
                    accumulating_scan.y[accumulating_scan.nb_points] = 0;
                    
                    // 这是个小技巧，我们把角度暂存到 CoreSLAM 不用的 a,b,c 成员
                    // 稍后在 ts_build_scan 中我们会需要它
                    accumulating_scan.a[accumulating_scan.nb_points] = (int)(angle * 64 + 0.5);

                    accumulating_scan.nb_points++;
                }
            }
        }
        
        // 从缓冲区移除已处理的数据包，继续寻找下一个
        memmove(buffer, buffer + start_idx + packet_len, buffer_len - (start_idx + packet_len));
        buffer_len -= (start_idx + packet_len);
    }
}

// 我们需要一个自定义的 ts_build_scan 来使用我们暂存的角度
void ts_build_scan_custom(ts_scan_t *scan, ts_sensor_data_t *sd, ts_state_t *state, int quality) {
    double cos_angle, sin_angle;
    memset(sd, 0, sizeof(ts_sensor_data_t));
    for (int i = 0; i < scan->nb_points; i++) {
        // 从我们暂存的地方取出角度
        float angle = scan->a[i] / 64.0;
        int dist = scan->value[i];
        
        // CoreSLAM 内部原本是根据 laser_params 计算角度，这里我们直接使用雷达给的角度
        if (dist > state->laser_params.detection_margin && dist < state->laser_params.distance_no_detection) {
             cos_angle = cos(angle * M_PI / 180);
             sin_angle = sin(angle * M_PI / 180);
             sd->d[i] = dist; // 填充距离
             scan->x[i] = dist * cos_angle;
             scan->y[i] = dist * sin_angle;
        }
    }
}


int main(int argc, char *argv[])
{
    ts_state_t state;
    ts_scan_t scan;
    ts_robot_parameters_t params;
    ts_laser_parameters_t laser_params;

    fprintf(stderr, "Debug: Program started. Initializing...\n");
    
    ts_map_t *map = (ts_map_t *)malloc(sizeof(ts_map_t));
    if (map == NULL) { fprintf(stderr, "FATAL ERROR: Failed to allocate memory for the map!\n"); return 1; }
    ts_map_init(map);

    fprintf(stderr, "Debug: Map initialized. Setting parameters...\n");

    params.r = 20.0; params.R = 50.0; params.inc = 1000; params.ratio = 1.0;
    laser_params.offset = 0; laser_params.scan_size = TEST_SCAN_SIZE;
    laser_params.angle_min = -135; laser_params.angle_max = 135;
    laser_params.detection_margin = 0; laser_params.distance_no_detection = 6000;
    ts_position_t start_pos = {TS_MAP_SIZE / 2 * TS_MAP_SCALE, TS_MAP_SIZE / 2 * TS_MAP_SCALE, 0};
    
    ts_state_init(&state, map, &params, &laser_params, &start_pos, 100, 20, 600, 0);
    fprintf(stderr, "Debug: ts_state_init() finished. Starting serial setup...\n");

    const char* portname = "/dev/ttyS4";
    int fd = open(portname, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) { fprintf(stderr, "FATAL ERROR: Error opening %s: %s\n", portname, strerror(errno)); free(map); return -1; }
    set_serial_attributes(fd, B115200);
    fprintf(stderr, "Debug: Serial port %s configured successfully.\n", portname);
    
    fprintf(stderr, "\nDebug: Entering main loop to process real-time SLAM...\n");
    int frame_count = 0;
    while (1) 
    {
        // 从串口累积并解析一个完整的扫描数据包
        if (accumulate_and_parse_scan(fd, &scan) == 0) 
        {
            fprintf(stderr, "Debug: A full scan parsed successfully with %d points.\n", scan.nb_points);
            
            ts_sensor_data_t sensor_data;
            ts_build_scan_custom(&scan, &sensor_data, &state, 3); // 使用我们的自定义函数
            
            ts_iterative_map_building(&sensor_data, &state);

            fprintf(stdout, "Pose: x=%6.2f mm, y=%6.2f mm, theta=%6.2f deg\n",
                state.position.x, state.position.y, state.position.theta);
            fflush(stdout);

            frame_count++;
            if (frame_count % 20 == 0) { // 加快地图保存频率，方便观察
                fprintf(stderr, "\n--- Saving map to live_map.pgm ---\n");
                ts_save_map_pgm(map, map, "live_map.pgm", TS_MAP_SIZE, TS_MAP_SIZE);
            }
        }
    }
    
    close(fd);
    free(map);
    return 0;
}


