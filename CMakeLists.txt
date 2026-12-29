# Copyright (c) 2026 Brent B. Powers
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# See LICENSE and NOTICE for license terms, goScreen attribution, and the
# no-reverse-engineering statement.

cmake_minimum_required(VERSION 3.20)
project(GoScreenAddendum VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Console subsystem: -v prints cleanly (shell waits). Normal start spawns a
# detached --tray-worker child and exits so the shell returns immediately.
add_executable(GoScreenAddendum
  src/main.cpp
  src/App.cpp
  src/TrayPageIcons.cpp
  src/LegacyGoScreenTray.cpp
  src/GoScreenConfig.cpp
  src/GoScreenProcess.cpp
  src/Appearance.cpp
)

target_include_directories(GoScreenAddendum PRIVATE src)

target_compile_definitions(GoScreenAddendum PRIVATE
  UNICODE
  _UNICODE
  WIN32_LEAN_AND_MEAN
  NOMINMAX
)

if(MSVC)
  target_compile_options(GoScreenAddendum PRIVATE /W4 /permissive- /utf-8)
endif()

target_link_libraries(GoScreenAddendum PRIVATE
  user32
  gdi32
  shell32
  advapi32
  ntdll
)
