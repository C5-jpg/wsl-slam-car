#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include "CoreSLAM.h"

#define TS_MAP_SIZE 600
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

// 数据包解析函数 (保持不变)
int parse_and_fill_sensor_data(int fd, ts_sensor_data_t *sensor_data) {
    static unsigned char buffer[4096];
    static int buffer_len = 0;
    static int current_scan_points = 0;
    static ts_sensor_data_t accumulating_data;
    int start_idx = -1;
    int bytes_read = read(fd, buffer + buffer_len, sizeof(buffer) - buffer_len);
    if (bytes_read <= 0) return -1;
    buffer_len += bytes_read;
    for (int i = 0; i < buffer_len - 1; ++i) { if (buffer[i] == 0xAA && buffer[i+1] == 0x55) { start_idx = i; break; } }
    if (start_idx == -1) return -1;
    if (buffer_len < start_idx + 10) return -1;
    unsigned char packet_type = buffer[start_idx + 2] & 0x01;
    int sample_count = buffer[start_idx + 3];
    int packet_len = 10 + sample_count * 2;
    if (buffer_len < start_idx + packet_len) return -1;
    if (packet_type == 1) {
        if (current_scan_points > 300) {
            memcpy(sensor_data, &accumulating_data, sizeof(ts_sensor_data_t));
            memset(&accumulating_data, 0, sizeof(ts_sensor_data_t));
            current_scan_points = 0;
            memmove(buffer, buffer + start_idx + packet_len, buffer_len - (start_idx + packet_len));
            buffer_len -= (start_idx + packet_len);
            return 0;
        } else {
            memset(&accumulating_data, 0, sizeof(ts_sensor_data_t));
            current_scan_points = 0;
        }
    }
    for (int i = 0; i < sample_count; ++i) {
        if (current_scan_points >= TEST_SCAN_SIZE) break;
        unsigned short distance_raw = *(unsigned short*)&buffer[start_idx + 10 + i * 2];
        accumulating_data.d[current_scan_points++] = distance_raw / 4;
    }
    memmove(buffer, buffer + start_idx + packet_len, buffer_len - (start_idx + packet_len));
    buffer_len -= (start_idx + packet_len);
    return -1;
}

// ===================================================================
// ================ 最终修复：我们自己的安全地图保存函数 ================
// ===================================================================
void save_map_safely(ts_map_t *map, const char *filename, int width, int height) {
    FILE *f;
    f = fopen(filename, "wb"); // 使用二进制写入模式
    if (f == NULL) {
        fprintf(stderr, "Error: Could not open file %s to save map.\n", filename);
        return;
    }

    // 写入PGM文件头
    fprintf(f, "P5\n%d %d\n255\n", width, height);

    // 写入地图数据
    // CoreSLAM的地图值是16位的，我们需要将其转换为8位灰度值
    // 一个简单的方法是取高8位
    for (int i = 0; i < width * height; i++) {
        unsigned char pixel = (unsigned char)(map->map[i] >> 8);
        fwrite(&pixel, 1, 1, f);
    }
    fclose(f);
    fprintf(stderr, "Map successfully saved to %s (safe version).\n", filename);
}


int main(int argc, char *argv[])
{
    ts_sensor_data_t sensor_data; 
    ts_state_t state;
    ts_robot_parameters_t params;
    ts_laser_parameters_t laser_params;

    fprintf(stderr, "Debug: Program started. Initializing...\n");
    
    ts_map_t *map = (ts_map_t *)malloc(sizeof(ts_map_t));
    if (map == NULL) { fprintf(stderr, "FATAL ERROR: Failed to allocate memory for map!\n"); return 1; }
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
        if (parse_and_fill_sensor_data(fd, &sensor_data) == 0) 
        {
            ts_iterative_map_building(&sensor_data, &state);

            fprintf(stdout, "Pose: x=%6.2f mm, y=%6.2f mm, theta=%6.2f deg\n",
                state.position.x, state.position.y, state.position.theta);
            fflush(stdout);

            frame_count++;
            if (frame_count % 200 == 0) { // 每200帧保存一次
                //fprintf(stderr, "\n--- Saving map to live_map.pgm ---\n");
                save_map_safely(map, "/userdata/live_map.pgm", TS_MAP_SIZE, TS_MAP_SIZE);  
                // ############ 最终修复：调用我们自己的、绝对安全的保存函数 ############
                save_map_safely(map, "live_map.pgm", TS_MAP_SIZE, TS_MAP_SIZE);
            }
        }
    }
    
    close(fd);
    free(map);
    return 0;
}
