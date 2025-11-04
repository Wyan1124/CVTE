cmake_minimum_required(VERSION 3.10)
project(Client_Project)

set(CMAKE_CXX_STANDARD 17)

# 服务端头文件路径
set(SERVICE_INCLUDE_PATH "/home/franken/CODE/Service_Project/Include")

# 动态库所在目录
set(TRAINING_CLIENT_LIB_DIR "/home/franken/CODE/Service_Project/cmake-build-debug")

# 让 CMake 自动查找库（指定库名和路径）
find_library(TRAINING_CLIENT_LIB
        NAMES training_client  # 库名（对应 libtraining_client.so）
        PATHS ${TRAINING_CLIENT_LIB_DIR}  # 查找路径
        NO_DEFAULT_PATH  # 只在指定路径查找，不搜索系统默认路径
)

# 如果找不到库，直接报错并提示
if(NOT TRAINING_CLIENT_LIB)
    message(FATAL_ERROR "未找到 libtraining_client.so，路径: ${TRAINING_CLIENT_LIB_DIR}")
endif()

# 添加可执行文件
add_executable(Client_Project
        Sources/main.cpp
)

# 包含头文件
target_include_directories(Client_Project PRIVATE
        Include
        ${SERVICE_INCLUDE_PATH}
        /usr/include
        /usr/local/include
        /usr/include/glib-2.0
        /usr/lib/x86_64-linux-gnu/glib-2.0/include
)

# 链接找到的库（使用 find_library 返回的绝对路径）
target_link_libraries(Client_Project
        ${TRAINING_CLIENT_LIB}  # 这里是自动找到的绝对路径
        glib-2.0
        gobject-2.0
        gio-2.0
        dbus-1
)

# 运行时路径
set_target_properties(Client_Project PROPERTIES
        INSTALL_RPATH "${TRAINING_CLIENT_LIB_DIR}:/usr/lib:/usr/local/lib"
        BUILD_WITH_INSTALL_RPATH ON
)