# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only

# Unit tests using Qt Test framework

find_package(Qt6 REQUIRED COMPONENTS Test)

# Enable automoc for tests
set(CMAKE_AUTOMOC ON)

# Test executable for Config
add_executable(test_config test_config.cpp)
target_link_libraries(test_config PRIVATE
    astroit-shared
    Qt6::Test
)

# Add test to CTest
add_test(NAME ConfigTests COMMAND test_config)

# Test executable for Logger
add_executable(test_logger test_logger.cpp)
target_link_libraries(test_logger PRIVATE
    astroit-shared
    Qt6::Test
)

add_test(NAME LoggerTests COMMAND test_logger)

# Test executable for Layout
add_executable(test_layout test_layout.cpp)
target_link_libraries(test_layout PRIVATE
    astroit-shared
    Qt6::Test
)

target_compile_definitions(test_layout PRIVATE SOURCE_QML_DIR="${CMAKE_SOURCE_DIR}/resources/qml")

add_test(NAME LayoutTests COMMAND test_layout)

# Test executable for LX200 reply parsers
add_executable(test_parsers test_parsers.cpp)
target_link_libraries(test_parsers PRIVATE
    astroit-shared
    Qt6::Test
)

add_test(NAME ParserTests COMMAND test_parsers)

message(STATUS "Unit tests configured")

add_executable(test_device_state test_device_state.cpp)
target_link_libraries(test_device_state PRIVATE
    astroit-shared
    Qt6::Test
)

add_test(NAME DeviceStateTests COMMAND test_device_state)

# Test executable for ControllerProxy's named values
add_executable(test_controller_values test_controller_values.cpp)
target_link_libraries(test_controller_values PRIVATE
    astroit-shared
    Qt6::Test
)

add_test(NAME ControllerValuesTests COMMAND test_controller_values)
