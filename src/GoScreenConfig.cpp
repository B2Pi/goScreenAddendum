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

#include "GoScreenConfig.hpp"

#include <windows.h>

#include <sstream>

namespace GoScreenConfig {
namespace {

constexpr wchar_t kRoot[] = L"Software\\Andrew Guryanov\\goScreen";

bool ReadString(HKEY key, const wchar_t* name, std::wstring& out) {
  DWORD type = 0;
  DWORD bytes = 0;
  if (RegQueryValueExW(key, name, nullptr, &type, nullptr, &bytes) !=
          ERROR_SUCCESS ||
      (type != REG_SZ && type != REG_EXPAND_SZ) || bytes < sizeof(wchar_t)) {
    return false;
  }
  std::wstring buffer(bytes / sizeof(wchar_t), L'\0');
  if (RegQueryValueExW(key, name, nullptr, &type,
                       reinterpret_cast<LPBYTE>(buffer.data()),
                       &bytes) != ERROR_SUCCESS) {
    return false;
  }
  if (!buffer.empty() && buffer.back() == L'\0') {
    buffer.pop_back();
  }
  out = std::move(buffer);
  return true;
}

bool ReadDword(HKEY key, const wchar_t* name, int& out) {
  DWORD type = 0;
  DWORD value = 0;
  DWORD bytes = sizeof(value);
  if (RegQueryValueExW(key, name, nullptr, &type,
                       reinterpret_cast<LPBYTE>(&value), &bytes) !=
          ERROR_SUCCESS ||
      type != REG_DWORD) {
    return false;
  }
  out = static_cast<int>(value);
  return true;
}

int PageCountFromLayout(const std::wstring& layout) {
  std::wstringstream ss(layout);
  int rows = 0;
  int cols = 0;
  if (!(ss >> rows >> cols) || rows <= 0 || cols <= 0) {
    return 0;
  }
  return rows * cols;
}

}  // namespace

bool Load(Config& out) {
  out = Config{};

  HKEY mainKey = nullptr;
  const std::wstring mainPath = std::wstring(kRoot) + L"\\Main";
  if (RegOpenKeyExW(HKEY_CURRENT_USER, mainPath.c_str(), 0, KEY_READ,
                    &mainKey) == ERROR_SUCCESS) {
    ReadDword(mainKey, L"NumScreens", out.pageCount);
    ReadString(mainKey, L"Font", out.fontRaw);
    ReadDword(mainKey, L"FontDpi", out.fontDpi);
    ReadString(mainKey, L"ButtonColors", out.buttonColorsRaw);
    ReadDword(mainKey, L"IconWidth", out.iconWidth);
    RegCloseKey(mainKey);
  }

  if (out.pageCount <= 0) {
    HKEY wndMapKey = nullptr;
    const std::wstring layoutPath = std::wstring(kRoot) + L"\\WndMap";
    if (RegOpenKeyExW(HKEY_CURRENT_USER, layoutPath.c_str(), 0, KEY_READ,
                      &wndMapKey) == ERROR_SUCCESS) {
      std::wstring layout;
      if (ReadString(wndMapKey, L"Layout", layout)) {
        out.pageCount = PageCountFromLayout(layout);
      }
      RegCloseKey(wndMapKey);
    }
  }

  return out.pageCount > 0;
}

}  // namespace GoScreenConfig
