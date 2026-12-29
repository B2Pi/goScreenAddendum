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

#include "TrayPageIcons.hpp"

#include "GoScreenProcess.hpp"
#include "LegacyGoScreenTray.hpp"

#include <shellapi.h>

#include <vector>

namespace {

constexpr UINT kTrayCallback = WM_APP + 1;
constexpr UINT kTrayCreateMsg = WM_APP + 2;
constexpr UINT kRemoteRestartMsg = WM_APP + 3;
constexpr UINT kRemoteExitMsg = WM_APP + 4;
constexpr UINT_PTR kRestartCommand = 1;
constexpr UINT_PTR kExitCommand = 2;
constexpr UINT_PTR kWaitTimerId = 1;
constexpr UINT kWaitTimerMs = 1000;
constexpr UINT kWaitingIconId = 0;

// Stable per-page identity for Shell_NotifyIcon. Explorer keys IsPromoted and
// tray order on guidItem when NIF_GUID is set; HWND+uID alone creates a new
// settings entry every process restart, so promote toggles stop working.
// Page 0 is the waiting-for-goScreen placeholder icon.
GUID GuidForPage(int page) {
  GUID g{};
  g.Data1 = 0x8F3E2A1Bu;
  g.Data2 = 0x6C4D;
  g.Data3 = 0x4E9F;
  g.Data4[0] = 0xB2;
  g.Data4[1] = 0xA7;
  g.Data4[2] = 0x91;
  g.Data4[3] = 0xD0;
  g.Data4[4] = 0x5C;
  g.Data4[5] = 0x3E;
  g.Data4[6] = static_cast<unsigned char>((page >> 8) & 0xFF);
  g.Data4[7] = static_cast<unsigned char>(page & 0xFF);
  return g;
}

}  // namespace

bool TrayPageIcons::RegisterClass(HINSTANCE instance) {
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = &TrayPageIcons::WndProc;
  wc.hInstance = instance;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.lpszClassName = kWindowClassName;
  return RegisterClassExW(&wc) != 0;
}

HWND TrayPageIcons::FindHostWindow() {
  return FindWindowW(kWindowClassName, nullptr);
}

bool TrayPageIcons::RequestExit() {
  HWND hwnd = FindHostWindow();
  if (!hwnd) {
    return false;
  }
  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  HANDLE process = nullptr;
  if (pid != 0) {
    process = OpenProcess(SYNCHRONIZE, FALSE, pid);
  }
  PostMessageW(hwnd, kRemoteExitMsg, 0, 0);
  if (process) {
    WaitForSingleObject(process, 5000);
    CloseHandle(process);
  } else {
    // Window gone or access denied: brief settle time for tray cleanup.
    Sleep(200);
  }
  return true;
}

bool TrayPageIcons::RequestRestart() {
  HWND hwnd = FindHostWindow();
  if (!hwnd) {
    return false;
  }
  return PostMessageW(hwnd, kRemoteRestartMsg, 0, 0) != FALSE;
}

void TrayPageIcons::ClearIcons() {
  for (HICON icon : icons_) {
    if (icon) {
      DestroyIcon(icon);
    }
  }
  icons_.clear();
  if (waitingIcon_) {
    DestroyIcon(waitingIcon_);
    waitingIcon_ = nullptr;
  }
}

TrayPageIcons::~TrayPageIcons() {
  StopWaitTimer();
  RemoveAllIcons();
  if (hwnd_) {
    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
  }
  ClearIcons();
  Appearance::Release(style_);
}

bool TrayPageIcons::CreateHostWindow(HINSTANCE instance) {
  instance_ = instance;
  taskbarCreatedMsg_ = RegisterWindowMessageW(L"TaskbarCreated");

  hwnd_ = CreateWindowExW(
      WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kWindowClassName, L"goScreen Addendum",
      WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance, this);
  if (!hwnd_) {
    return false;
  }
  SetWindowPos(hwnd_, nullptr, -32000, -32000, 0, 0,
               SWP_NOZORDER | SWP_NOACTIVATE | SWP_HIDEWINDOW);
  return true;
}

