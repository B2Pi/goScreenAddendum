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

constexpr wchar_t kClassName[] = L"GoScreenAddendum.TrayHost";
constexpr UINT kTrayCallback = WM_APP + 1;
constexpr UINT kTrayCreateMsg = WM_APP + 2;
constexpr UINT_PTR kExitCommand = 1;

}  // namespace

bool TrayPageIcons::RegisterClass(HINSTANCE instance) {
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = &TrayPageIcons::WndProc;
  wc.hInstance = instance;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.lpszClassName = kClassName;
  return RegisterClassExW(&wc) != 0;
}

TrayPageIcons::~TrayPageIcons() {
  RemoveAllIcons();
  if (hwnd_) {
    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
  }
  for (HICON icon : icons_) {
    if (icon) {
      DestroyIcon(icon);
    }
  }
  icons_.clear();
}

bool TrayPageIcons::Create(HINSTANCE instance,
                           const GoScreenConfig::Config& config,
                           const Appearance::Style& style,
                           const std::wstring& goScreenExe) {
  instance_ = instance;
  config_ = config;
  style_ = style;
  goScreenExe_ = goScreenExe;
  icons_.assign(static_cast<size_t>(config_.pageCount) + 1, nullptr);
  taskbarCreatedMsg_ = RegisterWindowMessageW(L"TaskbarCreated");

  // Hidden top-level window hosts tray callbacks (not HWND_MESSAGE).
  hwnd_ = CreateWindowExW(
      WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClassName, L"goScreen Addendum",
      WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance, this);
  if (!hwnd_) {
    return false;
  }
  SetWindowPos(hwnd_, nullptr, -32000, -32000, 0, 0,
               SWP_NOZORDER | SWP_NOACTIVATE | SWP_HIDEWINDOW);

  PostMessageW(hwnd_, kTrayCreateMsg, 0, 0);
  return true;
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
    RecreateAllIcons();
    return 0;
  }

  switch (msg) {
    case kTrayCreateMsg:
      if (!RecreateAllIcons()) {
        MessageBoxW(nullptr,
                    L"Failed to create system tray page icons.\n"
                    L"If icons are missing, check the notification overflow (^).",
                    L"goScreen Addendum", MB_OK | MB_ICONERROR);
        DestroyWindow(hwnd_);
      }
      return 0;
    case kTrayCallback:
      OnTrayNotify(wParam, lParam);
      return 0;
    case WM_COMMAND:
      if (LOWORD(wParam) == kExitCommand) {
        DestroyWindow(hwnd_);
      }
      return 0;
    case WM_DESTROY:
      RemoveAllIcons();
      hwnd_ = nullptr;
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(hwnd_, msg, wParam, lParam);
  }
}

bool TrayPageIcons::RecreateAllIcons() {
  RemoveAllIcons();
  LegacyGoScreenTray::PurgeLegacyPageButtons();

  for (int page = 1; page <= config_.pageCount; ++page) {
    if (!AddIcon(page, selectedPage_ == page)) {
      return false;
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
  nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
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
  for (int page = 1; page <= config_.pageCount; ++page) {
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = static_cast<UINT>(page);
    Shell_NotifyIconW(NIM_DELETE, &nid);
  }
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

  if (page < 1 || static_cast<int>(page) > config_.pageCount) {
    return;
  }

  if (msg == WM_LBUTTONUP || msg == NIN_SELECT || msg == NIN_KEYSELECT) {
    const int pageNum = static_cast<int>(page);
    if (GoScreenProcess::SwitchToPage(goScreenExe_, pageNum)) {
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
    ShowExitMenu();
  }
}

void TrayPageIcons::ShowExitMenu() {
  POINT pt{};
  GetCursorPos(&pt);
  HMENU menu = CreatePopupMenu();
  AppendMenuW(menu, MF_STRING, kExitCommand, L"Exit goScreen Addendum");
  SetForegroundWindow(hwnd_);
  TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd_, nullptr);
  DestroyMenu(menu);
  PostMessageW(hwnd_, WM_NULL, 0, 0);
}
