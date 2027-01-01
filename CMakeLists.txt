cmake_minimum_required(VERSION 3.14)
project(bigtype VERSION 1.0.0 LANGUAGES CXX)

# ---------------------------------------------------------------------------
#  bigtype 是 header-only 库：只有一个接口目标，不做编译产物
# ---------------------------------------------------------------------------
add_library(bigtype INTERFACE)
add_library(bigtype::bigtype ALIAS bigtype)

target_include_directories(bigtype INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>)

# 最低要求 C++11
target_compile_features(bigtype INTERFACE cxx_std_11)

include(GNUInstallDirs)
install(FILES bigtype.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

option(BIGTYPE_BUILD_TESTS "Build bigtype self tests" ON)

if(BIGTYPE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
