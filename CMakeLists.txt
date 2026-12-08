cmake_minimum_required(VERSION 3.16)
project(astral-mind LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(astral_headers INTERFACE)
target_include_directories(astral_headers INTERFACE ${CMAKE_SOURCE_DIR}/src)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    target_compile_options(astral_headers INTERFACE -mbmi2)
endif()

add_executable(astral-mind src/uci/main.cpp)
target_link_libraries(astral-mind PRIVATE astral_headers)

enable_testing()
add_executable(perft_test tests/perft_test.cpp)
target_link_libraries(perft_test PRIVATE astral_headers)
add_test(NAME PerftSuite COMMAND perft_test)
