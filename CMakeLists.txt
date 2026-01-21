cmake_minimum_required(VERSION 3.28)

# Set the C++ standard before the project declaration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(WebView2Browser
        VERSION 1.0.0
        LANGUAGES CXX
        DESCRIPTION "Simple WebView2 Browser Application")

# Generate compile_commands.json for language servers and tools
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Windows-specific settings
if(WIN32)
    add_definitions(-DUNICODE -D_UNICODE)
endif()

# Find WebView2 package
find_package(unofficial-webview2 CONFIG REQUIRED)

# Main executable - WebView2 Simple Browser
add_executable(webview2_browser WIN32
    src/main.cpp
    src/Browser.cpp
    src/Browser.h
)

# Link WebView2 and Windows libraries
target_link_libraries(webview2_browser
    PRIVATE
    unofficial::webview2::webview2
)

# Set target properties
set_target_properties(webview2_browser PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    WIN32_EXECUTABLE TRUE
)

# Copy WebView2Loader.dll to output directory after build
add_custom_command(TARGET webview2_browser POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/vcpkg/installed/x64-windows/$<IF:$<CONFIG:Debug>,debug/bin,bin>/WebView2Loader.dll"
        "$<TARGET_FILE_DIR:webview2_browser>/WebView2Loader.dll"
    COMMENT "Copying WebView2Loader.dll to output directory"
)

# Print build information
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")

# Copy compile_commands.json to source directory
if(EXISTS "${CMAKE_BINARY_DIR}/compile_commands.json")
    file(COPY "${CMAKE_BINARY_DIR}/compile_commands.json"
         DESTINATION "${CMAKE_SOURCE_DIR}")
    message(STATUS "compile_commands.json copied to source directory")
endif()
