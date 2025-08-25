
cmake_minimum_required(VERSION 3.14)
project(rpc_uart_rtos C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

add_library(rpc_core
    src/crc8.c
    src/link_layer.c
    src/transport.cpp
    src/app.cpp
    src/rtos_port.cpp
    src/uart_phys_mock.cpp
)

target_include_directories(rpc_core PUBLIC include)

add_executable(rpc_demo src/main.cpp)
target_link_libraries(rpc_demo rpc_core pthread)
