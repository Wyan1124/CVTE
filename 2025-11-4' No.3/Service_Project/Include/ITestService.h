#ifndef ITESTSERVICE_H
#define ITESTSERVICE_H

#include <string>
#include <memory>

struct TestInfo {
    bool bool_param;
    int int_param;
    double double_param;
    std::string string_param;
};

class ITestService {
public:
    virtual ~ITestService() = default;

    // Set接口
    virtual bool SetTestBool(bool param) = 0;
    virtual bool SetTestInt(int param) = 0;
    virtual bool SetTestDouble(double param) = 0;
    virtual bool SetTestString(const std::string& param) = 0;
    virtual bool SetTestInfo(const TestInfo& param) = 0;

    // Get接口
    virtual bool GetTestBool() = 0;
    virtual int GetTestInt() = 0;
    virtual double GetTestDouble() = 0;
    virtual std::string GetTestString() = 0;
    virtual TestInfo GetTestInfo() = 0;

    // 文件传输接口
    virtual bool SendFile(const unsigned char* file_buf, size_t file_size) = 0;
};

class ITestListener {
public:
    virtual ~ITestListener() = default;

    // 广播接口
    virtual void OnTestBoolChanged(bool param) = 0;
    virtual void OnTestIntChanged(int param) = 0;
    virtual void OnTestDoubleChanged(double param) = 0;
    virtual void OnTestStringChanged(const std::string& param) = 0;
    virtual void OnTestInfoChanged(const TestInfo& param) = 0;
};

#endif // ITESTSERVICE_H