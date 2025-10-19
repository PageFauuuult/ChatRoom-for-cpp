cmake_minimum_required(VERSION 3.10)
project(demo_project)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 生成两个可执行文件
add_executable(demo_server demo_server.cpp)
add_executable(demo_client demo_client.cpp)
