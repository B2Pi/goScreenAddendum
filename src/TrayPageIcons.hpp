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

#include <windows.h>
#include <shellapi.h>

#include <string>
#include <vector>

// One Shell_NotifyIcon per goScreen page in the notification area.
// Tray order and visibility (IsPromoted) are left to the user / Explorer.
class TrayPageIcons {
 public:
  static bool RegisterClass(HINSTANCE instance);

  TrayPageIcons() = default;
  ~TrayPageIcons();

  TrayPageIcons(const TrayPageIcons&) = delete;
  TrayPageIcons& operator=(const TrayPageIcons&) = delete;

  bool Create(HINSTANCE instance, const GoScreenConfig::Config& config,
              const Appearance::Style& style, const std::wstring& goScreenExe);

  HWND Hwnd() const { return hwnd_; }

 private:
  static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam,
                                  LPARAM lParam);
  LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

  bool AddIcon(int page /*1-based*/, bool selected);
  bool UpdateIcon(int page /*1-based*/, bool selected);
  bool RecreateAllIcons();
  void RemoveAllIcons();
  HICON CreatePageIcon(int page, bool selected) const;
  void OnTrayNotify(WPARAM id, LPARAM mouseMsg);
  void ShowExitMenu();
  bool FillNotifyIcon(NOTIFYICONDATAW& nid, int page, bool selected);

  HWND hwnd_ = nullptr;
  HINSTANCE instance_ = nullptr;
  GoScreenConfig::Config config_{};
  Appearance::Style style_{};
  std::wstring goScreenExe_;
  int selectedPage_ = 0;  // 1-based; 0 = none highlighted
  UINT taskbarCreatedMsg_ = 0;
  std::vector<HICON> icons_;  // index 0 unused; icons_[page]
};
