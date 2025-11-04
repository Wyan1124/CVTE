#include "training.h"
#include "dbus_interface.h"
#include <iostream>
#include <glib.h>
#include <gio/gio.h>
#include <memory>
#include <cstdlib>
#include <csignal>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

static volatile gboolean exit_flag = FALSE;
static GMainLoop* main_loop = nullptr;

static void signal_handler(int signum) {
    std::cout << "\nReceived signal " << signum << ", shutting down..." << std::endl;
    exit_flag = TRUE;
    if (main_loop) {
        g_main_loop_quit(main_loop);
    }
}

// 设置非阻塞输入
static void set_nonblocking_mode(bool enable) {
    static struct termios original_termios;
    static bool initialized = false;

    if (!initialized) {
        tcgetattr(STDIN_FILENO, &original_termios);
        initialized = true;
    }

    struct termios new_termios = original_termios;
    if (enable) {
        new_termios.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
    } else {
        tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
    }
}

// 检查是否有输入
static bool has_input() {
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

static void show_menu() {
    std::cout << "\n=== Service Server Menu ===" << std::endl;
    std::cout << "1. Show current values" << std::endl;
    std::cout << "2. Set test values manually" << std::endl;
    std::cout << "3. Exit" << std::endl;
    std::cout << "Choose an option: ";
    std::cout.flush();  // 确保立即输出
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

// 添加自动显示函数
static void show_updated_values() {
    if (!g_training_service) return;

    std::cout << "\n=== 数据更新 ===" << std::endl;
    std::cout << "当前数据状态：" << std::endl;
    std::cout << "Bool: " << g_training_service->GetTestBool() << std::endl;
    std::cout << "Int: " << g_training_service->GetTestInt() << std::endl;
    std::cout << "Double: " << g_training_service->GetTestDouble() << std::endl;
    std::cout << "String: " << g_training_service->GetTestString() << std::endl;

    TestInfo info = g_training_service->GetTestInfo();
    std::cout << "Info - Bool: " << info.bool_param
              << ", Int: " << info.int_param
              << ", Double: " << info.double_param
              << ", String: " << info.string_param << std::endl;
    std::cout << "======================" << std::endl;

    // 重新显示菜单提示
    show_menu();
}

static void set_values_manually() {
    if (!g_training_service) return;

    std::cout << "\n--- Set Values Manually ---" << std::endl;

    // 设置服务端操作标志，阻止单个字段的广播
    g_is_server_operation = true;

    // 设置布尔值
    std::cout << "Set bool (0/1): ";
    std::string bool_input;
    std::cin >> bool_input;

    if (bool_input != "0" && bool_input != "1") {
        std::cout << "输入错误，请输入 0 或 1！" << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        g_is_server_operation = false;  // 恢复标志
        return;
    }
    bool bool_val = (bool_input == "1");
    g_training_service->SetTestBool(bool_val);

    // 设置整数值
    std::cout << "Set int: ";
    std::string int_input;
    std::cin >> int_input;

    bool is_valid_int = true;
    for (char c : int_input) {
        if (!std::isdigit(c) && c != '-') {
            is_valid_int = false;
            break;
        }
    }

    if (!is_valid_int) {
        std::cout << "输入类型错误，请输入整数！" << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        g_is_server_operation = false;
        return;
    }

    try {
        int int_val = std::stoi(int_input);
        g_training_service->SetTestInt(int_val);
    } catch (const std::exception& e) {
        std::cout << "数值超出范围，请输入有效的整数！" << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        g_is_server_operation = false;
        return;
    }

    // 设置双精度值
    std::cout << "Set double: ";
    std::string double_input;
    std::cin >> double_input;

    try {
        double double_val = std::stod(double_input);
        g_training_service->SetTestDouble(double_val);
    } catch (const std::exception& e) {
        std::cout << "输入类型错误，请输入有效的数字！" << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        g_is_server_operation = false;
        return;
    }

    // 设置字符串值
    std::cout << "Set string: ";
    std::string string_val;
    std::cin >> string_val;

    if (std::cin.fail()) {
        std::cout << "输入错误，请重新操作！" << std::endl;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        g_is_server_operation = false;
        return;
    }
    g_training_service->SetTestString(string_val);

    // 设置结构体（确保数据同步）
    TestInfo info;
    info.bool_param = bool_val;
    info.int_param = std::stoi(int_input);
    info.double_param = std::stod(double_input);
    info.string_param = string_val;
    g_training_service->SetTestInfo(info);

    // 恢复服务端操作标志
    g_is_server_operation = false;

    // 手动发射一次完整的结构体更新信号
    dbus_emit_info_changed(&info);

    // 显示结果
    std::cout << "\n[服务端修改] 所有参数已更新完成！" << std::endl;
    show_updated_values();
    std::cout << "已广播数据更新给所有客户端" << std::endl;
    std::cout << "All values set successfully!" << std::endl;
}

// 添加服务端监听器类
class ServiceListener : public ITestListener {
public:
    void OnTestBoolChanged(bool param) override {
        std::cout << "\n[客户端修改] Bool 值已更新: " << param << std::endl;
        show_updated_values();
    }

    void OnTestIntChanged(int param) override {
        std::cout << "\n[客户端修改] Int 值已更新: " << param << std::endl;
        show_updated_values();
    }

    void OnTestDoubleChanged(double param) override {
        std::cout << "\n[客户端修改] Double 值已更新: " << param << std::endl;
        show_updated_values();
    }

    void OnTestStringChanged(const std::string& param) override {
        std::cout << "\n[客户端修改] String 值已更新: " << param << std::endl;
        show_updated_values();
    }

    void OnTestInfoChanged(const TestInfo& param) override {
        std::cout << "\n[客户端修改] 结构体已更新" << std::endl;
        show_updated_values();
    }
};

// 定时检查用户输入的回调函数
static gboolean check_user_input(gpointer user_data) {
    if (has_input()) {
        int choice;
        std::cin >> choice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                show_current_values();
                show_menu();
                break;
            case 2:
                set_values_manually();
                show_menu();
                break;
            case 3:
                exit_flag = TRUE;
                g_main_loop_quit(main_loop);
                break;
            default:
                std::cout << "Invalid option!" << std::endl;
                show_menu();
                break;
        }
    }

    return !exit_flag;  // 如果退出标志为真，停止定时器
}

int main() {
    std::cout << "Starting Test Service Server..." << std::endl;

    // 注册信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 初始化服务
    g_training_service = std::make_shared<TrainingService>();

    // 注册服务端监听器
    auto service_listener = std::make_shared<ServiceListener>();
    g_training_service->AddListener(service_listener);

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

    // 设置非阻塞输入
    set_nonblocking_mode(true);

    // 创建主循环
    main_loop = g_main_loop_new(nullptr, FALSE);

    // 显示初始菜单
    show_menu();

    // 添加定时器检查用户输入（每100ms检查一次）
    g_timeout_add(100, check_user_input, nullptr);

    // 运行主循环（这会处理DBus消息）
    g_main_loop_run(main_loop);

    std::cout << "Shutting down service..." << std::endl;

    // 恢复终端设置
    set_nonblocking_mode(false);

    // 清理资源
    if (main_loop) {
        g_main_loop_unref(main_loop);
    }

    g_bus_unown_name(owner_id);
    dbus_service_cleanup();
    g_training_service.reset();

    std::cout << "Service stopped." << std::endl;
    return 0;
}