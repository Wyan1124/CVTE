#ifndef TRAINING_INTERFACE_H
#define TRAINING_INTERFACE_H

#include <string>

// 使用前向声明避免重定义
struct TestInfo;

class TrainingInterface {
public:
    virtual ~TrainingInterface() = default;

    // 初始化/清理接口
    virtual bool Initialize() = 0;
    virtual void Cleanup() = 0;

    // 交互式菜单接口 - 这个会处理所有用户交互
    virtual void RunInteractiveMenu() = 0;
};

// 创建接口实例的工厂函数
extern "C" TrainingInterface* CreateTrainingInterface();
extern "C" void DestroyTrainingInterface(TrainingInterface* interface);

#endif