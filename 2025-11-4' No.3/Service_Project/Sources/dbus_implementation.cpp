#include "dbus_interface.h"
#include "training.h"
#include <glib.h>
#include <gio/gio.h>
#include <iostream>
#include <cstring>

static GDBusConnection* g_connection = nullptr;
static guint g_registration_id = 0;

// DBus方法调用处理
static void handle_method_call(GDBusConnection* connection,
                              const gchar* sender,
                              const gchar* object_path,
                              const gchar* interface_name,
                              const gchar* method_name,
                              GVariant* parameters,
                              GDBusMethodInvocation* invocation,
                              gpointer user_data) {

    std::cout << "DBus method called: " << method_name << std::endl;

    if(g_strcmp0(method_name, "SetTestBool") == 0) {
        gboolean param;
        g_variant_get(parameters, "(b)", &param);
        bool result = g_training_service->SetTestBool(param);
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(b)", result));
    }
    else if(g_strcmp0(method_name, "SetTestInt") == 0) {
        gint32 param;
        g_variant_get(parameters, "(i)", &param);
        bool result = g_training_service->SetTestInt(param);
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(b)", result));
    }
    else if(g_strcmp0(method_name, "SetTestDouble") == 0) {
        gdouble param;
        g_variant_get(parameters, "(d)", &param);
        bool result = g_training_service->SetTestDouble(param);
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(b)", result));
    }
    else if(g_strcmp0(method_name, "SetTestString") == 0) {
        const gchar* param;
        g_variant_get(parameters, "(s)", &param);
        bool result = g_training_service->SetTestString(param);
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(b)", result));
    }
    else if(g_strcmp0(method_name, "SetTestInfo") == 0) {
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

        bool result = g_training_service->SetTestInfo(info);
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(b)", result));
    }
    else if(g_strcmp0(method_name, "GetTestBool") == 0) {
        bool result = g_training_service->GetTestBool();
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(b)", result));
    }
    else if(g_strcmp0(method_name, "GetTestInt") == 0) {
        int result = g_training_service->GetTestInt();
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(i)", result));
    }
    else if(g_strcmp0(method_name, "GetTestDouble") == 0) {
        double result = g_training_service->GetTestDouble();
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(d)", result));
    }
    else if(g_strcmp0(method_name, "GetTestString") == 0) {
        std::string result = g_training_service->GetTestString();
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(s)", result.c_str()));
    }
    else if(g_strcmp0(method_name, "GetTestInfo") == 0) {
        TestInfo result = g_training_service->GetTestInfo();
        g_dbus_method_invocation_return_value(invocation,
            g_variant_new("(bids)",
                result.bool_param,
                result.int_param,
                result.double_param,
                result.string_param.c_str()));
    }

}

// DBus接口信息
static const GDBusInterfaceVTable interface_vtable = {
    handle_method_call,
    nullptr, // get_property
    nullptr  // set_property
};

gboolean dbus_service_init(GDBusConnection** connection, GError** error) {
    g_connection = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, error);
    if(!g_connection) {
        return FALSE;
    }

    *connection = g_connection;
    return TRUE;
}

void dbus_service_cleanup() {
    if(g_registration_id > 0) {
        g_dbus_connection_unregister_object(g_connection, g_registration_id);
        g_registration_id = 0;
    }
    if(g_connection) {
        g_object_unref(g_connection);
        g_connection = nullptr;
    }
}

