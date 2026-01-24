# 规定 CMake 的最低版本要求
cmake_minimum_required(VERSION 3.16)

# 包含 ESP-IDF 的核心编译脚本
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# "Trim" the build. Include the minimal set of components, main, and anything it depends on.
idf_build_set_property(MINIMAL_BUILD ON)

# 定义你的项目名称
project(my-esp32s3-template)