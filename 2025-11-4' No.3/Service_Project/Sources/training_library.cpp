#include "training_interface.h"
#include "ITestService.h"  // 包含 ITestService 而不是 client.h
#include "client.h"        // 如果需要 DBusClient 的话
#include <iostream>
#include <limits>
#include <memory>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <glib.h>
#include <csignal>
#include <thread>
#include <chrono>

// 如果还有重定义问题，在这里定义 TestInfo
#ifdef TESTINFO_REDEFINED
struct TestInfo {
    bool bool_param;
    int int_param;
    double double_param;
    std::string string_param;
};
#endif

class TrainingImplementation : public TrainingInterface {
private:
    std::unique_ptr<DBusClient> client_;
    volatile bool exit_flag_;
    GMainLoop* main_loop_;

    // 信号处理
    static void signal_handler(int signal) {
        std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    }

public:
    TrainingImplementation() : exit_flag_(false), main_loop_(nullptr) {}

    ~TrainingImplementation() override {
        Cleanup();
    }

    bool Initialize() override {
        std::cout << "Initializing Training Library..." << std::endl;

        // 注册信号处理
        signal(SIGINT, signal_handler);
        signal(SIGTERM, signal_handler);

        // 创建DBus客户端
        client_ = std::make_unique<DBusClient>();
        if (!client_->Initialize()) {
            std::cerr << "Failed to initialize DBus client" << std::endl;
            return false;
        }

        std::cout << "Training library initialized successfully!" << std::endl;
        return true;
    }

    void Cleanup() override {
        exit_flag_ = true;

        if (main_loop_) {
            g_main_loop_quit(main_loop_);
            main_loop_ = nullptr;
        }

        if (client_) {
            client_->Cleanup();
            client_.reset();
        }

        restore_terminal_settings();
        std::cout << "Training library cleaned up." << std::endl;
    }

private:
    // 设置非阻塞输入
    void setup_nonblocking_input() {
        static struct termios original_termios;
        static bool initialized = false;

        if (!initialized) {
            tcgetattr(STDIN_FILENO, &original_termios);
            initialized = true;
        }

        struct termios new_termios = original_termios;
        new_termios.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
    }

    void restore_terminal_settings() {
        static struct termios original_termios;
        static bool initialized = false;

        if (!initialized) {
            tcgetattr(STDIN_FILENO, &original_termios);
            initialized = true;
        }
        tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
    }

    // 检查是否有输入
    bool has_user_input() {
        struct timeval tv = {0, 0};
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
    }

    void show_menu() {
        std::cout << "\n=== Client Menu ===" << std::endl;
        std::cout << "1. Set Test Bool" << std::endl;
        std::cout << "2. Set Test Int" << std::endl;
        std::cout << "3. Set Test Double" << std::endl;
        std::cout << "4. Set Test String" << std::endl;
        std::cout << "5. Set Test Info" << std::endl;
        std::cout << "6. Get Test Bool" << std::endl;
        std::cout << "7. Get Test Int" << std::endl;
        std::cout << "8. Get Test Double" << std::endl;
        std::cout << "9. Get Test String" << std::endl;
        std::cout << "10. Get Test Info" << std::endl;
        std::cout << "11. Show Current Values" << std::endl;
        std::cout << "12. Send Test File" << std::endl;
        std::cout << "13. Exit" << std::endl;
        std::cout << "Choose an option: ";
        std::cout.flush();
    }

    // 处理用户输入的静态函数
    static gboolean handle_user_input(gpointer user_data) {
        TrainingImplementation* self = static_cast<TrainingImplementation*>(user_data);
        return self->process_user_input();
    }

