# 规定CMake的最低版本要求
cmake_minimum_required(VERSION 3.16)

# 包含ESP-IDF的项目编译脚本
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# 定义项目名称
project(my-esp32s3-template)