// Copyright (c) 2026 Brent B. Powers
// SPDX-FileCopyrightText: 2026 Brent B. Powers
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Licensed under the PolyForm Noncommercial License 1.0.0.
// See LICENSE and NOTICE in the project root.
//
// Independent companion for goScreen. goScreen is Copyright (c) 1998-2026
// Andrei Gourianov. This file contains no goScreen source and was not
// produced by reverse engineering goScreen.

#include "App.hpp"

#include "GoScreenProcess.hpp"

App::App(HINSTANCE instance) : instance_(instance) {}

App::~App() { Appearance::Release(style_); }

bool App::Initialize() {
  if (!GoScreenConfig::Load(config_)) {
    MessageBoxW(nullptr,
                L"Could not read goScreen page count from the registry.\n"
                L"Expected HKCU\\Software\\Andrew Guryanov\\goScreen\\Main\\"
                L"NumScreens.",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }

  goScreenExe_ = GoScreenProcess::FindExecutablePath();
  if (goScreenExe_.empty()) {
    MessageBoxW(nullptr,
                L"goScreen is not running.\n"
                L"Start goScreen, then run goScreen Addendum again.",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }

  style_ = Appearance::FromConfig(config_);

  if (!TrayPageIcons::RegisterClass(instance_)) {
    MessageBoxW(nullptr, L"Failed to register window class.",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }

  if (!tray_.Create(instance_, config_, style_, goScreenExe_)) {
    MessageBoxW(nullptr,
                L"Failed to create system tray page icons.\n"
                L"If icons are missing, check the notification overflow (^).",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }

  return true;
}

int App::Run() {
  MSG msg{};
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return static_cast<int>(msg.wParam);
}
