#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "CoreSLAM.h"

#define TS_MAP_SIZE 600 // 使用我们之前确认的安全尺寸

// 我们自己的安全地图保存函数
void save_map_safely(ts_map_t *map, const char *filename, int width, int height) {
    FILE *f = fopen(filename, "wb");
    if (f == NULL) {
        fprintf(stderr, "Error: Could not open file %s to save map.\n", filename);
        return;
    }
    fprintf(f, "P5\n%d %d\n255\n", width, height);
    for (int i = 0; i < width * height; i++) {
        unsigned char pixel = (unsigned char)(map->map[i] >> 8);
        fwrite(&pixel, 1, 1, f);
    }
    fclose(f);
    fprintf(stderr, "Map successfully saved to %s (safe version).\n", filename);
}

int main(int argc, char *argv[]) {
    fprintf(stderr, "Debug: Final diagnostic program started.\n");
    
    // 1. 分配地图内存
    fprintf(stderr, "Debug: Allocating map memory (%d x %d)...\n", TS_MAP_SIZE, TS_MAP_SIZE);
    ts_map_t *map = (ts_map_t *)malloc(sizeof(ts_map_t));
    if (map == NULL) {
        fprintf(stderr, "FATAL ERROR: Failed to allocate memory for map!\n");
        return 1;
    }
    
    // 2. 初始化地图 (这个函数只清空地图，不进行SLAM计算)
    ts_map_init(map);
    fprintf(stderr, "Debug: Map initialized.\n");

    // 3. 直接尝试保存这张空白地图
    fprintf(stderr, "Debug: Attempting to save the empty map...\n");
    save_map_safely(map, "diagnostic_map.pgm", TS_MAP_SIZE, TS_MAP_SIZE);

    // 4. 释放内存并成功退出
    free(map);
    fprintf(stderr, "Debug: Program finished successfully. No crash occurred.\n");
    return 0;
}
