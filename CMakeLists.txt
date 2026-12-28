cmake_minimum_required(VERSION 3.24)
project(PeriphCharge VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "PeriphCharge currently targets Windows only.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(hidapi CONFIG REQUIRED)

add_executable(PeriphCharge WIN32
  src/main.cpp
  src/x6_driver.cpp
  src/win32_readonly_hid.cpp
)
target_include_directories(PeriphCharge PRIVATE include)
target_link_libraries(PeriphCharge PRIVATE hidapi::hidapi user32 shell32 advapi32)
target_compile_definitions(PeriphCharge PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
if(MSVC)
  target_compile_options(PeriphCharge PRIVATE /W4 /permissive- /EHsc)
else()
  target_compile_options(PeriphCharge PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(PeriphChargeTests tests/x6_parser_tests.cpp src/x6_driver.cpp)
target_include_directories(PeriphChargeTests PRIVATE include)
add_test(NAME x6_parser_tests COMMAND PeriphChargeTests)

add_executable(DeviceRegistryTests tests/device_registry_tests.cpp)
target_include_directories(DeviceRegistryTests PRIVATE include)
add_test(NAME device_registry_tests COMMAND DeviceRegistryTests)

add_executable(DeviceStateTests tests/device_state_tests.cpp)
target_include_directories(DeviceStateTests PRIVATE include)
add_test(NAME device_state_tests COMMAND DeviceStateTests)

add_executable(LowBatteryTests tests/low_battery_tests.cpp)
target_include_directories(LowBatteryTests PRIVATE include)
add_test(NAME low_battery_tests COMMAND LowBatteryTests)


add_executable(Win32ReadOnlyHidTests tests/win32_readonly_hid_tests.cpp src/win32_readonly_hid.cpp)
target_include_directories(Win32ReadOnlyHidTests PRIVATE include)
target_compile_definitions(Win32ReadOnlyHidTests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
add_test(NAME win32_readonly_hid_tests COMMAND Win32ReadOnlyHidTests)

foreach(test_target PeriphChargeTests DeviceRegistryTests DeviceStateTests LowBatteryTests Win32ReadOnlyHidTests)
  if(MSVC)
    target_compile_options(${test_target} PRIVATE /UNDEBUG)
  else()
    target_compile_options(${test_target} PRIVATE -UNDEBUG)
  endif()
endforeach()
