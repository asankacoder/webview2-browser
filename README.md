# WebView2 Simple Browser

A simple web browser built with Microsoft WebView2 and C++.

## Features

- Navigation bar with URL input
- Back, Forward, and Refresh buttons
- Modern Edge-based rendering engine (WebView2)
- Clean and simple user interface

## Prerequisites

- Windows 10/11
- CMake 3.28 or higher
- Visual Studio 2022 or Clang compiler
- vcpkg package manager
- WebView2 Runtime (usually pre-installed on Windows 10/11)

## Building the Project

### 1. Install Dependencies with vcpkg

First, make sure you have vcpkg installed and set up. Then install the required dependencies:

```bash
vcpkg install wil webview2
```

Or use the vcpkg.json manifest mode (recommended):

```bash
vcpkg integrate install
```

### 2. Configure CMake

The project uses CMakePresets.json for configuration. Choose one of the available presets:

**Using MSVC (Debug):**
```bash
cmake --preset x64-debug-msvc
```

**Using MSVC (Release):**
```bash
cmake --preset x64-release-msvc
```

**Using Clang (Debug):**
```bash
cmake --preset x64-debug-clang
```

**Using Clang (Release):**
```bash
cmake --preset x64-release-clang
```

### 3. Build

```bash
cmake --build --preset x64-debug-msvc
```

Replace `x64-debug-msvc` with your chosen preset.

### 4. Run

The executable will be in your build directory:

```bash
.\build\yahoo\x64-debug-msvc\webview2_browser.exe
```

## Project Structure

```
.
├── CMakeLists.txt          # CMake build configuration
├── CMakePresets.json       # CMake presets for different compilers
├── vcpkg.json             # vcpkg dependencies manifest
└── src/
    ├── main.cpp           # Application entry point
    ├── Browser.h          # Browser class header
    └── Browser.cpp        # Browser implementation
```

## Usage

1. Launch the application
2. Enter a URL in the address bar and click "Go" or press Enter
3. Use the Back, Forward, and Refresh buttons to navigate
4. The browser will automatically add "https://" to URLs without a protocol

## Architecture

The browser uses:
- **WebView2**: Microsoft Edge-based web control
- **WIL (Windows Implementation Libraries)**: Smart pointers for COM objects
- **Win32 API**: Native Windows GUI

The `Browser` class encapsulates:
- Window creation and management
- WebView2 initialization and event handling
- Navigation controls (back, forward, refresh)
- URL address bar

## Notes

- The WebView2 Runtime must be installed on the system. It's included by default in Windows 11 and recent Windows 10 updates.
- If the WebView2 Runtime is not installed, download it from: https://developer.microsoft.com/microsoft-edge/webview2/
