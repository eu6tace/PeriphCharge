#include "periphcharge/win32_readonly_hid.hpp"

#ifdef _WIN32

#include <limits>
#include <string>

namespace pc {
namespace {

[[nodiscard]] bool IsDisconnectedError(DWORD error) noexcept {
    return error == ERROR_DEVICE_NOT_CONNECTED ||
           error == ERROR_INVALID_HANDLE ||
           error == ERROR_GEN_FAILURE ||
           error == ERROR_BROKEN_PIPE ||
           error == ERROR_NO_DATA ||
           error == ERROR_PIPE_NOT_CONNECTED;
}

} // namespace

ReadOnlyHidInput::~ReadOnlyHidInput() {
    close();
}

bool ReadOnlyHidInput::openUtf8Path(std::string_view path) noexcept {
    close();
    if (path.empty() || path.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        return false;

    const int inputLength = static_cast<int>(path.size());
    const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                              path.data(), inputLength, nullptr, 0);
    if (required <= 0)
        return false;

    std::wstring widePath(static_cast<std::size_t>(required), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(), inputLength,
                            widePath.data(), required) != required)
        return false;

    HANDLE file = CreateFileW(widePath.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                              OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!event) {
        CloseHandle(file);
        return false;
    }

    handle_ = file;
    event_ = event;
    return true;
}

HidReadResult ReadOnlyHidInput::read(std::span<std::uint8_t> buffer,
                                    DWORD timeoutMs,
                                    std::size_t& bytesRead) noexcept {
    bytesRead = 0;
    if (handle_ == INVALID_HANDLE_VALUE || event_ == nullptr || buffer.empty())
        return HidReadResult::Error;
    if (buffer.size() > static_cast<std::size_t>(std::numeric_limits<DWORD>::max()))
        return HidReadResult::Error;

    OVERLAPPED operation{};
    operation.hEvent = event_;
    ResetEvent(event_);

    DWORD transferred = 0;
    const BOOL completed = ReadFile(handle_, buffer.data(),
                                    static_cast<DWORD>(buffer.size()),
                                    &transferred, &operation);
    if (completed) {
        bytesRead = transferred;
        return transferred == 0 ? HidReadResult::Timeout : HidReadResult::Data;
    }

    const DWORD readError = GetLastError();
    if (readError != ERROR_IO_PENDING)
        return IsDisconnectedError(readError) ? HidReadResult::Disconnected : HidReadResult::Error;

    const DWORD waitResult = WaitForSingleObject(event_, timeoutMs);
    if (waitResult == WAIT_TIMEOUT) {
        (void)CancelIoEx(handle_, &operation);
        (void)WaitForSingleObject(event_, INFINITE);
        DWORD ignored = 0;
        (void)GetOverlappedResult(handle_, &operation, &ignored, FALSE);
        return HidReadResult::Timeout;
    }
    if (waitResult != WAIT_OBJECT_0) {
        (void)CancelIoEx(handle_, &operation);
        (void)WaitForSingleObject(event_, INFINITE);
        DWORD ignored = 0;
        (void)GetOverlappedResult(handle_, &operation, &ignored, FALSE);
        return HidReadResult::Error;
    }

    if (!GetOverlappedResult(handle_, &operation, &transferred, FALSE)) {
        const DWORD error = GetLastError();
        if (error == ERROR_OPERATION_ABORTED)
            return HidReadResult::Timeout;
        return IsDisconnectedError(error) ? HidReadResult::Disconnected : HidReadResult::Error;
    }

    bytesRead = transferred;
    return transferred == 0 ? HidReadResult::Timeout : HidReadResult::Data;
}

void ReadOnlyHidInput::close() noexcept {
    if (handle_ != INVALID_HANDLE_VALUE) {
        (void)CancelIoEx(handle_, nullptr);
        CloseHandle(handle_);
        handle_ = INVALID_HANDLE_VALUE;
    }
    if (event_) {
        CloseHandle(event_);
        event_ = nullptr;
    }
}

} // namespace pc

#endif // _WIN32
