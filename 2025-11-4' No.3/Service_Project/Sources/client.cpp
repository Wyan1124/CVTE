#include "client.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <thread>
#include <chrono>

#define DBUS_BUS_NAME "com.example.TestService"
#define DBUS_OBJECT_PATH "/com/example/TestService"
#define DBUS_INTERFACE_NAME "com.example.TestService"


///// 在 client.cpp 中添加自动显示函数
void DBusClient::show_updated_values(const std::string& source) {
    std::cout << "\n=== " << source << "数据更新 ===" << std::endl;
    std::cout << "当前数据状态：" << std::endl;
    std::cout << "Bool: " << current_bool_ << std::endl;
    std::cout << "Int: " << current_int_ << std::endl;
    std::cout << "Double: " << current_double_ << std::endl;
    std::cout << "String: " << current_string_ << std::endl;
    std::cout << "Info - Bool: " << current_info_.bool_param
              << ", Int: " << current_info_.int_param
              << ", Double: " << current_info_.double_param
              << ", String: " << current_info_.string_param << std::endl;
    std::cout << "======================" << std::endl;
}

DBusClient::DBusClient()
    : connection_(nullptr), proxy_(nullptr), signal_handler_id_(0),
      current_bool_(false), current_int_(0), current_double_(0.0) {
    // 添加结构体的初始值设置
    current_info_.bool_param = false;
    current_info_.int_param = 0;
    current_info_.double_param = 0.0;
    current_info_.string_param = "";
}

DBusClient::~DBusClient() {
    Cleanup();
}

bool DBusClient::Initialize() {
    GError* error = nullptr;

    // 连接DBus
    connection_ = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &error);
    if (!connection_) {
        std::cerr << "Failed to connect to DBus: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    // 创建代理
    proxy_ = g_dbus_proxy_new_sync(connection_,
                                  G_DBUS_PROXY_FLAGS_NONE,
                                  nullptr,
                                  DBUS_BUS_NAME,
                                  DBUS_OBJECT_PATH,
                                  DBUS_INTERFACE_NAME,
                                  nullptr,
                                  &error);

    if (!proxy_) {
        std::cerr << "Failed to create DBus proxy: " << error->message << std::endl;
        g_error_free(error);
        g_object_unref(connection_);
        connection_ = nullptr;
        return false;
    }

    // 连接信号处理
    signal_handler_id_ = g_signal_connect(proxy_, "g-signal",
                                         G_CALLBACK(on_signal), this);

    std::cout << "Client initialized successfully" << std::endl;
    return true;
}

void DBusClient::Cleanup() {
    if (signal_handler_id_ > 0) {
        g_signal_handler_disconnect(proxy_, signal_handler_id_);
        signal_handler_id_ = 0;
    }

    if (proxy_) {
        g_object_unref(proxy_);
        proxy_ = nullptr;
    }

    if (connection_) {
        g_object_unref(connection_);
        connection_ = nullptr;
    }
}

// 信号处理回调
void DBusClient::on_signal(GDBusProxy* proxy,
                          gchar* sender_name,
                          gchar* signal_name,
                          GVariant* parameters,
                          gpointer user_data) {
    DBusClient* client = static_cast<DBusClient*>(user_data);

    std::cout << "Received signal: " << signal_name << std::endl;

    if (g_strcmp0(signal_name, "OnTestBoolChanged") == 0) {
        gboolean value;
        g_variant_get(parameters, "(b)", &value);
        client->OnTestBoolChanged(value);
    }
    else if (g_strcmp0(signal_name, "OnTestIntChanged") == 0) {
        gint32 value;
        g_variant_get(parameters, "(i)", &value);
        client->OnTestIntChanged(value);
    }
    else if (g_strcmp0(signal_name, "OnTestDoubleChanged") == 0) {
        gdouble value;
        g_variant_get(parameters, "(d)", &value);
        client->OnTestDoubleChanged(value);
    }
    else if (g_strcmp0(signal_name, "OnTestStringChanged") == 0) {
        const gchar* value;
        g_variant_get(parameters, "(s)", &value);
        client->OnTestStringChanged(value);
    }
    else if (g_strcmp0(signal_name, "OnTestInfoChanged") == 0) {
        gboolean bool_val;
        gint32 int_val;
        gdouble double_val;
        const gchar* str_val;
        g_variant_get(parameters, "(bids)", &bool_val, &int_val, &double_val, &str_val);

        TestInfo info;
        info.bool_param = bool_val;
        info.int_param = int_val;
        info.double_param = double_val;
        info.string_param = str_val;
        client->OnTestInfoChanged(info);
    }
}

