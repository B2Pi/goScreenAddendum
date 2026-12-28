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

#include "GoScreenProcess.hpp"

#include <windows.h>
#include <tlhelp32.h>

#include <vector>

namespace GoScreenProcess {
namespace {

bool EqualsIgnoreCase(const std::wstring& a, const wchar_t* b) {
  return _wcsicmp(a.c_str(), b) == 0;
}

std::wstring QueryImagePath(HANDLE process) {
  std::vector<wchar_t> buffer(MAX_PATH);
  for (;;) {
    DWORD size = static_cast<DWORD>(buffer.size());
    if (QueryFullProcessImageNameW(process, 0, buffer.data(), &size)) {
      return std::wstring(buffer.data(), size);
    }
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
      return {};
    }
    buffer.resize(buffer.size() * 2);
  }
}

}  // namespace

std::wstring FindExecutablePath() {
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    return {};
  }

  PROCESSENTRY32W entry{};
  entry.dwSize = sizeof(entry);
  std::wstring path;

  if (Process32FirstW(snapshot, &entry)) {
    do {
      if (!EqualsIgnoreCase(entry.szExeFile, L"goScreen.exe")) {
        continue;
      }
      HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                   entry.th32ProcessID);
      if (!process) {
        continue;
      }
      path = QueryImagePath(process);
      CloseHandle(process);
      if (!path.empty()) {
        break;
      }
    } while (Process32NextW(snapshot, &entry));
  }

  CloseHandle(snapshot);
  return path;
}

bool SwitchToPage(const std::wstring& exePath, int pageNumber) {
  if (exePath.empty() || pageNumber < 1) {
    return false;
  }

  std::wstring commandLine = L"\"" + exePath + L"\" -page=" +
                             std::to_wstring(pageNumber);

  STARTUPINFOW si{};
  si.cb = sizeof(si);
  PROCESS_INFORMATION pi{};

  // CreateProcess may modify the command line buffer.
  std::vector<wchar_t> mutableCmd(commandLine.begin(), commandLine.end());
  mutableCmd.push_back(L'\0');

  const BOOL ok =
      CreateProcessW(exePath.c_str(), mutableCmd.data(), nullptr, nullptr,
                     FALSE, 0, nullptr, nullptr, &si, &pi);
  if (!ok) {
    return false;
  }

  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return true;
}

}  // namespace GoScreenProcess
