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

bool LoadFromRegistryRoot(const std::wstring& root, Config& out) {
  out = Config{};

  HKEY mainKey = nullptr;
  const std::wstring mainPath = root + L"\\Main";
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
    const std::wstring layoutPath = root + L"\\WndMap";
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

std::wstring ReadIniString(const std::wstring& path, const wchar_t* section,
                           const wchar_t* key) {
  wchar_t buffer[1024]{};
  const DWORD n = GetPrivateProfileStringW(section, key, L"", buffer, 1024,
                                           path.c_str());
  return std::wstring(buffer, n);
}

int ReadIniInt(const std::wstring& path, const wchar_t* section,
               const wchar_t* key, int defaultValue) {
  return static_cast<int>(
      GetPrivateProfileIntW(section, key, defaultValue, path.c_str()));
}

bool LoadFromIniFile(const std::wstring& path, Config& out) {
  out = Config{};
  if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
    return false;
  }

  out.pageCount = ReadIniInt(path, L"Main", L"NumScreens", 0);
  out.fontRaw = ReadIniString(path, L"Main", L"Font");
  out.fontDpi = ReadIniInt(path, L"Main", L"FontDpi", 96);
  out.buttonColorsRaw = ReadIniString(path, L"Main", L"ButtonColors");
  out.iconWidth = ReadIniInt(path, L"Main", L"IconWidth", 16);

  if (out.pageCount <= 0) {
    const std::wstring layout = ReadIniString(path, L"WndMap", L"Layout");
    out.pageCount = PageCountFromLayout(layout);
  }

  return out.pageCount > 0;
}

}  // namespace

bool LoadForInstance(const GoScreenProcess::Instance& instance, Config& out) {
  if (!instance.configFile.empty()) {
    if (LoadFromIniFile(instance.configFile, out)) {
      return true;
    }
  }

  std::wstring root = kRoot;
  if (!instance.profile.empty()) {
    // Documented -profile=NAME uses a named profile under the goScreen key.
    root = std::wstring(kRoot) + L"\\" + instance.profile;
  }
  return LoadFromRegistryRoot(root, out);
}

}  // namespace GoScreenConfig