    // 处理用户输入的实例函数
    gboolean process_user_input() {
        static bool show_menu_flag = true;

        if (exit_flag_) {
            return FALSE;
        }

        if (show_menu_flag) {
            show_menu();
            show_menu_flag = false;
        }

        if (has_user_input()) {
            int choice;
            std::cin >> choice;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            show_menu_flag = true;

            switch (choice) {
                case 1: {
                    std::cout << "Enter bool value (0/1): ";
                    int input;
                    std::cin >> input;

                    if (std::cin.fail()) {
                        std::cout << "输入类型错误，请重新输入！" << std::endl;
                        std::cin.clear();
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    } else if (input != 0 && input != 1) {
                        std::cout << "请输入 0 或 1！" << std::endl;
                    } else {
                        bool value = (input == 1);
                        client_->SetTestBool(value);
                    }
                    break;
                }
                case 2: {
                    std::cout << "Enter int value: ";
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
                    } else {
                        try {
                            int value = std::stoi(int_input);
                            client_->SetTestInt(value);
                        } catch (const std::exception& e) {
                            std::cout << "数值超出范围，请输入有效的整数！" << std::endl;
                        }
                    }
                    break;
                }
                case 3: {
                    std::cout << "Enter double value: ";
                    std::string double_input;
                    std::cin >> double_input;

                    try {
                        double value = std::stod(double_input);
                        client_->SetTestDouble(value);
                    } catch (const std::exception& e) {
                        std::cout << "输入类型错误，请输入有效的数字！" << std::endl;
                    }
                    break;
                }
                case 4: {
                    std::cout << "Enter string value: ";
                    std::string value;
                    std::cin >> value;

                    if (std::cin.fail()) {
                        std::cout << "输入错误，请重新输入字符串！" << std::endl;
                        std::cin.clear();
                    } else {
                        client_->SetTestString(value);
                    }
                    break;
                }
                case 5: {
                    // 使用 ITestService.h 中的 TestInfo 定义
                    ::TestInfo info;

                    std::cout << "Enter bool value (0/1): ";
                    std::string bool_input;
                    std::cin >> bool_input;

                    if (bool_input != "0" && bool_input != "1") {
                        std::cout << "布尔值输入错误，请输入 0 或 1！" << std::endl;
                    } else {
                        info.bool_param = (bool_input == "1");

                        std::cout << "Enter int value: ";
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
                            std::cout << "整数值输入错误，请输入整数！" << std::endl;
                        } else {
                            try {
                                info.int_param = std::stoi(int_input);

                                std::cout << "Enter double value: ";
                                std::string double_input;
                                std::cin >> double_input;

                                try {
                                    info.double_param = std::stod(double_input);

                                    std::cout << "Enter string value: ";
                                    std::cin >> info.string_param;

                                    if (std::cin.fail()) {
                                        std::cout << "字符串输入错误，请重新操作！" << std::endl;
                                        std::cin.clear();
                                    } else {
                                        client_->SetTestInfo(info);
                                    }
                                } catch (const std::exception& e) {
                                    std::cout << "双精度值输入错误，请输入有效的数字！" << std::endl;
                                }
                            } catch (const std::exception& e) {
                                std::cout << "整数值超出范围，请输入有效的整数！" << std::endl;
                            }
                        }
                    }
                    break;
                }
                case 6:
                    client_->GetTestBool();
                    break;
                case 7:
                    client_->GetTestInt();
                    break;
                case 8:
                    client_->GetTestDouble();
                    break;
                case 9:
                    client_->GetTestString();
                    break;
                case 10:
                    client_->GetTestInfo();
                    break;
                case 11:
                    client_->ShowCurrentValues();
                    break;
                case 12: {
                    std::cout << "Enter filename to send: ";
                    std::string filename;
                    std::cin >> filename;
                    client_->SendTestFile(filename);
                    break;
                }
                case 13:
                    exit_flag_ = true;
                    if (main_loop_) {
                        g_main_loop_quit(main_loop_);
                    }
                    break;
                default:
                    std::cout << "Invalid option!" << std::endl;
                    break;
            }
        }

        return !exit_flag_;
    }

public:
    void RunInteractiveMenu() override {
        std::cout << "Starting Training Library Interactive Menu..." << std::endl;
        std::cout << "Listening for broadcasts from service..." << std::endl;
        
        // 设置非阻塞输入
        setup_nonblocking_input();
        
        // 创建 GLib 主循环
        main_loop_ = g_main_loop_new(nullptr, FALSE);
        
        // 添加定时器检查用户输入（每100ms检查一次）
        g_timeout_add(100, handle_user_input, this);
        
        // 运行主循环
        g_main_loop_run(main_loop_);
        
        // 清理
        restore_terminal_settings();
        
        if (main_loop_) {
            g_main_loop_unref(main_loop_);
            main_loop_ = nullptr;
        }
        
        std::cout << "Training Library menu stopped." << std::endl;
    }
};

// 工厂函数实现
extern "C" TrainingInterface* CreateTrainingInterface() {
    return new TrainingImplementation();
}

extern "C" void DestroyTrainingInterface(TrainingInterface* interface) {
    if (interface) {
        delete interface;
    }
}