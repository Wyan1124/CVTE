cmake_minimum_required(VERSION 3.10)
project(Client_Project)

set(CMAKE_CXX_STANDARD 17)

# 添加可执行文件
add_executable(Client_Project
        Sources/main.cpp
        Sources/client.cpp
)

# 手动指定所有包含路径
target_include_directories(Client_Project PRIVATE
        Include
        /usr/include/glib-2.0
        /usr/lib/x86_64-linux-gnu/glib-2.0/include
        /usr/include/dbus-1.0
        /usr/lib/x86_64-linux-gnu/dbus-1.0/include
)

# 链接所有必需的 GLib 和 DBus 库
target_link_libraries(Client_Project
        glib-2.0
        gobject-2.0
        gio-2.0
        dbus-1
)