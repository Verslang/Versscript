cmake_minimum_required(VERSION 3.16)
project(Versscript VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Platform detection
if(WIN32)
    add_definitions(-DVERSSCRIPT_WINDOWS)
    set(PLATFORM_LIBS ws2_32 bcrypt psapi)
elseif(APPLE)
    add_definitions(-DVERSSCRIPT_MACOS)
    set(PLATFORM_LIBS pthread dl)
else()
    add_definitions(-DVERSSCRIPT_LINUX)
    set(PLATFORM_LIBS pthread dl)
endif()

# Find optional dependencies
find_package(Threads REQUIRED)

# Source files
set(VERSSCRIPT_SOURCES
    src/main.cpp
    src/lexer/token.h
    src/lexer/lexer.h
    src/lexer/lexer.cpp
    src/parser/ast.h
    src/parser/parser.h
    src/parser/parser.cpp
    src/runtime/value.h
    src/runtime/value.cpp
    src/runtime/environment.h
    src/runtime/environment.cpp
    src/runtime/runtime.h
    src/runtime/runtime.cpp
    src/builtins/builtins.h
    src/builtins/builtins.cpp
    src/modules/module_loader.h
    src/modules/module_loader.cpp
    src/modules/extended_modules.cpp
    src/memory/memory_manager.h
    src/memory/memory_manager.cpp
    src/permissions/permissions.h
    src/permissions/permissions.cpp
    src/security/sandbox.h
    src/security/sandbox.cpp
    src/instances/instance_manager.h
    src/instances/instance_manager.cpp
    src/compiler/compiler.h
    src/compiler/compiler.cpp
    src/debugger/debugger.h
    src/debugger/debugger.cpp
    src/runtime/diagnostics.cpp
)

# Main executable
add_executable(verss ${VERSSCRIPT_SOURCES})
target_include_directories(verss PRIVATE src)
target_link_libraries(verss PRIVATE Threads::Threads ${PLATFORM_LIBS})
if(MSVC)
    target_link_options(verss PRIVATE /STACK:67108864)
else()
    target_link_options(verss PRIVATE -Wl,-z,stacksize=67108864)
endif()

# Install
install(TARGETS verss DESTINATION bin)
install(DIRECTORY src/vsnativemodules/ DESTINATION bin/vsnativemodules)
install(DIRECTORY examples/ DESTINATION share/versscript/examples)
install(DIRECTORY docs/ DESTINATION share/versscript/docs)

# Copy native modules next to executable for dev builds
add_custom_command(TARGET verss POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/src/vsnativemodules"
    "$<TARGET_FILE_DIR:verss>/vsnativemodules"
)

# CPack installer
set(CPACK_PACKAGE_NAME "Versscript")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION "The Versscript Programming Language")
set(CPACK_PACKAGE_VENDOR "Versscript")
if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
endif()
include(CPack)
