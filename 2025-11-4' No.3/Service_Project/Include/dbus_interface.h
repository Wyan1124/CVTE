//
#ifndef DBUS_INTERFACE_H
#define DBUS_INTERFACE_H

#include <glib.h>
#include <gio/gio.h>
#include "ITestService.h"

#define DBUS_BUS_NAME "com.example.TestService"
#define DBUS_OBJECT_PATH "/com/example/TestService"
#define DBUS_INTERFACE_NAME "com.example.TestService"

#ifdef __cplusplus
extern "C" {
#endif

    // DBus服务初始化
    gboolean dbus_service_init(GDBusConnection** connection, GError** error);
    void dbus_service_cleanup();

    // 注册对象和接口
    gboolean dbus_register_interface(GDBusConnection* connection, GError** error);

    // 发送信号
    void dbus_emit_bool_changed(bool value);
    void dbus_emit_int_changed(int value);
    void dbus_emit_double_changed(double value);
    void dbus_emit_string_changed(const char* value);
    void dbus_emit_info_changed(const TestInfo* info);

#ifdef __cplusplus
}
#endif

#endif // DBUS_INTERFACE_H
//