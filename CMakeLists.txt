cmake_minimum_required(VERSION 3.31)

project(Avenger3D VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if (APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 20)
    set(CMAKE_XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME NO)
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake")

include(PinnedDependencies)

find_package(eacp REQUIRED)
eacp_default_setup()

find_package(EACPModels REQUIRED)
find_package(MakeASound REQUIRED)

option(AVENGER3D_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})

# Without this MSVC stores string literals in the machine's code page, which
# loses characters such as the arrows drawn on screens and labels.
if (MSVC)
    add_compile_options(/utf-8)
endif ()

add_subdirectory(Film)
add_subdirectory(App)

if (AVENGER3D_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif ()
