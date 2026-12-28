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

#pragma once

#include "Appearance.hpp"
#include "GoScreenConfig.hpp"
#include "TrayPageIcons.hpp"

#include <windows.h>

#include <string>

class App {
 public:
  explicit App(HINSTANCE instance);
  ~App();

  App(const App&) = delete;
  App& operator=(const App&) = delete;

  // Load config, find goScreen, create tray page icons. Returns false on failure.
  bool Initialize();
  int Run();

 private:
  HINSTANCE instance_ = nullptr;
  GoScreenConfig::Config config_{};
  Appearance::Style style_{};
  std::wstring goScreenExe_;
  TrayPageIcons tray_;
};