bool TrayPageIcons::Create(HINSTANCE instance,
                           const GoScreenConfig::Config& config,
                           Appearance::Style style,
                           const GoScreenProcess::Instance& goScreen) {
  waiting_ = false;
  config_ = config;
  style_ = style;
  style.font = nullptr;
  goScreen_ = goScreen;
  icons_.assign(static_cast<size_t>(config_.pageCount) + 1, nullptr);

  if (!CreateHostWindow(instance)) {
    return false;
  }
  PostMessageW(hwnd_, kTrayCreateMsg, 0, 0);
  return true;
}

bool TrayPageIcons::CreateWaiting(HINSTANCE instance) {
  waiting_ = true;
  config_ = {};
  goScreen_ = {};
  selectedPage_ = 0;
  icons_.clear();

  if (!CreateHostWindow(instance)) {
    return false;
  }
  PostMessageW(hwnd_, kTrayCreateMsg, 0, 0);
  return true;
}

void TrayPageIcons::StartWaitTimer() {
  if (!hwnd_ || waitTimer_) {
    return;
  }
  if (SetTimer(hwnd_, kWaitTimerId, kWaitTimerMs, nullptr) != 0) {
    waitTimer_ = true;
  }
}

void TrayPageIcons::StopWaitTimer() {
  if (hwnd_ && waitTimer_) {
    KillTimer(hwnd_, kWaitTimerId);
  }
  waitTimer_ = false;
}

