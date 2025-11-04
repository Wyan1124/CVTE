cmake_minimum_required(VERSION 3.10)
project(Service_Project)

set(CMAKE_CXX_STANDARD 17)

# 先编译动态库，避免依赖问题
add_library(training_client SHARED
        Sources/training_library.cpp
        Sources/client.cpp
)

# 然后编译服务端可执行文件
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

target_include_directories(training_client PRIVATE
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

target_link_libraries(training_client
        glib-2.0
        gobject-2.0
        gio-2.0
        dbus-1
)

# 安装动态库
install(TARGETS training_client
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib
)

# 安装头文件
install(FILES Include/training_interface.h DESTINATION include)