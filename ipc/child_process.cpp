#include "ipc/child_process.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>

namespace qya::comm::ipc {

ChildProcess::ChildProcess() = default;

ChildProcess::~ChildProcess() { close(); }

bool ChildProcess::start(const std::wstring& commandLine, const std::wstring& workingDirectory)
{
    if (process_ != nullptr) {
        return false;
    }

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE inRead = nullptr;
    HANDLE inWrite = nullptr;
    HANDLE outRead = nullptr;
    HANDLE outWrite = nullptr;
    if (!CreatePipe(&inRead, &inWrite, &sa, 1024 * 1024) ||
        !CreatePipe(&outRead, &outWrite, &sa, 1024 * 1024)) {
        if (inRead != nullptr) CloseHandle(inRead);
        if (inWrite != nullptr) CloseHandle(inWrite);
        if (outRead != nullptr) CloseHandle(outRead);
        if (outWrite != nullptr) CloseHandle(outWrite);
        return false;
    }
    SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);

    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    startup.hStdInput = inRead;
    startup.hStdOutput = outWrite;
    startup.hStdError = nul != INVALID_HANDLE_VALUE ? nul : outWrite;

    PROCESS_INFORMATION pi{};
    std::wstring mutableCommand = commandLine;
    const BOOL created = CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                                        nullptr, workingDirectory.empty() ? nullptr : workingDirectory.c_str(),
                                        &startup, &pi);
    CloseHandle(inRead);
    CloseHandle(outWrite);
    if (nul != INVALID_HANDLE_VALUE) {
        CloseHandle(nul);
    }
    if (!created) {
        CloseHandle(inWrite);
        CloseHandle(outRead);
        return false;
    }
    CloseHandle(pi.hThread);

    stdinWrite_ = inWrite;
    stdoutRead_ = outRead;
    process_ = pi.hProcess;
    pid_ = pi.dwProcessId;

    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job != nullptr) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
        info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof(info)) != FALSE &&
            AssignProcessToJobObject(job, pi.hProcess) != FALSE) {
            job_ = job;
        } else {
            CloseHandle(job);
        }
    }
    return true;
}

bool ChildProcess::running() const
{
    if (process_ == nullptr) {
        return false;
    }
    DWORD code = 0;
    return GetExitCodeProcess(static_cast<HANDLE>(process_), &code) != FALSE && code == STILL_ACTIVE;
}

bool ChildProcess::waitForExit(unsigned timeoutMs)
{
    if (process_ == nullptr) {
        return true;
    }
    return WaitForSingleObject(static_cast<HANDLE>(process_), timeoutMs) == WAIT_OBJECT_0;
}

void ChildProcess::terminate(unsigned exitCode)
{
    if (process_ != nullptr) {
        TerminateProcess(static_cast<HANDLE>(process_), exitCode);
    }
}

bool ChildProcess::writeRaw(const void* data, std::size_t size)
{
    if (stdinWrite_ == nullptr || data == nullptr) {
        return false;
    }
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    std::size_t offset = 0;
    while (offset < size) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(size - offset, 1u << 20));
        DWORD written = 0;
        if (!WriteFile(static_cast<HANDLE>(stdinWrite_), bytes + offset, chunk, &written, nullptr) ||
            written == 0) {
            return false;
        }
        offset += written;
    }
    return true;
}

void ChildProcess::closeInput()
{
    if (stdinWrite_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(stdinWrite_));
        stdinWrite_ = nullptr;
    }
}

void ChildProcess::close()
{
    if (process_ != nullptr) {
        if (running()) {
            terminate(0);
            WaitForSingleObject(static_cast<HANDLE>(process_), 1000);
        }
        CloseHandle(static_cast<HANDLE>(process_));
        process_ = nullptr;
    }
    if (job_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(job_));
        job_ = nullptr;
    }
    closeInput();
    if (stdoutRead_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(stdoutRead_));
        stdoutRead_ = nullptr;
    }
    pid_ = 0;
}

} // namespace qya::comm::ipc