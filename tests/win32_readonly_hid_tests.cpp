#include "periphcharge/win32_readonly_hid.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <string>
#include <string_view>

namespace {

class NamedPipeFixture final {
public:
    NamedPipeFixture() {
        name_ = L"\\\\.\\pipe\\PeriphChargeReadOnlyTest_" +
                std::to_wstring(GetCurrentProcessId()) + L"_" +
                std::to_wstring(++sequence_);
        server_ = CreateNamedPipeW(name_.c_str(), PIPE_ACCESS_OUTBOUND,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT, 1, 256, 256, 0, nullptr);
        assert(server_ != INVALID_HANDLE_VALUE);
    }

    ~NamedPipeFixture() {
        client_.close();
        if (server_ != INVALID_HANDLE_VALUE) {
            (void)DisconnectNamedPipe(server_);
            CloseHandle(server_);
        }
    }

    bool connect() {
        const std::string utf8Name(name_.begin(), name_.end());
        if (!client_.openUtf8Path(utf8Name))
            return false;
        if (!ConnectNamedPipe(server_, nullptr))
            return GetLastError() == ERROR_PIPE_CONNECTED;
        return true;
    }

    bool write(std::span<const std::uint8_t> bytes) {
        DWORD written = 0;
        return WriteFile(server_, bytes.data(), static_cast<DWORD>(bytes.size()),
                         &written, nullptr) && written == bytes.size();
    }

    void disconnectServer() {
        if (server_ != INVALID_HANDLE_VALUE) {
            CloseHandle(server_);
            server_ = INVALID_HANDLE_VALUE;
        }
    }

    pc::ReadOnlyHidInput& client() { return client_; }

private:
    inline static unsigned sequence_ = 0;
    std::wstring name_;
    HANDLE server_{INVALID_HANDLE_VALUE};
    pc::ReadOnlyHidInput client_;
};

} // namespace

int main() {
    pc::ReadOnlyHidInput closed;
    assert(!static_cast<bool>(closed));

    const char invalidUtf8[] = {static_cast<char>(0xFF)};
    assert(!closed.openUtf8Path(std::string_view(invalidUtf8, sizeof(invalidUtf8))));
    assert(!static_cast<bool>(closed));

    std::array<std::uint8_t, 65> report{};
    std::size_t bytesRead = 123;
    assert(closed.read(report, 10, bytesRead) == pc::HidReadResult::Error);
    assert(bytesRead == 0);

    // Data path: open with GENERIC_READ and receive a complete input buffer.
    {
        NamedPipeFixture pipe;
        assert(pipe.connect());
        const std::array<std::uint8_t, 5> payload{0x03, 0x55, 0x40, 0x01, 0x2A};
        assert(pipe.write(payload));
        bytesRead = 0;
        const auto result = pipe.client().read(report, 1000, bytesRead);
        assert(result == pc::HidReadResult::Data);
        assert(bytesRead == payload.size());
        for (std::size_t i = 0; i < payload.size(); ++i)
            assert(report[i] == payload[i]);
    }

    // Pending read is cancelled at timeout and the handle remains reusable.
    {
        NamedPipeFixture pipe;
        assert(pipe.connect());
        bytesRead = 99;
        assert(pipe.client().read(report, 20, bytesRead) == pc::HidReadResult::Timeout);
        assert(bytesRead == 0);

        const std::array<std::uint8_t, 2> payload{0x03, 0x55};
        assert(pipe.write(payload));
        bytesRead = 0;
        assert(pipe.client().read(report, 1000, bytesRead) == pc::HidReadResult::Data);
        assert(bytesRead == payload.size());
    }

    // A server-side close must be surfaced as a disconnect, not as valid data.
    {
        NamedPipeFixture pipe;
        assert(pipe.connect());
        pipe.disconnectServer();
        bytesRead = 99;
        assert(pipe.client().read(report, 1000, bytesRead) == pc::HidReadResult::Disconnected);
        assert(bytesRead == 0);
    }

    // Closing and opening a fresh path repeatedly must remain supported.
    {
        NamedPipeFixture first;
        assert(first.connect());
        first.client().close();
        NamedPipeFixture second;
        assert(second.connect());
        const std::array<std::uint8_t, 1> payload{0x7F};
        assert(second.write(payload));
        bytesRead = 0;
        assert(second.client().read(report, 1000, bytesRead) == pc::HidReadResult::Data);
        assert(bytesRead == 1 && report[0] == 0x7F);
    }

    return 0;
}
