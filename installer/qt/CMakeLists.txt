# Qt 6 installer. Usually built by ../build-installer.bat --style qt.
#   cmake -S . -B build -DPRODUCT=verslang -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
#   cmake --build build --config Release
cmake_minimum_required(VERSION 3.21)
project(VersSetupQt LANGUAGES CXX)

set(PRODUCT "verslang" CACHE STRING "Which installer to build: verslang or versscript")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(setup WIN32 main.cpp)
target_link_libraries(setup PRIVATE Qt6::Widgets)
target_compile_definitions(setup PRIVATE UNICODE _UNICODE NOMINMAX)
if(MSVC)
    target_compile_options(setup PRIVATE /utf-8 /W3)
endif()

if(PRODUCT STREQUAL "verslang")
    target_compile_definitions(setup PRIVATE PRODUCT_VERSLANG)
    set_target_properties(setup PROPERTIES OUTPUT_NAME VerslangSetup)
else()
    set_target_properties(setup PROPERTIES OUTPUT_NAME VersscriptSetup)
endif()
