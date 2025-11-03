#include "client.h"
#include <iostream>
#include <memory>
#include <csignal>
#include <cstdlib>
#include <thread>
#include <chrono>

static volatile bool exit_flag = false;

void signal_handler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down client..." << std::endl;
    exit_flag = true;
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
}

int main() {
    std::cout << "Starting Test Client..." << std::endl;

    // 注册信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 创建客户端
    auto client = std::make_unique<DBusClient>();

    // 初始化客户端
    if (!client->Initialize()) {
        std::cerr << "Failed to initialize client" << std::endl;
        return 1;
    }

    std::cout << "Client started successfully!" << std::endl;
    std::cout << "Listening for broadcasts from service..." << std::endl;

    // 主循环
    while (!exit_flag) {
        show_menu();

        int choice;
        std::cin >> choice;

        switch (choice) {
            case 1: {
                std::cout << "Enter bool value (0/1): ";
                bool value;
                std::cin >> value;
                client->SetTestBool(value);
                break;
            }
            case 2: {
                std::cout << "Enter int value: ";
                int value;
                std::cin >> value;
                client->SetTestInt(value);
                break;
            }
            case 3: {
                std::cout << "Enter double value: ";
                double value;
                std::cin >> value;
                client->SetTestDouble(value);
                break;
            }
            case 4: {
                std::cout << "Enter string value: ";
                std::string value;
                std::cin >> value;
                client->SetTestString(value);
                break;
            }
            case 5: {
                TestInfo info;
                std::cout << "Enter bool value (0/1): ";
                std::cin >> info.bool_param;
                std::cout << "Enter int value: ";
                std::cin >> info.int_param;
                std::cout << "Enter double value: ";
                std::cin >> info.double_param;
                std::cout << "Enter string value: ";
                std::cin >> info.string_param;
                client->SetTestInfo(info);
                break;
            }
            case 6:
                client->GetTestBool();
                break;
            case 7:
                client->GetTestInt();
                break;
            case 8:
                client->GetTestDouble();
                break;
            case 9:
                client->GetTestString();
                break;
            case 10:
                client->GetTestInfo();
                break;
            case 11:
                client->ShowCurrentValues();
                break;
            case 12: {
                std::cout << "Enter filename to send: ";
                std::string filename;
                std::cin >> filename;
                client->SendTestFile(filename);
                break;
            }
            case 13:
                exit_flag = true;
                break;
            default:
                std::cout << "Invalid option!" << std::endl;
                break;
        }

        // 处理DBus事件
        while (g_main_context_iteration(nullptr, FALSE));

        // 短暂休眠
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "Shutting down client..." << std::endl;
    client->Cleanup();
    std::cout << "Client stopped." << std::endl;

    return 0;
}