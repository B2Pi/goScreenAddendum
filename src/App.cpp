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

#include "Appearance.hpp"
#include "GoScreenConfig.hpp"
#include "GoScreenProcess.hpp"

#include <string>

namespace {

constexpr wchar_t kMutexName[] = L"Local\\GoScreenAddendum.SingleInstance";

}  // namespace

App::App(HINSTANCE instance) : instance_(instance) {}

App::~App() {
  if (singleInstanceMutex_) {
    CloseHandle(singleInstanceMutex_);
    singleInstanceMutex_ = nullptr;
  }
}

bool App::Initialize() {
  singleInstanceMutex_ = CreateMutexW(nullptr, TRUE, kMutexName);
  if (!singleInstanceMutex_) {
    MessageBoxW(nullptr, L"Failed to create single-instance lock.",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    MessageBoxW(nullptr, L"goScreen Addendum is already running.",
                L"goScreen Addendum", MB_OK | MB_ICONINFORMATION);
    CloseHandle(singleInstanceMutex_);
    singleInstanceMutex_ = nullptr;
    return false;
  }

  if (!TrayPageIcons::RegisterClass(instance_)) {
    MessageBoxW(nullptr, L"Failed to register window class.",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }

  const auto goScreen = GoScreenProcess::FindInstance();
  if (goScreen.exePath.empty()) {
    // Startup race: both may be set to run at logon. Wait with a greyed icon.
    if (!tray_.CreateWaiting(instance_)) {
      MessageBoxW(nullptr,
                  L"Failed to create system tray icon.\n"
                  L"If the icon is missing, check the notification overflow (^).",
                  L"goScreen Addendum", MB_OK | MB_ICONERROR);
      return false;
    }
    return true;
  }

  GoScreenConfig::Config config;
  if (!GoScreenConfig::LoadForInstance(goScreen, config)) {
    std::wstring detail =
        L"Could not read goScreen page count from its active configuration.\n";
    if (!goScreen.configFile.empty()) {
      detail += L"Config file: ";
      detail += goScreen.configFile;
    } else if (!goScreen.profile.empty()) {
      detail += L"Registry profile: ";
      detail += goScreen.profile;
    } else {
      detail +=
          L"Expected HKCU\\Software\\Andrew Guryanov\\goScreen\\Main\\"
          L"NumScreens.";
    }
    MessageBoxW(nullptr, detail.c_str(), L"goScreen Addendum",
                MB_OK | MB_ICONERROR);
    return false;
  }

  Appearance::Style style = Appearance::FromConfig(config);

  if (!tray_.Create(instance_, config, style, goScreen)) {
    Appearance::Release(style);
    MessageBoxW(nullptr,
                L"Failed to create system tray page icons.\n"
                L"If icons are missing, check the notification overflow (^).",
                L"goScreen Addendum", MB_OK | MB_ICONERROR);
    return false;
  }
  // tray_ now owns style.font
  style.font = nullptr;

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
