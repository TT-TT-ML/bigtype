cmake_minimum_required(VERSION 3.14)

# ---------------------------------------------------------------------------
#  自测矩阵：C++11/14/17/20/23 × -O0/-O2，外加 windows.h 交叠与宏开关组合
#  用法：cmake -S . -B build && cmake --build build && ctest --test-dir build -V
# ---------------------------------------------------------------------------
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(BIGTYPE_TEST_SOURCES
    test_bigtype.cpp
    macro_modes.cpp)

# std 23 需要 CMake 3.20+ 才能通过 CXX_STANDARD 表达
set(BIGTYPE_ALL_STANDARDS 11 14 17 20)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.20)
    list(APPEND BIGTYPE_ALL_STANDARDS 23)
endif()

function(bigtype_make_test name src std level)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        return()
    endif()
    set(target "${name}-cxx${std}-O${level}")
    add_executable(${target} "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
    target_link_libraries(${target} PRIVATE bigtype)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD ${std}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic "-O${level}")
        # MinGW：使用 <format> 的可执行文件必须静态链接，否则运行时报
        # 0xC0000139 (ENTRYPOINT_NOT_FOUND)。统一静态链接对所有用例都无害。
        if(MINGW)
            target_link_options(${target} PRIVATE -static)
        endif()
    elseif(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        # MSVC 的 <format> 需要 C++20 及较新的工具集，低标准只编译核心测试
        if(std LESS 20)
            target_compile_options(${target} PRIVATE /W3)
        endif()
    endif()
    add_test(NAME ${target} COMMAND ${target})
endfunction()

foreach(std IN LISTS BIGTYPE_ALL_STANDARDS)
    foreach(src IN LISTS BIGTYPE_TEST_SOURCES)
        get_filename_component(stem "${src}" NAME_WE)
        foreach(level 0 2)
            bigtype_make_test("${stem}" "${src}" ${std} ${level})
        endforeach()
    endforeach()
endforeach()

# Windows 专有：先包含 <windows.h>（带入 min/max 宏）再包含 bigtype.h
if(WIN32)
    foreach(level 0 2)
        bigtype_make_test("portability_windows" "portability_windows.cpp" 11 ${level})
        bigtype_make_test("portability_windows" "portability_windows.cpp" 17 ${level})
        bigtype_make_test("portability_windows" "portability_windows.cpp" 20 ${level})
    endforeach()
endif()

# 宏开关：关闭 iostream / 短别名
foreach(std IN LISTS BIGTYPE_ALL_STANDARDS)
    set(t "macro-off-ios-cxx${std}")
    add_executable(${t} "${CMAKE_CURRENT_SOURCE_DIR}/macro_modes.cpp")
    target_link_libraries(${t} PRIVATE bigtype)
    target_compile_definitions(${t} PRIVATE BIGTYPE_NO_IOSTREAM)
    set_target_properties(${t} PROPERTIES CXX_STANDARD ${std} CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    add_test(NAME ${t} COMMAND ${t})
endforeach()
