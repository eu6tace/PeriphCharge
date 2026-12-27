#pragma once

#ifdef _WIN32

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace pc {

enum class HidReadResult {
    Data,
    Timeout,
    Disconnected,
    Error
};

// Opens an already-enumerated HID interface with GENERIC_READ only.
// This class intentionally exposes no write, feature-report, or mode API.
class ReadOnlyHidInput final {
public:
    ReadOnlyHidInput() noexcept = default;
    ~ReadOnlyHidInput();

    ReadOnlyHidInput(const ReadOnlyHidInput&) = delete;
    ReadOnlyHidInput& operator=(const ReadOnlyHidInput&) = delete;

    [[nodiscard]] bool openUtf8Path(std::string_view path) noexcept;
    [[nodiscard]] HidReadResult read(std::span<std::uint8_t> buffer,
                                     DWORD timeoutMs,
                                     std::size_t& bytesRead) noexcept;
    void close() noexcept;

    [[nodiscard]] explicit operator bool() const noexcept {
        return handle_ != INVALID_HANDLE_VALUE;
    }

private:
    HANDLE handle_{INVALID_HANDLE_VALUE};
    HANDLE event_{nullptr};
};

} // namespace pc

#endif // _WIN32
