cmake_minimum_required(VERSION 3.20)

project(my_thread_pool
    VERSION 0.1.0
    DESCRIPTION "Thread pool C++ tu xay tu dau, doi chieu voi BS::thread_pool"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Thu vien chi-header: khong sinh ra .lib/.a nao ca, chi truyen include path
# va cac co bien dich sang cho moi target lien ket toi no.
add_library(my_thread_pool INTERFACE)
add_library(mtp::my_thread_pool ALIAS my_thread_pool)

target_include_directories(my_thread_pool INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

target_compile_features(my_thread_pool INTERFACE cxx_std_20)

if (MSVC)
    target_compile_options(my_thread_pool INTERFACE /utf-8 /W4 /permissive-)
else()
    target_compile_options(my_thread_pool INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Thread pool can thu vien thread cua he thong (pthread tren Linux/macOS).
find_package(Threads REQUIRED)
target_link_libraries(my_thread_pool INTERFACE Threads::Threads)

option(MTP_BUILD_EXAMPLES "Build example programs" ON)
option(MTP_BUILD_TESTS "Build test programs" ON)

if (MTP_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Thu muc tests/ se duoc them o ticket MTP-002.
if (MTP_BUILD_TESTS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt)
    enable_testing()
    add_subdirectory(tests)
endif()