// ITestService实现
bool DBusClient::SetTestBool(bool param) {
    if (!proxy_) return false;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "SetTestBool",
                                             g_variant_new("(b)", param),
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call SetTestBool: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    gboolean success;
    g_variant_get(result, "(b)", &success);
    g_variant_unref(result);

    std::cout << "SetTestBool(" << param << ") = " << success << std::endl;

    // 更新本地缓存并显示
    if (success) {
        current_bool_ = param;
        current_info_.bool_param = param;
        show_updated_values("客户端");
    }

    return success;
}

bool DBusClient::SetTestInt(int param) {
    if (!proxy_) return false;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "SetTestInt",
                                             g_variant_new("(i)", param),
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call SetTestInt: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    gboolean success;
    g_variant_get(result, "(b)", &success);
    g_variant_unref(result);

    std::cout << "SetTestInt(" << param << ") = " << success << std::endl;

    // 更新本地缓存并显示
    if (success) {
        current_int_ = param;
        current_info_.int_param = param;
        show_updated_values("客户端");
    }

    return success;
}

bool DBusClient::SetTestDouble(double param) {
    if (!proxy_) return false;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "SetTestDouble",
                                             g_variant_new("(d)", param),
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call SetTestDouble: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    gboolean success;
    g_variant_get(result, "(b)", &success);
    g_variant_unref(result);

    std::cout << "SetTestDouble(" << param << ") = " << success << std::endl;

    // 更新本地缓存并显示
    if (success) {
        current_double_ = param;
        current_info_.double_param = param;
        show_updated_values("客户端");
    }

    return success;
}

bool DBusClient::SetTestString(const std::string& param) {
    if (!proxy_) return false;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "SetTestString",
                                             g_variant_new("(s)", param.c_str()),
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call SetTestString: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    gboolean success;
    g_variant_get(result, "(b)", &success);
    g_variant_unref(result);

    std::cout << "SetTestString(" << param << ") = " << success << std::endl;

    // 更新本地缓存并显示
    if (success) {
        current_string_ = param;
        current_info_.string_param = param;
        show_updated_values("客户端");
    }

    return success;
}

bool DBusClient::SetTestInfo(const TestInfo& param) {
    if (!proxy_) return false;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "SetTestInfo",
                                             g_variant_new("(bids)",
                                                          param.bool_param,
                                                          param.int_param,
                                                          param.double_param,
                                                          param.string_param.c_str()),
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call SetTestInfo: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    gboolean success;
    g_variant_get(result, "(b)", &success);
    g_variant_unref(result);

    std::cout << "SetTestInfo() = " << success << std::endl;

    // 更新本地缓存并显示
    if (success) {
        current_info_ = param;
        current_bool_ = param.bool_param;
        current_int_ = param.int_param;
        current_double_ = param.double_param;
        current_string_ = param.string_param;
        show_updated_values("客户端");
    }

    return success;
}

bool DBusClient::GetTestBool() {
    if (!proxy_) return false;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "GetTestBool",
                                             nullptr,
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call GetTestBool: " << error->message << std::endl;
        g_error_free(error);
        return false;
    }

    gboolean value;
    g_variant_get(result, "(b)", &value);
    g_variant_unref(result);

    current_bool_ = value;
    std::cout << "GetTestBool() = " << value << std::endl;
    return value;
}

int DBusClient::GetTestInt() {
    if (!proxy_) return 0;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "GetTestInt",
                                             nullptr,
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call GetTestInt: " << error->message << std::endl;
        g_error_free(error);
        return 0;
    }

    gint32 value;
    g_variant_get(result, "(i)", &value);
    g_variant_unref(result);

    current_int_ = value;
    std::cout << "GetTestInt() = " << value << std::endl;
    return value;
}

double DBusClient::GetTestDouble() {
    if (!proxy_) return 0.0;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "GetTestDouble",
                                             nullptr,
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call GetTestDouble: " << error->message << std::endl;
        g_error_free(error);
        return 0.0;
    }

    gdouble value;
    g_variant_get(result, "(d)", &value);
    g_variant_unref(result);

    current_double_ = value;
    std::cout << "GetTestDouble() = " << value << std::endl;
    return value;
}

