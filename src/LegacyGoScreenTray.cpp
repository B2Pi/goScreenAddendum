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

#include "LegacyGoScreenTray.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace LegacyGoScreenTray {
namespace {

constexpr wchar_t kSettingsRoot[] = L"Control Panel\\NotifyIconSettings";
constexpr wchar_t kGoScreenMain[] =
    L"Software\\Andrew Guryanov\\goScreen\\Main";

bool EqualsIgnoreCase(const std::wstring& a, const std::wstring& b) {
  return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

bool ReadStringValue(HKEY key, const wchar_t* name, std::wstring& out) {
  DWORD type = 0;
  DWORD bytes = 0;
  if (RegQueryValueExW(key, name, nullptr, &type, nullptr, &bytes) !=
          ERROR_SUCCESS ||
      (type != REG_SZ && type != REG_EXPAND_SZ)) {
    return false;
  }
  if (bytes < sizeof(wchar_t)) {
    out.clear();
    return true;
  }
  std::wstring buffer(bytes / sizeof(wchar_t), L'\0');
  if (RegQueryValueExW(key, name, nullptr, &type,
                       reinterpret_cast<LPBYTE>(buffer.data()),
                       &bytes) != ERROR_SUCCESS) {
    return false;
  }
  while (!buffer.empty() && buffer.back() == L'\0') {
    buffer.pop_back();
  }
  out = std::move(buffer);
  return true;
}

std::vector<unsigned long long> ReadUiOrderList(HKEY root) {
  DWORD type = 0;
  DWORD bytes = 0;
  if (RegQueryValueExW(root, L"UIOrderList", nullptr, &type, nullptr, &bytes) !=
          ERROR_SUCCESS ||
      type != REG_BINARY || bytes < 8) {
    return {};
  }
  std::vector<BYTE> raw(bytes);
  if (RegQueryValueExW(root, L"UIOrderList", nullptr, &type, raw.data(),
                       &bytes) != ERROR_SUCCESS) {
    return {};
  }
  std::vector<unsigned long long> ids;
  for (DWORD i = 0; i + 8 <= bytes; i += 8) {
    unsigned long long id = 0;
    std::memcpy(&id, raw.data() + i, 8);
    ids.push_back(id);
  }
  return ids;
}

void WriteUiOrderList(HKEY root, const std::vector<unsigned long long>& ids) {
  std::vector<BYTE> raw(ids.size() * 8);
  for (size_t i = 0; i < ids.size(); ++i) {
    std::memcpy(raw.data() + i * 8, &ids[i], 8);
  }
  RegSetValueExW(root, L"UIOrderList", 0, REG_BINARY, raw.data(),
                 static_cast<DWORD>(raw.size()));
}

void RemoveIdsFromOrderList(const std::vector<unsigned long long>& removeIds) {
  HKEY root = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kSettingsRoot, 0, KEY_READ | KEY_WRITE,
                    &root) != ERROR_SUCCESS) {
    return;
  }
  auto order = ReadUiOrderList(root);
  order.erase(std::remove_if(order.begin(), order.end(),
                             [&](unsigned long long id) {
                               return std::find(removeIds.begin(),
                                                removeIds.end(),
                                                id) != removeIds.end();
                             }),
              order.end());
  WriteUiOrderList(root, order);
  RegCloseKey(root);
}

bool IsBarePageTip(const std::wstring& tip) {
  if (tip.empty()) {
    return false;
  }
  for (wchar_t ch : tip) {
    if (ch < L'0' || ch > L'9') {
      return false;
    }
  }
  return true;
}

bool IsGoScreenExecutable(const std::wstring& path) {
  const auto slash = path.find_last_of(L"\\/");
  const std::wstring file =
      (slash == std::wstring::npos) ? path : path.substr(slash + 1);
  return EqualsIgnoreCase(file, L"goScreen.exe");
}

bool IsAddendumExecutable(const std::wstring& path) {
  const auto slash = path.find_last_of(L"\\/");
  const std::wstring file =
      (slash == std::wstring::npos) ? path : path.substr(slash + 1);
  return EqualsIgnoreCase(file, L"GoScreenAddendum.exe");
}

