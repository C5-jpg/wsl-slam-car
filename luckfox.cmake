# 设置目标系统名称
set(CMAKE_SYSTEM_NAME Linux)
# 设置目标处理器架构
set(CMAKE_SYSTEM_PROCESSOR arm)

# 精确指定C和C++交叉编译器
set(CMAKE_C_COMPILER arm-rockchip830-linux-uclibcgnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-rockchip830-linux-uclibcgnueabihf-g++)

# 设置根路径查找模式，防止使用主机系统的库
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
