
cmake_minimum_required(VERSION 3.10)
project(Service_Project)

set(CMAKE_CXX_STANDARD 17)

# 添加可执行文件 - 只添加 .cpp 文件，不要添加 .h 文件
add_executable(Service_Project
        Sources/server.cpp
        Sources/training.cpp
        Sources/dbus_implementation.cpp
)

# 手动指定所有包含路径
target_include_directories(Service_Project PRIVATE
        Include
        /usr/include/glib-2.0
        /usr/lib/x86_64-linux-gnu/glib-2.0/include
        /usr/include/dbus-1.0
        /usr/lib/x86_64-linux-gnu/dbus-1.0/include
)

# 链接所有必需的库，包括 OpenSSL
target_link_libraries(Service_Project
        glib-2.0
        gobject-2.0
        gio-2.0
        dbus-1
        ssl
        crypto
)