bool HasIconGuid(HKEY sub) {
  DWORD type = 0;
  DWORD bytes = 0;
  if (RegQueryValueExW(sub, L"IconGuid", nullptr, &type, nullptr, &bytes) !=
      ERROR_SUCCESS) {
    return false;
  }
  if (bytes == 0) {
    return false;
  }
  if (type == REG_SZ || type == REG_EXPAND_SZ) {
    // Empty or NUL-only string counts as absent.
    if (bytes <= sizeof(wchar_t)) {
      return false;
    }
    return true;
  }
  // REG_BINARY GUID is 16 bytes when present.
  return bytes >= 16;
}

}  // namespace

void PurgeOrphanAddendumIcons() {
  HKEY root = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kSettingsRoot, 0, KEY_READ | KEY_WRITE,
                    &root) != ERROR_SUCCESS) {
    return;
  }

  std::vector<std::wstring> keysToDelete;
  std::vector<unsigned long long> removeIds;
  wchar_t name[256];
  for (DWORD index = 0;; ++index) {
    DWORD nameLen = static_cast<DWORD>(std::size(name));
    const LSTATUS st =
        RegEnumKeyExW(root, index, name, &nameLen, nullptr, nullptr, nullptr,
                      nullptr);
    if (st == ERROR_NO_MORE_ITEMS) {
      break;
    }
    if (st != ERROR_SUCCESS) {
      continue;
    }

    HKEY sub = nullptr;
    if (RegOpenKeyExW(root, name, 0, KEY_READ, &sub) != ERROR_SUCCESS) {
      continue;
    }
    std::wstring exePath;
    ReadStringValue(sub, L"ExecutablePath", exePath);
    const bool orphan =
        IsAddendumExecutable(exePath) && !HasIconGuid(sub);
    RegCloseKey(sub);

    if (!orphan) {
      continue;
    }
    keysToDelete.emplace_back(name);
    removeIds.push_back(_wcstoui64(name, nullptr, 10));
  }

  for (const auto& key : keysToDelete) {
    RegDeleteKeyW(root, key.c_str());
  }
  RegCloseKey(root);

  if (!removeIds.empty()) {
    RemoveIdsFromOrderList(removeIds);
  }
}

void PurgeLegacyPageButtons() {
  HKEY root = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kSettingsRoot, 0, KEY_READ | KEY_WRITE,
                    &root) != ERROR_SUCCESS) {
    return;
  }

  std::vector<std::wstring> keysToDelete;
  std::vector<unsigned long long> removeIds;
  wchar_t name[256];
  for (DWORD index = 0;; ++index) {
    DWORD nameLen = static_cast<DWORD>(std::size(name));
    const LSTATUS st =
        RegEnumKeyExW(root, index, name, &nameLen, nullptr, nullptr, nullptr,
                      nullptr);
    if (st == ERROR_NO_MORE_ITEMS) {
      break;
    }
    if (st != ERROR_SUCCESS) {
      continue;
    }

    HKEY sub = nullptr;
    if (RegOpenKeyExW(root, name, 0, KEY_READ, &sub) != ERROR_SUCCESS) {
      continue;
    }
    std::wstring exePath;
    std::wstring tip;
    ReadStringValue(sub, L"ExecutablePath", exePath);
    ReadStringValue(sub, L"InitialTooltip", tip);
    RegCloseKey(sub);

    if (!IsGoScreenExecutable(exePath) || !IsBarePageTip(tip)) {
      continue;
    }
    keysToDelete.emplace_back(name);
    removeIds.push_back(_wcstoui64(name, nullptr, 10));
  }

  for (const auto& key : keysToDelete) {
    RegDeleteKeyW(root, key.c_str());
  }
  RegCloseKey(root);

  if (!removeIds.empty()) {
    RemoveIdsFromOrderList(removeIds);
  }

  HKEY mainKey = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kGoScreenMain, 0, KEY_SET_VALUE,
                    &mainKey) == ERROR_SUCCESS) {
    const DWORD zero = 0;
    RegSetValueExW(mainKey, L"SysTrayButtons", 0, REG_DWORD,
                   reinterpret_cast<const BYTE*>(&zero), sizeof(zero));
    RegCloseKey(mainKey);
  }
}

}  // namespace LegacyGoScreenTray