gboolean dbus_register_interface(GDBusConnection* connection, GError** error) {
    static GDBusNodeInfo* introspection_data = nullptr;

    const gchar introspection_xml[] =
        "<node>"
        "  <interface name='com.example.TestService'>"
        "    <method name='SetTestBool'>"
        "      <arg type='b' name='param' direction='in'/>"
        "      <arg type='b' name='result' direction='out'/>"
        "    </method>"
        "    <method name='SetTestInt'>"
        "      <arg type='i' name='param' direction='in'/>"
        "      <arg type='b' name='result' direction='out'/>"
        "    </method>"
        "    <method name='SetTestDouble'>"
        "      <arg type='d' name='param' direction='in'/>"
        "      <arg type='b' name='result' direction='out'/>"
        "    </method>"
        "    <method name='SetTestString'>"
        "      <arg type='s' name='param' direction='in'/>"
        "      <arg type='b' name='result' direction='out'/>"
        "    </method>"
        "    <method name='SetTestInfo'>"
        "      <arg type='b' name='bool_param' direction='in'/>"
        "      <arg type='i' name='int_param' direction='in'/>"
        "      <arg type='d' name='double_param' direction='in'/>"
        "      <arg type='s' name='string_param' direction='in'/>"
        "      <arg type='b' name='result' direction='out'/>"
        "    </method>"
        "    <method name='GetTestBool'>"
        "      <arg type='b' name='result' direction='out'/>"
        "    </method>"
        "    <method name='GetTestInt'>"
        "      <arg type='i' name='result' direction='out'/>"
        "    </method>"
        "    <method name='GetTestDouble'>"
        "      <arg type='d' name='result' direction='out'/>"
        "    </method>"
        "    <method name='GetTestString'>"
        "      <arg type='s' name='result' direction='out'/>"
        "    </method>"
        "    <method name='GetTestInfo'>"
        "      <arg type='b' name='bool_result' direction='out'/>"
        "      <arg type='i' name='int_result' direction='out'/>"
        "      <arg type='d' name='double_result' direction='out'/>"
        "      <arg type='s' name='string_result' direction='out'/>"
        "    </method>"
        "    <signal name='OnTestBoolChanged'>"
        "      <arg type='b' name='param'/>"
        "    </signal>"
        "    <signal name='OnTestIntChanged'>"
        "      <arg type='i' name='param'/>"
        "    </signal>"
        "    <signal name='OnTestDoubleChanged'>"
        "      <arg type='d' name='param'/>"
        "    </signal>"
        "    <signal name='OnTestStringChanged'>"
        "      <arg type='s' name='param'/>"
        "    </signal>"
        "    <signal name='OnTestInfoChanged'>"
        "      <arg type='b' name='bool_param'/>"
        "      <arg type='i' name='int_param'/>"
        "      <arg type='d' name='double_param'/>"
        "      <arg type='s' name='string_param'/>"
        "    </signal>"
        "  </interface>"
        "</node>";

    introspection_data = g_dbus_node_info_new_for_xml(introspection_xml, nullptr);
    if(!introspection_data) {
        g_set_error(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Failed to parse introspection XML");
        return FALSE;
    }

    GDBusInterfaceInfo* interface_info = introspection_data->interfaces[0];

    g_registration_id = g_dbus_connection_register_object(
        connection,
        DBUS_OBJECT_PATH,
        interface_info,
        &interface_vtable,
        nullptr, // user_data
        nullptr, // user_data_free_func
        error);

    return g_registration_id > 0;
}

// 信号发射函数
void dbus_emit_bool_changed(bool value) {
    if(g_connection) {
        g_dbus_connection_emit_signal(
            g_connection,
            nullptr,
            DBUS_OBJECT_PATH,
            DBUS_INTERFACE_NAME,
            "OnTestBoolChanged",
            g_variant_new("(b)", value),
            nullptr);
    }
}

void dbus_emit_int_changed(int value) {
    if(g_connection) {
        g_dbus_connection_emit_signal(
            g_connection,
            nullptr,
            DBUS_OBJECT_PATH,
            DBUS_INTERFACE_NAME,
            "OnTestIntChanged",
            g_variant_new("(i)", value),
            nullptr);
    }
}

void dbus_emit_double_changed(double value) {
    if(g_connection) {
        g_dbus_connection_emit_signal(
            g_connection,
            nullptr,
            DBUS_OBJECT_PATH,
            DBUS_INTERFACE_NAME,
            "OnTestDoubleChanged",
            g_variant_new("(d)", value),
            nullptr);
    }
}

void dbus_emit_string_changed(const char* value) {
    if(g_connection) {
        g_dbus_connection_emit_signal(
            g_connection,
            nullptr,
            DBUS_OBJECT_PATH,
            DBUS_INTERFACE_NAME,
            "OnTestStringChanged",
            g_variant_new("(s)", value),
            nullptr);
    }
}

void dbus_emit_info_changed(const TestInfo* info) {
    if(g_connection && info) {
        g_dbus_connection_emit_signal(
            g_connection,
            nullptr,
            DBUS_OBJECT_PATH,
            DBUS_INTERFACE_NAME,
            "OnTestInfoChanged",
            g_variant_new("(bids)",
                info->bool_param,
                info->int_param,
                info->double_param,
                info->string_param.c_str()),
            nullptr);
    }
}