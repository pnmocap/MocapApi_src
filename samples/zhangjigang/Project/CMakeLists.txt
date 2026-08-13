cmake_minimum_required(VERSION 3.28)
project(MocapDemo)

# 基础配置
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

# 头文件路径（MocapApi.h）
include_directories(${CMAKE_SOURCE_DIR}/third_party/MocapApi/include)

# 库文件路径（MocapApi.lib）
link_directories(${CMAKE_SOURCE_DIR}/third_party/MocapApi/lib)

# 添加源码
add_executable(MocapDemo src/main.cpp)

# 链接库（仅核心库，避免冗余）
target_link_libraries(MocapDemo MocapApi.lib)

# 复制DLL到输出目录（确保运行时能找到）
add_custom_command(TARGET MocapDemo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_SOURCE_DIR}/third_party/MocapApi/lib/MocapApi.dll"
    $<TARGET_FILE_DIR:MocapDemo>
)

# Standalone tool: parse mocap log and compute per-type dt statistics
add_executable(MocapLogAnalyzer tools/mocap_log_analyzer/mocap_log_analyzer.cpp)