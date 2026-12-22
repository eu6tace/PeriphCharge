cmake_minimum_required(VERSION 3.24)
project(PeriphCharge VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(PeriphChargeCore
  src/x6_driver.cpp
  src/device_catalog.cpp
  src/device_state.cpp
)
target_include_directories(PeriphChargeCore PUBLIC include)
if(MSVC)
  target_compile_options(PeriphChargeCore PRIVATE /W4 /permissive-)
else()
  target_compile_options(PeriphChargeCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(PeriphChargeTests tests/x6_parser_tests.cpp)
target_link_libraries(PeriphChargeTests PRIVATE PeriphChargeCore)
add_test(NAME x6_parser_tests COMMAND PeriphChargeTests)
add_executable(PeriphChargeCatalogTests tests/device_catalog_tests.cpp)
target_link_libraries(PeriphChargeCatalogTests PRIVATE PeriphChargeCore)
add_test(NAME device_catalog_tests COMMAND PeriphChargeCatalogTests)
add_executable(PeriphChargeStateTests tests/device_state_tests.cpp)
target_link_libraries(PeriphChargeStateTests PRIVATE PeriphChargeCore)
add_test(NAME device_state_tests COMMAND PeriphChargeStateTests)

# Keep assert-based test checks active even when the CI configuration is Release.
foreach(test_target PeriphChargeTests PeriphChargeCatalogTests PeriphChargeStateTests)
  if(MSVC)
    target_compile_options(${test_target} PRIVATE /UNDEBUG)
  else()
    target_compile_options(${test_target} PRIVATE -UNDEBUG)
  endif()
endforeach()

if(WIN32)
  find_package(hidapi CONFIG REQUIRED)
  add_executable(PeriphCharge WIN32 src/main.cpp)
  target_link_libraries(PeriphCharge PRIVATE PeriphChargeCore hidapi::hidapi user32 shell32 advapi32)
  target_compile_definitions(PeriphCharge PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
  if(MSVC)
    target_compile_options(PeriphCharge PRIVATE /W4 /permissive- /EHsc)
  endif()
  install(TARGETS PeriphCharge RUNTIME DESTINATION .)
endif()
