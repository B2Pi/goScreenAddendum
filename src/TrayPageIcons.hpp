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
#include "GoScreenProcess.hpp"

#include <windows.h>
#include <shellapi.h>

#include <string>
#include <vector>

// One Shell_NotifyIcon per goScreen page in the notification area.
// Tray order and visibility (IsPromoted) are left to the user / Explorer.
class TrayPageIcons {
 public:
  // Unique window class for the hidden tray host (also used by -x / -r).
  static constexpr wchar_t kWindowClassName[] = L"GoScreenAddendum.TrayHost";

  static bool RegisterClass(HINSTANCE instance);

  // HWND of the running tray host, or nullptr if addendum is not up.
  static HWND FindHostWindow();

  // Ask the running instance to exit (same as tray Exit). Waits briefly for
  // the process to leave. Returns false if no host was found.
  static bool RequestExit();

  // Ask the running instance to reload from goScreen (same as tray Restart).
  // Returns false if no host was found.
  static bool RequestRestart();

  TrayPageIcons() = default;
  ~TrayPageIcons();

  TrayPageIcons(const TrayPageIcons&) = delete;
  TrayPageIcons& operator=(const TrayPageIcons&) = delete;

  // Takes ownership of style.font. Shows page icons immediately.
  bool Create(HINSTANCE instance, const GoScreenConfig::Config& config,
              Appearance::Style style,
              const GoScreenProcess::Instance& goScreen);

  // goScreen is not running yet: one greyed tray icon, poll until it appears
  // (startup race when both are set to run at logon).
  bool CreateWaiting(HINSTANCE instance);

  // Reload page count / appearance from the running goScreen instance and
  // rebuild tray icons (tray Restart / -r). If goScreen is missing, enter or
  // stay in waiting mode. Returns false only when goScreen is up but its
  // configuration cannot be read.
  bool RestartFromGoScreen();

  HWND Hwnd() const { return hwnd_; }
  bool IsWaiting() const { return waiting_; }

 private:
  static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam,
                                  LPARAM lParam);
  LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

  bool CreateHostWindow(HINSTANCE instance);
  bool EnterWaitingMode();
  bool ApplyGoScreen(const GoScreenProcess::Instance& instance,
                     const GoScreenConfig::Config& config);
  void StartWaitTimer();
  void StopWaitTimer();

  bool AddIcon(int page /*1-based*/, bool selected);
  bool UpdateIcon(int page /*1-based*/, bool selected);
  bool RecreateAllIcons();
  bool ShowWaitingIcon();
  void RemoveAllIcons();
  HICON CreatePageIcon(int page, bool selected) const;
  HICON CreateWaitingIconImage() const;
  void OnTrayNotify(WPARAM id, LPARAM mouseMsg);
  void ShowContextMenu();
  bool FillNotifyIcon(NOTIFYICONDATAW& nid, int page, bool selected);
  bool FillWaitingNotifyIcon(NOTIFYICONDATAW& nid);
  void ClearIcons();

  HWND hwnd_ = nullptr;
  HINSTANCE instance_ = nullptr;
  GoScreenConfig::Config config_{};
  Appearance::Style style_{};
  GoScreenProcess::Instance goScreen_{};
  int selectedPage_ = 0;  // 1-based; 0 = none highlighted
  UINT taskbarCreatedMsg_ = 0;
  std::vector<HICON> icons_;  // index 0 unused; icons_[page]
  bool waiting_ = false;
  HICON waitingIcon_ = nullptr;
  bool waitTimer_ = false;
};
