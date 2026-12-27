#include "periphcharge/win32_readonly_hid.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <string_view>

int main() {
    pc::ReadOnlyHidInput input;
    assert(!static_cast<bool>(input));

    // Invalid UTF-8 is rejected before CreateFileW is called.
    const char invalidUtf8[] = {static_cast<char>(0xFF)};
    assert(!input.openUtf8Path(std::string_view(invalidUtf8, sizeof(invalidUtf8))));
    assert(!static_cast<bool>(input));

    std::array<std::uint8_t, 65> report{};
    std::size_t bytesRead = 123;
    assert(input.read(report, 10, bytesRead) == pc::HidReadResult::Error);
    assert(bytesRead == 0);
    return 0;
}
