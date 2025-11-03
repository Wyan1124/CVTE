#include "training.h"
#include "dbus_interface.h"
#include <iostream>
#include <glib.h>
#include <gio/gio.h>
#include <memory>
#include <cstdlib>
#include <csignal>

static volatile gboolean exit_flag = FALSE;

static void signal_handler(int signum) {
    std::cout << "\nReceived signal " << signum << ", shutting down..." << std::endl;
    exit_flag = TRUE;
}

static void show_menu() {
    std::cout << "\n=== Service Server Menu ===" << std::endl;
    std::cout << "1. Show current values" << std::endl;
    std::cout << "2. Set test values manually" << std::endl;
    std::cout << "3. Exit" << std::endl;
    std::cout << "Choose an option: ";
}

static void show_current_values() {
    if (!g_training_service) return;

    std::cout << "\n--- Current Values ---" << std::endl;
    std::cout << "Bool: " << g_training_service->GetTestBool() << std::endl;
    std::cout << "Int: " << g_training_service->GetTestInt() << std::endl;
    std::cout << "Double: " << g_training_service->GetTestDouble() << std::endl;
    std::cout << "String: " << g_training_service->GetTestString() << std::endl;

    TestInfo info = g_training_service->GetTestInfo();
    std::cout << "Info - Bool: " << info.bool_param
              << ", Int: " << info.int_param
              << ", Double: " << info.double_param
              << ", String: " << info.string_param << std::endl;
}

static void set_values_manually() {
    if (!g_training_service) return;

    std::cout << "\n--- Set Values Manually ---" << std::endl;

    std::cout << "Set bool (0/1): ";
    bool bool_val;
    std::cin >> bool_val;
    g_training_service->SetTestBool(bool_val);

    std::cout << "Set int: ";
    int int_val;
    std::cin >> int_val;
    g_training_service->SetTestInt(int_val);

    std::cout << "Set double: ";
    double double_val;
    std::cin >> double_val;
    g_training_service->SetTestDouble(double_val);

    std::cout << "Set string: ";
    std::string string_val;
    std::cin >> string_val;
    g_training_service->SetTestString(string_val);

    TestInfo info;
    info.bool_param = bool_val;
    info.int_param = int_val;
    info.double_param = double_val;
    info.string_param = string_val;
    g_training_service->SetTestInfo(info);

    std::cout << "All values set successfully!" << std::endl;
}

int main() {
    std::cout << "Starting Test Service Server..." << std::endl;

    // 注册信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 初始化服务
    g_training_service = std::make_shared<TrainingService>();

    // 初始化DBus
    GError* error = nullptr;
    GDBusConnection* connection = nullptr;

    if (!dbus_service_init(&connection, &error)) {
        std::cerr << "Failed to initialize DBus: " << error->message << std::endl;
        g_error_free(error);
        return 1;
    }

    // 注册DBus接口
    if (!dbus_register_interface(connection, &error)) {
        std::cerr << "Failed to register DBus interface: " << error->message << std::endl;
        g_error_free(error);
        dbus_service_cleanup();
        return 1;
    }

    // 获取总线名
    guint owner_id = g_bus_own_name_on_connection(connection,
                                                 DBUS_BUS_NAME,
                                                 G_BUS_NAME_OWNER_FLAGS_NONE,
                                                 nullptr,
                                                 nullptr,
                                                 nullptr,
                                                 nullptr);

    std::cout << "Service started successfully!" << std::endl;
    std::cout << "Bus name: " << DBUS_BUS_NAME << std::endl;
    std::cout << "Object path: " << DBUS_OBJECT_PATH << std::endl;
    std::cout << "Press Ctrl+C to exit" << std::endl;

    // 主循环
    GMainLoop* main_loop = g_main_loop_new(nullptr, FALSE);

    // 命令行交互线程
    while (!exit_flag) {
        show_menu();

        int choice;
        std::cin >> choice;

        switch (choice) {
            case 1:
                show_current_values();
                break;
            case 2:
                set_values_manually();
                break;
            case 3:
                exit_flag = TRUE;
                break;
            default:
                std::cout << "Invalid option!" << std::endl;
                break;
        }

        // 处理事件
        while (g_main_context_iteration(nullptr, FALSE));
    }

    std::cout << "Shutting down service..." << std::endl;

    // 清理资源
    if (main_loop) {
        g_main_loop_quit(main_loop);
        g_main_loop_unref(main_loop);
    }

    g_bus_unown_name(owner_id);
    dbus_service_cleanup();
    g_training_service.reset();

    std::cout << "Service stopped." << std::endl;
    return 0;
}