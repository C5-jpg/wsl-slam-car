<div align="center">

# 🏎️ WSL-SLAM-Car — 基于 CoreSLAM 的激光雷达自主导航系统

**TinySLAM · YDLIDAR X2 · ARM 交叉编译 · 实时建图**

[![C](https://img.shields.io/badge/C-99-A8B9CC.svg)](https://en.cppreference.com/w/c)
[![Python](https://img.shields.io/badge/Python-3-3776AB.svg)](https://www.python.org/)
[![CMake](https://img.shields.io/badge/CMake-3.10+-064F8C.svg)](https://cmake.org/)
[![ARM](https://img.shields.io/badge/ARM-Luckfox%20RK3588-00C1DE.svg)]()
[![License](https://img.shields.io/badge/License-MIT-green.svg)]()

**YDLIDAR X2 激光雷达 → CoreSLAM 实时建图 → PGM 地图输出 · 支持回环检测**

</div>

---

## 📋 项目概述

本项目实现了一套完整的 **SLAM（同步定位与建图）** 系统，搭载于小型自主导航小车。使用 **YDLIDAR X2 激光雷达** 扫描环境，通过 **CoreSLAM (TinySLAM)** 算法进行实时建图和位姿估计，支持 **回环检测 (Loop Closing)** 以修正累积漂移。

### 🔑 核心特性

- 🔦 **YDLIDAR X2 集成**: 完整的 0xAA55 协议解析与校验
- 🗺️ **CoreSLAM 算法**: 基于 TinySLAM 的实时栅格地图构建
- 🔄 **回环检测**: 自动识别重访区域并修正地图漂移
- 🤖 **ARM 交叉编译**: 支持 Luckfox Pico (Rockchip RK3588) 嵌入式平台
- 📡 **TCP Socket**: 端口 9999 实时数据传输
- 🧪 **模拟器**: Python LiDAR 数据模拟器，无需硬件即可测试

---

## 🏗️ 系统架构

```
┌──────────────────────────────────────────────────────────────┐
│                    SLAM 系统流水线                             │
│                                                               │
│  YDLIDAR X2          CoreSLAM Engine          Output          │
│  ┌─────────┐        ┌─────────────────┐     ┌──────────┐   │
│  │ 激光雷达 │──▶ 0xAA55 ──▶ 迭代建图   │──▶  │ 位姿输出  │   │
│  │ 串口通信 │  协议解析   │ 回环检测     │     │ PGM 地图  │   │
│  │ /dev/ttyS4│          │ 位姿估计     │     │ TCP 9999  │   │
│  └─────────┘           └─────────────────┘     └──────────┘   │
│       ▲                                                    │
│       │            开发工具                                 │
│  ┌────┴────┐    ┌──────────────┐                          │
│  │lidar_   │    │lidar_        │                          │
│  │relay.py │    │simulator.py  │                          │
│  │串口转发 │    │数据模拟生成  │                          │
│  └─────────┘    └──────────────┘                          │
└──────────────────────────────────────────────────────────────┘
```

---

## 📁 项目结构

```
wsl-slam-car/
│
├── 🔧 CoreSLAM 核心库
│   ├── CoreSLAM.h / CoreSLAM.c           # SLAM 算法核心
│   ├── CoreSLAM_ext.c                    # 扩展功能
│   ├── CoreSLAM_state.c                  # 状态管理
│   ├── CoreSLAM_random.c                 # 随机数生成
│   └── CoreSLAM_loop_closing.c           # 回环检测
│
├── 🚗 应用程序
│   ├── test_loop_closing.c               # 主程序: 实时 SLAM + 回环检测
│   ├── final_test.c                      # 诊断程序: 地图初始化测试
│   └── socket_listener.c                 # TCP 数据监听 (端口 9999)
│
├── 🐍 Python 工具
│   ├── lidar_relay.py                    # 串口数据转发 (WSL /dev/ttyS7)
│   └── lidar_simulator.py                # 模拟 LiDAR 数据 (0x55AA 协议)
│
├── 🔨 构建系统
│   ├── CMakeLists.txt                    # CMake 构建
│   ├── Makefile.am / configure.ac        # Autotools 构建
│   ├── bootstrap                         # Autotools 初始化
│   └── luckfox.cmake                     # ARM 交叉编译工具链
│
└── 📦 依赖与测试
    ├── test/                             # 测试数据 (.dat, .pgm)
    └── third_parties/                    # SDL 1.x 可视化库
```

---

## 🚀 快速开始

### 编译

```bash
# 方式一: CMake (推荐)
cmake -B build && cmake --build build

# 方式二: Autotools
./bootstrap && ./configure && make

# ARM 交叉编译 (Luckfox Pico)
cmake -DCMAKE_TOOLCHAIN_FILE=luckfox.cmake -B build && cmake --build build
```

### 运行

```bash
# 实时 SLAM (连接真实 LiDAR)
./test_loop_closing           # 从 /dev/ttyS4 读取

# 模拟模式 (无需硬件)
python3 lidar_simulator.py | ./final_slam_app

# TCP 监听
./socket_listener_static      # 监听端口 9999
```

---

## 🛠️ 技术栈

| 类别 | 技术 |
|:---:|:---:|
| 核心语言 | C (C99) |
| 构建系统 | CMake + Autotools |
| 算法 | CoreSLAM / TinySLAM |
| 硬件 | YDLIDAR X2 激光雷达 |
| 嵌入式 | Luckfox Pico (RK3588) |
| 可视化 | SDL 1.x |
| 工具 | Python (串口/模拟) |
| 通信 | TCP Socket + Serial (termios) |

---

<div align="center">

**⭐ 如果这个项目对您有帮助，请给个 Star！**

</div>
