#include <algorithm>
#include "training.h"
#include "dbus_interface.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <openssl/md5.h>

std::shared_ptr<TrainingService> g_training_service;

// 定义全局变量
bool g_is_server_operation = false;
TrainingService::TrainingService()
    : current_bool_(false), current_int_(0), current_double_(0.0) {
    // 添加结构体的初始值设置
    current_info_.bool_param = false;
    current_info_.int_param = 0;
    current_info_.double_param = 0.0;
    current_info_.string_param = "";
}


bool TrainingService::SetTestBool(bool param) {
    std::cout << "Service: SetTestBool(" << param << ")" << std::endl;
    current_bool_ = param;
    current_info_.bool_param = param;
    if (!g_is_server_operation) {
        NotifyBoolChanged(param);
        dbus_emit_bool_changed(param);
    }

    //show_current_values_auto();
    return true;
}

bool TrainingService::SetTestInt(int param) {
    std::cout << "Service: SetTestInt(" << param << ")" << std::endl;
    current_int_ = param;
    current_info_.int_param = param;
    if (!g_is_server_operation) {
        NotifyIntChanged(param);
        dbus_emit_int_changed(param);
    }
    //show_current_values_auto();
    return true;
}

bool TrainingService::SetTestDouble(double param) {
    std::cout << "Service: SetTestDouble(" << param << ")" << std::endl;
    current_double_ = param;
    current_info_.double_param = param;
    if (!g_is_server_operation) {
        NotifyDoubleChanged(param);
        dbus_emit_double_changed(param);
    }
    //show_current_values_auto();
    return true;
}

bool TrainingService::SetTestString(const std::string& param) {
    std::cout << "Service: SetTestString(" << param << ")" << std::endl;
    current_string_ = param;
    current_info_.string_param = param;
    if (!g_is_server_operation) {
        NotifyStringChanged(param);
        dbus_emit_string_changed(param.c_str());
    }
    //show_current_values_auto();
    return true;
}

bool TrainingService::SetTestInfo(const TestInfo& param) {
    std::cout << "Service: SetTestInfo("
              << param.bool_param << ", "
              << param.int_param << ", "
              << param.double_param << ", "
              << param.string_param << ")" << std::endl;
    current_info_ = param;
    current_bool_ = param.bool_param;
    current_int_ = param.int_param;
    current_double_ = param.double_param;
    current_string_ = param.string_param;
    if (!g_is_server_operation) {
        NotifyInfoChanged(param);
        dbus_emit_info_changed(&param);
    }
    //show_current_values_auto();
    return true;
}

void TrainingService::show_current_values_auto() {
    std::cout << "\n=== 数据已更新 ===" << std::endl;
    std::cout << "当前数据状态：" << std::endl;
    std::cout << "Bool: " << current_bool_ << std::endl;
    std::cout << "Int: " << current_int_ << std::endl;
    std::cout << "Double: " << current_double_ << std::endl;
    std::cout << "String: " << current_string_ << std::endl;
    std::cout << "Info - Bool: " << current_info_.bool_param
              << ", Int: " << current_info_.int_param
              << ", Double: " << current_info_.double_param
              << ", String: " << current_info_.string_param << std::endl;
    std::cout << "==================" << std::endl;
}


bool TrainingService::GetTestBool() {
    //std::cout << "Service: GetTestBool() = " << current_bool_ << std::endl;
    return current_bool_;
}

int TrainingService::GetTestInt() {
    //std::cout << "Service: GetTestInt() = " << current_int_ << std::endl;
    return current_int_;
}

double TrainingService::GetTestDouble() {
    //std::cout << "Service: GetTestDouble() = " << current_double_ << std::endl;
    return current_double_;
}

std::string TrainingService::GetTestString() {
    //std::cout << "Service: GetTestString() = " << current_string_ << std::endl;
    return current_string_;
}

TestInfo TrainingService::GetTestInfo() {
    std::cout << "Service: GetTestInfo()" << std::endl;
    return current_info_;
}

bool TrainingService::SendFile(const unsigned char* file_buf, size_t file_size) {
    std::cout << "Service: SendFile received, size: " << file_size << " bytes" << std::endl;

    // 计算MD5
    unsigned char md5[MD5_DIGEST_LENGTH];
    MD5(file_buf, file_size, md5);

    // 输出MD5
    std::stringstream md5_ss;
    for(int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        md5_ss << std::hex << std::setw(2) << std::setfill('0') << (int)md5[i];
    }
    std::cout << "File MD5: " << md5_ss.str() << std::endl;

    // 保存文件
    std::ofstream file("received_file.bin", std::ios::binary);
    if(file.is_open()) {
        file.write(reinterpret_cast<const char*>(file_buf), file_size);
        file.close();
        std::cout << "File saved as received_file.bin" << std::endl;
        return true;
    }

    return false;
}

void TrainingService::AddListener(std::shared_ptr<ITestListener> listener) {
    listeners_.push_back(listener);
}

/*void TrainingService::RemoveListener(std::shared_ptr<ITestListener> listener) {
    // 简化实现，实际项目中需要更精确的删除
    listeners_.erase(
        std::remove(listeners_.begin(), listeners_.end(), listener),
        listeners_.end()
    );
}*/
void TrainingService::RemoveListener(std::shared_ptr<ITestListener> listener) {
    // 正确的方式：使用 erase-remove idiom
    listeners_.erase(
        std::remove_if(listeners_.begin(), listeners_.end(),
            [&listener](const std::shared_ptr<ITestListener>& ptr) {
                return ptr == listener;
            }),
        listeners_.end()
    );
}
void TrainingService::NotifyBoolChanged(bool param) {
    for(auto& listener : listeners_) {
        listener->OnTestBoolChanged(param);
    }
}

void TrainingService::NotifyIntChanged(int param) {
    for(auto& listener : listeners_) {
        listener->OnTestIntChanged(param);
    }
}

void TrainingService::NotifyDoubleChanged(double param) {
    for(auto& listener : listeners_) {
        listener->OnTestDoubleChanged(param);
    }
}

void TrainingService::NotifyStringChanged(const std::string& param) {
    for(auto& listener : listeners_) {
        listener->OnTestStringChanged(param);
    }
}

void TrainingService::NotifyInfoChanged(const TestInfo& param) {
    for(auto& listener : listeners_) {
        listener->OnTestInfoChanged(param);
    }
}