#pragma once

#include <cstddef>
#include <string>

namespace qya::comm::ipc {

// 启动带 stdin/stdout 管道的子进程，并绑定父进程拥有的 Job Object：
// 父进程退出时系统自动结束子进程，避免搜索等后台服务变成孤儿进程。
class ChildProcess {
public:
    ChildProcess();
    ~ChildProcess();

    ChildProcess(const ChildProcess&) = delete;
    ChildProcess& operator=(const ChildProcess&) = delete;

    bool start(const std::wstring& commandLine, const std::wstring& workingDirectory = {});
    bool running() const;
    bool waitForExit(unsigned timeoutMs);
    void terminate(unsigned exitCode = 0);
    bool writeRaw(const void* data, std::size_t size);
    void closeInput();

    void* stdinWriteHandle() const { return stdinWrite_; }
    void* stdoutReadHandle() const { return stdoutRead_; }
    unsigned long processId() const { return pid_; }

    void close();

private:
    void* process_ = nullptr;
    void* job_ = nullptr;
    void* stdinWrite_ = nullptr;
    void* stdoutRead_ = nullptr;
    unsigned long pid_ = 0;
};

} // namespace qya::comm::ipc