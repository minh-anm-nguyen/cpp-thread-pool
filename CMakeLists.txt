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

# ============================================================================
# Target tien ich: format / format-check  (ticket MTP-004)
# ============================================================================
# clang-format thuong khong nam tren PATH tren Windows; no di kem Visual Studio
# trong VC/Tools/Llvm. Dua duong dan do vao HINTS de khoi phai cai them gi.
find_program(MTP_CLANG_FORMAT
    NAMES clang-format
    HINTS "$ENV{VCINSTALLDIR}/Tools/Llvm/x64/bin"
          "$ENV{VCINSTALLDIR}/Tools/Llvm/bin"
          "$ENV{ProgramFiles}/LLVM/bin"
          "D:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/Llvm/x64/bin"
          "C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin")

if (MTP_CLANG_FORMAT)
    file(GLOB_RECURSE MTP_FORMAT_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/examples/*.cpp)

    add_custom_target(format
        COMMAND ${MTP_CLANG_FORMAT} -i --style=file ${MTP_FORMAT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-format: dinh dang lai toan bo source"
        VERBATIM)

    # Dung cho CI: khong sua file, chi bao loi neu co file chua dung dinh dang.
    add_custom_target(format-check
        COMMAND ${MTP_CLANG_FORMAT} --dry-run --Werror --style=file ${MTP_FORMAT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-format: kiem tra dinh dang (khong sua file)"
        VERBATIM)

    message(STATUS "clang-format: ${MTP_CLANG_FORMAT} (co target 'format' va 'format-check')")
else()
    message(STATUS "clang-format: khong tim thay - bo qua target 'format'")
endif()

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