LRESULT CALLBACK TrayPageIcons::WndProc(HWND hwnd, UINT msg, WPARAM wParam,
                                        LPARAM lParam) {
  TrayPageIcons* self = nullptr;
  if (msg == WM_NCCREATE) {
    auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
    self = static_cast<TrayPageIcons*>(cs->lpCreateParams);
    self->hwnd_ = hwnd;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  } else {
    self = reinterpret_cast<TrayPageIcons*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }

  if (self) {
    return self->HandleMessage(msg, wParam, lParam);
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT TrayPageIcons::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
  if (taskbarCreatedMsg_ != 0 && msg == taskbarCreatedMsg_) {
    if (waiting_) {
      ShowWaitingIcon();
    } else {
      RecreateAllIcons();
    }
    return 0;
  }

  switch (msg) {
    case kTrayCreateMsg:
      if (waiting_) {
        if (!ShowWaitingIcon()) {
          MessageBoxW(nullptr,
                      L"Failed to create system tray icon.\n"
                      L"If the icon is missing, check the notification "
                      L"overflow (^).",
                      L"goScreen Addendum", MB_OK | MB_ICONERROR);
          DestroyWindow(hwnd_);
          return 0;
        }
        StartWaitTimer();
      } else if (!RecreateAllIcons()) {
        MessageBoxW(nullptr,
                    L"Failed to create system tray page icons.\n"
                    L"If icons are missing, check the notification overflow (^).",
                    L"goScreen Addendum", MB_OK | MB_ICONERROR);
        DestroyWindow(hwnd_);
      }
      return 0;
    case WM_TIMER:
      if (wParam == kWaitTimerId && waiting_) {
        RestartFromGoScreen();
      }
      return 0;
    case kTrayCallback:
      OnTrayNotify(wParam, lParam);
      return 0;
    case kRemoteRestartMsg:
    case WM_COMMAND:
      if (msg == kRemoteRestartMsg || LOWORD(wParam) == kRestartCommand) {
        if (!RestartFromGoScreen()) {
          MessageBoxW(hwnd_,
                      L"Could not read goScreen page count from its active "
                      L"configuration.",
                      L"goScreen Addendum", MB_OK | MB_ICONERROR);
        }
      } else if (LOWORD(wParam) == kExitCommand) {
        DestroyWindow(hwnd_);
      }
      return 0;
    case kRemoteExitMsg:
      DestroyWindow(hwnd_);
      return 0;
    case WM_DESTROY:
      StopWaitTimer();
      RemoveAllIcons();
      hwnd_ = nullptr;
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(hwnd_, msg, wParam, lParam);
  }
}

bool TrayPageIcons::EnterWaitingMode() {
  if (waiting_ && waitingIcon_) {
    StartWaitTimer();
    return true;
  }

  StopWaitTimer();
  RemoveAllIcons();
  ClearIcons();
  Appearance::Release(style_);
  style_ = {};
  goScreen_ = {};
  config_ = {};
  selectedPage_ = 0;
  waiting_ = true;

  if (!ShowWaitingIcon()) {
    return false;
  }
  StartWaitTimer();
  return true;
}

bool TrayPageIcons::ApplyGoScreen(const GoScreenProcess::Instance& instance,
                                  const GoScreenConfig::Config& config) {
  StopWaitTimer();
  RemoveAllIcons();
  ClearIcons();
  Appearance::Release(style_);

  waiting_ = false;
  goScreen_ = instance;
  config_ = config;
  style_ = Appearance::FromConfig(config_);
  selectedPage_ = 0;
  icons_.assign(static_cast<size_t>(config_.pageCount) + 1, nullptr);
  return RecreateAllIcons();
}

bool TrayPageIcons::RestartFromGoScreen() {
  const auto instance = GoScreenProcess::FindInstance();
  if (instance.exePath.empty()) {
    return EnterWaitingMode();
  }
  GoScreenConfig::Config config;
  if (!GoScreenConfig::LoadForInstance(instance, config)) {
    return false;
  }
  return ApplyGoScreen(instance, config);
}

bool TrayPageIcons::RecreateAllIcons() {
  RemoveAllIcons();
  LegacyGoScreenTray::PurgeLegacyPageButtons();
  LegacyGoScreenTray::PurgeOrphanAddendumIcons();

  for (int page = 1; page <= config_.pageCount; ++page) {
    if (!AddIcon(page, selectedPage_ == page)) {
      return false;
    }
  }
  return true;
}

bool TrayPageIcons::FillWaitingNotifyIcon(NOTIFYICONDATAW& nid) {
  HICON newIcon = CreateWaitingIconImage();
  if (!newIcon) {
    return false;
  }
  if (waitingIcon_) {
    DestroyIcon(waitingIcon_);
  }
  waitingIcon_ = newIcon;

  nid = {};
  nid.cbSize = sizeof(nid);
  nid.hWnd = hwnd_;
  nid.uID = kWaitingIconId;
  nid.guidItem = GuidForPage(0);
  nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP | NIF_GUID;
  nid.uCallbackMessage = kTrayCallback;
  nid.hIcon = newIcon;
  lstrcpynW(nid.szTip, L"goScreen Addendum — waiting for goScreen",
            static_cast<int>(sizeof(nid.szTip) / sizeof(nid.szTip[0])));
  return true;
}

bool TrayPageIcons::ShowWaitingIcon() {
  NOTIFYICONDATAW nid{};
  if (!FillWaitingNotifyIcon(nid)) {
    return false;
  }
  if (!Shell_NotifyIconW(NIM_ADD, &nid)) {
    // Already present (e.g. TaskbarCreated): update instead.
    if (!Shell_NotifyIconW(NIM_MODIFY, &nid)) {
      Sleep(50);
      if (!Shell_NotifyIconW(NIM_ADD, &nid)) {
        return false;
      }
    }
  }
  return true;
}

bool TrayPageIcons::FillNotifyIcon(NOTIFYICONDATAW& nid, int page,
                                   bool selected) {
  if (page < 1 || page > config_.pageCount) {
    return false;
  }

  HICON newIcon = CreatePageIcon(page, selected);
  if (!newIcon) {
    return false;
  }

  if (icons_[static_cast<size_t>(page)]) {
    DestroyIcon(icons_[static_cast<size_t>(page)]);
  }
  icons_[static_cast<size_t>(page)] = newIcon;

  nid = {};
  nid.cbSize = sizeof(nid);
  nid.hWnd = hwnd_;
  nid.uID = static_cast<UINT>(page);
  nid.guidItem = GuidForPage(page);
  nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP | NIF_GUID;
  nid.uCallbackMessage = kTrayCallback;
  nid.hIcon = newIcon;
  wsprintfW(nid.szTip, L"goScreen page %d", page);
  return true;
}

bool TrayPageIcons::AddIcon(int page, bool selected) {
  NOTIFYICONDATAW nid{};
  if (!FillNotifyIcon(nid, page, selected)) {
    return false;
  }
  if (!Shell_NotifyIconW(NIM_ADD, &nid)) {
    Sleep(50);
    if (!Shell_NotifyIconW(NIM_ADD, &nid)) {
      return false;
    }
  }
  return true;
}

bool TrayPageIcons::UpdateIcon(int page, bool selected) {
  NOTIFYICONDATAW nid{};
  if (!FillNotifyIcon(nid, page, selected)) {
    return false;
  }
  return Shell_NotifyIconW(NIM_MODIFY, &nid) == TRUE;
}

void TrayPageIcons::RemoveAllIcons() {
  if (!hwnd_) {
    return;
  }
  {
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = kWaitingIconId;
    nid.guidItem = GuidForPage(0);
    nid.uFlags = NIF_GUID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
  }
  for (int page = 1; page <= config_.pageCount; ++page) {
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = static_cast<UINT>(page);
    nid.guidItem = GuidForPage(page);
    nid.uFlags = NIF_GUID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
  }
}

HICON TrayPageIcons::CreateWaitingIconImage() const {
  const int cx = GetSystemMetrics(SM_CXSMICON);
  const int cy = GetSystemMetrics(SM_CYSMICON);

  BITMAPINFO bmi{};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = cx;
  bmi.bmiHeader.biHeight = -cy;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;

  void* bits = nullptr;
  HDC screen = GetDC(nullptr);
  HDC mem = CreateCompatibleDC(screen);
  HBITMAP dib =
      CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
  if (!dib || !bits) {
    if (dib) {
      DeleteObject(dib);
    }
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return nullptr;
  }

  HGDIOBJ oldBmp = SelectObject(mem, dib);
  RECT rc{0, 0, cx, cy};
  HBRUSH brush = CreateSolidBrush(RGB(0xC0, 0xC0, 0xC0));
  FillRect(mem, &rc, brush);
  DeleteObject(brush);
  DrawEdge(mem, &rc, EDGE_RAISED, BF_RECT);

  SetBkMode(mem, TRANSPARENT);
  SetTextColor(mem, RGB(0x80, 0x80, 0x80));
  DrawTextW(mem, L"…", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

  auto* pixels = static_cast<UINT32*>(bits);
  const size_t count = static_cast<size_t>(cx) * static_cast<size_t>(cy);
  for (size_t i = 0; i < count; ++i) {
    pixels[i] |= 0xFF000000u;
  }

  ICONINFO ii{};
  ii.fIcon = TRUE;
  ii.hbmMask = CreateBitmap(cx, cy, 1, 1, nullptr);
  ii.hbmColor = dib;
  HICON icon = CreateIconIndirect(&ii);
  if (ii.hbmMask) {
    DeleteObject(ii.hbmMask);
  }

  SelectObject(mem, oldBmp);
  DeleteObject(dib);
  DeleteDC(mem);
  ReleaseDC(nullptr, screen);
  return icon;
}

HICON TrayPageIcons::CreatePageIcon(int page, bool selected) const {
  const int cx = GetSystemMetrics(SM_CXSMICON);
  const int cy = GetSystemMetrics(SM_CYSMICON);

  BITMAPINFO bmi{};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = cx;
  bmi.bmiHeader.biHeight = -cy;  // top-down
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;

  void* bits = nullptr;
  HDC screen = GetDC(nullptr);
  HDC mem = CreateCompatibleDC(screen);
  HBITMAP dib =
      CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
  if (!dib || !bits) {
    if (dib) {
      DeleteObject(dib);
    }
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return nullptr;
  }

  HGDIOBJ oldBmp = SelectObject(mem, dib);
  RECT rc{0, 0, cx, cy};
  const COLORREF fill = selected ? style_.faceActive : style_.face;
  HBRUSH brush = CreateSolidBrush(fill);
  FillRect(mem, &rc, brush);
  DeleteObject(brush);

  DrawEdge(mem, &rc, selected ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT);

  wchar_t label[16];
  wsprintfW(label, L"%d", page);
  HFONT oldFont =
      style_.font ? static_cast<HFONT>(SelectObject(mem, style_.font)) : nullptr;
  SetBkMode(mem, TRANSPARENT);
  SetTextColor(mem, style_.text);
  DrawTextW(mem, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
  if (oldFont) {
    SelectObject(mem, oldFont);
  }

  auto* pixels = static_cast<UINT32*>(bits);
  const size_t count = static_cast<size_t>(cx) * static_cast<size_t>(cy);
  for (size_t i = 0; i < count; ++i) {
    pixels[i] |= 0xFF000000u;
  }

  ICONINFO ii{};
  ii.fIcon = TRUE;
  ii.hbmMask = CreateBitmap(cx, cy, 1, 1, nullptr);
  ii.hbmColor = dib;
  HICON icon = CreateIconIndirect(&ii);
  if (ii.hbmMask) {
    DeleteObject(ii.hbmMask);
  }

  SelectObject(mem, oldBmp);
  DeleteObject(dib);
  DeleteDC(mem);
  ReleaseDC(nullptr, screen);
  return icon;
}

void TrayPageIcons::OnTrayNotify(WPARAM id, LPARAM mouseMsg) {
  UINT page = static_cast<UINT>(id);
  UINT msg = static_cast<UINT>(mouseMsg);

  if (msg > 0xFFFF) {
    page = HIWORD(mouseMsg);
    msg = LOWORD(mouseMsg);
  }

  if (waiting_) {
    if (page != kWaitingIconId) {
      return;
    }
    if (msg == WM_LBUTTONUP || msg == NIN_SELECT || msg == NIN_KEYSELECT) {
      if (!RestartFromGoScreen()) {
        MessageBoxW(hwnd_,
                    L"Could not read goScreen page count from its active "
                    L"configuration.",
                    L"goScreen Addendum", MB_OK | MB_ICONERROR);
      }
      return;
    }
    if (msg == WM_RBUTTONUP || msg == WM_CONTEXTMENU) {
      ShowContextMenu();
    }
    return;
  }

  if (page < 1 || static_cast<int>(page) > config_.pageCount) {
    return;
  }

  if (msg == WM_LBUTTONUP || msg == NIN_SELECT || msg == NIN_KEYSELECT) {
    const int pageNum = static_cast<int>(page);
    if (GoScreenProcess::SwitchToPage(goScreen_, pageNum)) {
      const int previous = selectedPage_;
      selectedPage_ = pageNum;
      if (previous >= 1 && previous != pageNum) {
        UpdateIcon(previous, false);
      }
      UpdateIcon(pageNum, true);
    }
    return;
  }

  if (msg == WM_RBUTTONUP || msg == WM_CONTEXTMENU) {
    ShowContextMenu();
  }
}

void TrayPageIcons::ShowContextMenu() {
  POINT pt{};
  GetCursorPos(&pt);
  HMENU menu = CreatePopupMenu();
  AppendMenuW(menu, MF_STRING, kRestartCommand, L"Restart goScreen Addendum");
  AppendMenuW(menu, MF_STRING, kExitCommand, L"Exit goScreen Addendum");
  SetForegroundWindow(hwnd_);
  TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd_, nullptr);
  DestroyMenu(menu);
  PostMessageW(hwnd_, WM_NULL, 0, 0);
}