std::string DBusClient::GetTestString() {
    if (!proxy_) return "";

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "GetTestString",
                                             nullptr,
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call GetTestString: " << error->message << std::endl;
        g_error_free(error);
        return "";
    }

    const gchar* value;
    g_variant_get(result, "(s)", &value);
    std::string result_str = value;
    g_variant_unref(result);

    current_string_ = result_str;
    std::cout << "GetTestString() = " << result_str << std::endl;
    return result_str;
}

TestInfo DBusClient::GetTestInfo() {
    TestInfo info = {};
    if (!proxy_) return info;

    GError* error = nullptr;
    GVariant* result = g_dbus_proxy_call_sync(proxy_,
                                             "GetTestInfo",
                                             nullptr,
                                             G_DBUS_CALL_FLAGS_NONE,
                                             -1,
                                             nullptr,
                                             &error);

    if (!result) {
        std::cerr << "Failed to call GetTestInfo: " << error->message << std::endl;
        g_error_free(error);
        return info;
    }

    gboolean bool_val;
    gint32 int_val;
    gdouble double_val;
    const gchar* str_val;
    g_variant_get(result, "(bids)", &bool_val, &int_val, &double_val, &str_val);
    g_variant_unref(result);

    info.bool_param = bool_val;
    info.int_param = int_val;
    info.double_param = double_val;
    info.string_param = str_val;

    current_info_ = info;
    std::cout << "GetTestInfo() completed" << std::endl;
    return info;
}

bool DBusClient::SendFile(const unsigned char* file_buf, size_t file_size) {
    // 简化实现，实际项目中需要共享内存传输
    std::cout << "SendFile called, size: " << file_size << " bytes" << std::endl;
    // 这里可以实现共享内存文件传输
    return true;
}
void DBusClient::ShowClientMenu() {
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

// ITestListener实现
void DBusClient::OnTestBoolChanged(bool param) {
    std::cout << "\n[服务端广播] Bool 值已更新: " << param << std::endl;
    current_bool_ = param;
    current_info_.bool_param = param;
    show_updated_values("服务端");
    ShowClientMenu();
}

void DBusClient::OnTestIntChanged(int param) {
    std::cout << "\n[服务端广播] Int 值已更新: " << param << std::endl;
    current_int_ = param;
    current_info_.int_param = param;
    show_updated_values("服务端");
    ShowClientMenu();
}

void DBusClient::OnTestDoubleChanged(double param) {
    std::cout << "\n[服务端广播] Double 值已更新: " << param << std::endl;
    current_double_ = param;
    current_info_.double_param = param;
    show_updated_values("服务端");
    ShowClientMenu();
}

void DBusClient::OnTestStringChanged(const std::string& param) {
    std::cout << "\n[服务端广播] String 值已更新: " << param << std::endl;
    current_string_ = param;
    current_info_.string_param = param;
    show_updated_values("服务端");
    ShowClientMenu();
}

void DBusClient::OnTestInfoChanged(const TestInfo& param) {
    std::cout << "\n[服务端广播] 结构体已更新" << std::endl;
    current_info_ = param;
    current_bool_ = param.bool_param;
    current_int_ = param.int_param;
    current_double_ = param.double_param;
    current_string_ = param.string_param;
    show_updated_values("服务端");
    ShowClientMenu();
}

void DBusClient::ShowCurrentValues() {
    std::cout << "\n--- Current Client Values ---" << std::endl;
    std::cout << "Bool: " << current_bool_ << std::endl;
    std::cout << "Int: " << current_int_ << std::endl;
    std::cout << "Double: " << current_double_ << std::endl;
    std::cout << "String: " << current_string_ << std::endl;
    std::cout << "Info - Bool: " << current_info_.bool_param
              << ", Int: " << current_info_.int_param
              << ", Double: " << current_info_.double_param
              << ", String: " << current_info_.string_param << std::endl;
}

bool DBusClient::SendTestFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return false;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<unsigned char> buffer(size);
    if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
        std::cerr << "Failed to read file: " << filename << std::endl;
        return false;
    }

    std::cout << "Read file: " << filename << ", size: " << size << " bytes" << std::endl;

    // 这里可以实现分包传输逻辑
    return SendFile(buffer.data(), size);
}