#ifndef CLIENT_H
#define CLIENT_H

#include "ITestService.h"
#include <glib.h>
#include <gio/gio.h>
#include <memory>
#include <vector>

class DBusClient : public ITestService, public ITestListener {
private:
    GDBusConnection* connection_;
    GDBusProxy* proxy_;
    gulong signal_handler_id_;

    // 当前值缓存
    bool current_bool_;
    int current_int_;
    double current_double_;
    std::string current_string_;
    TestInfo current_info_;

public:
    DBusClient();
    virtual ~DBusClient();

    bool Initialize();
    void Cleanup();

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



    // ITestListener实现
    void OnTestBoolChanged(bool param) override;
    void OnTestIntChanged(int param) override;
    void OnTestDoubleChanged(double param) override;
    void OnTestStringChanged(const std::string& param) override;
    void OnTestInfoChanged(const TestInfo& param) override;

    // 工具函数
    void ShowCurrentValues();
    bool SendTestFile(const std::string& filename);
    void show_updated_values(const std::string& source);  // 添加这行
    static void ShowClientMenu();

private:
    static void on_signal(GDBusProxy* proxy,
                         gchar* sender_name,
                         gchar* signal_name,
                         GVariant* parameters,
                         gpointer user_data);
};

#endif // CLIENT_H