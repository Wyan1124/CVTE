#ifndef TRAINING_H
#define TRAINING_H

#include "ITestService.h"
#include <vector>
#include <memory>

class TrainingService : public ITestService {
private:
    bool current_bool_;
    int current_int_;
    double current_double_;
    std::string current_string_;
    TestInfo current_info_;
    std::vector<std::shared_ptr<ITestListener>> listeners_;

public:
    TrainingService();

    // ITestService实现
    bool SetTestBool(bool param) override;
    bool SetTestInt(int param) override;
    bool SetTestDouble(double param) override;
    bool SetTestString(const std::string& param) override;
    bool SetTestInfo(const TestInfo& param) override;

    bool GetTestBool() override;
    int GetTestInt() override;
    double GetTestDouble() override;
    std::string GetTestString() override;
    TestInfo GetTestInfo() override;

    bool SendFile(const unsigned char* file_buf, size_t file_size) override;

    // 监听器管理
    void AddListener(std::shared_ptr<ITestListener> listener);
    void RemoveListener(std::shared_ptr<ITestListener> listener);

private:
    void NotifyBoolChanged(bool param);
    void NotifyIntChanged(int param);
    void NotifyDoubleChanged(double param);
    void NotifyStringChanged(const std::string& param);
    void NotifyInfoChanged(const TestInfo& param);

    void show_current_values_auto();//
};

// 声明全局变量
extern bool g_is_server_operation;
// 全局服务实例
extern std::shared_ptr<TrainingService> g_training_service;

#endif // TRAINING_H