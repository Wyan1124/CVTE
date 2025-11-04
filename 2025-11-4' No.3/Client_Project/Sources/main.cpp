#include "training_interface.h"  // 从服务端安装的头文件
#include <iostream>
#include <memory>

int main() {
    std::cout << "Starting Test Client..." << std::endl;

    // 创建训练接口实例
    std::unique_ptr<TrainingInterface> training_interface(CreateTrainingInterface());

    // 初始化
    if (!training_interface->Initialize()) {
        std::cerr << "Failed to initialize training interface" << std::endl;
        return 1;
    }

    std::cout << "Client started successfully!" << std::endl;

    // 运行交互式菜单 - 所有交互逻辑都在动态库中
    training_interface->RunInteractiveMenu();

    std::cout << "Shutting down client..." << std::endl;

    // 清理
    training_interface->Cleanup();
    DestroyTrainingInterface(training_interface.release());

    std::cout << "Client stopped." << std::endl;

    return 0;
}