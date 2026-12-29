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
#include <shellapi.h>
#include <tlhelp32.h>
#include <winternl.h>

#include <vector>

namespace GoScreenProcess {
namespace {

constexpr ULONG kProcessCommandLineInformation = 60;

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

std::wstring QueryCommandLine(HANDLE process) {
  using NtQueryInformationProcessFn = NTSTATUS(NTAPI*)(HANDLE, ULONG, PVOID,
                                                       ULONG, PULONG);
  static NtQueryInformationProcessFn ntQuery = nullptr;
  if (!ntQuery) {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) {
      return {};
    }
    ntQuery = reinterpret_cast<NtQueryInformationProcessFn>(
        GetProcAddress(ntdll, "NtQueryInformationProcess"));
    if (!ntQuery) {
      return {};
    }
  }

  ULONG needed = 0;
  NTSTATUS st =
      ntQuery(process, kProcessCommandLineInformation, nullptr, 0, &needed);
  // STATUS_INFO_LENGTH_MISMATCH == 0xC0000004
  if (needed == 0) {
    needed = 4096;
  }
  std::vector<BYTE> buffer(needed);
  st = ntQuery(process, kProcessCommandLineInformation, buffer.data(),
               static_cast<ULONG>(buffer.size()), &needed);
  if (st < 0) {
    if (needed > buffer.size()) {
      buffer.resize(needed);
      st = ntQuery(process, kProcessCommandLineInformation, buffer.data(),
                   static_cast<ULONG>(buffer.size()), &needed);
    }
    if (st < 0) {
      return {};
    }
  }

  // Buffer starts with UNICODE_STRING { Length, MaximumLength, Buffer }.
  if (buffer.size() < sizeof(UNICODE_STRING)) {
    return {};
  }
  auto* us = reinterpret_cast<UNICODE_STRING*>(buffer.data());
  if (us->Length == 0 || us->Length > buffer.size()) {
    // On modern Windows the string bytes often follow the UNICODE_STRING
    // inline in the same buffer; Buffer may be an absolute pointer into it.
    if (us->Length == 0) {
      return {};
    }
  }
  if (us->Buffer == nullptr) {
    return {};
  }
  return std::wstring(us->Buffer, us->Length / sizeof(wchar_t));
}

std::vector<std::wstring> TokenizeCommandLine(const std::wstring& cmd) {
  std::vector<std::wstring> args;
  if (cmd.empty()) {
    return args;
  }
  int argc = 0;
  LPWSTR* argv = CommandLineToArgvW(cmd.c_str(), &argc);
  if (!argv) {
    return args;
  }
  for (int i = 0; i < argc; ++i) {
    args.emplace_back(argv[i]);
  }
  LocalFree(argv);
  return args;
}

void ParseStartupArgs(const std::wstring& commandLine, Instance& out) {
  out.configFile.clear();
  out.profile.clear();
  const auto args = TokenizeCommandLine(commandLine);
  if (args.size() < 2) {
    return;
  }

  // args[0] is the executable. Remaining args follow goScreen rules:
  // - first non-option token is a configuration file path
  // - -profile=NAME selects a registry profile
  bool sawFirst = false;
  for (size_t i = 1; i < args.size(); ++i) {
    const std::wstring& a = args[i];
    if (a.size() >= 9 && _wcsnicmp(a.c_str(), L"-profile=", 9) == 0) {
      out.profile = a.substr(9);
      continue;
    }
    if (!a.empty() && a[0] == L'-') {
      continue;  // -page=, -monitor=, etc.
    }
    if (!sawFirst) {
      sawFirst = true;
      out.configFile = a;
    }
  }
}

std::wstring MakeAbsolutePath(const std::wstring& path,
                              const std::wstring& exePath) {
  if (path.empty()) {
    return {};
  }
  if (path.size() >= 2 && path[1] == L':') {
    return path;
  }
  if (path.size() >= 2 && path[0] == L'\\' && path[1] == L'\\') {
    return path;
  }

  std::wstring dir = exePath;
  const auto slash = dir.find_last_of(L"\\/");
  if (slash != std::wstring::npos) {
    dir.resize(slash + 1);
  } else {
    dir.clear();
  }

  wchar_t full[MAX_PATH]{};
  const std::wstring combined = dir + path;
  const DWORD n = GetFullPathNameW(combined.c_str(), MAX_PATH, full, nullptr);
  if (n == 0 || n >= MAX_PATH) {
    return combined;
  }
  return full;
}

}  // namespace

Instance FindInstance() {
  Instance result;
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    return result;
  }

  PROCESSENTRY32W entry{};
  entry.dwSize = sizeof(entry);
  if (Process32FirstW(snapshot, &entry)) {
    do {
      if (!EqualsIgnoreCase(entry.szExeFile, L"goScreen.exe")) {
        continue;
      }
      HANDLE process =
          OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ,
                      FALSE, entry.th32ProcessID);
      if (!process) {
        // Fall back to path-only if we cannot read the command line.
        process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                              entry.th32ProcessID);
      }
      if (!process) {
        continue;
      }
      result.exePath = QueryImagePath(process);
      result.pid = entry.th32ProcessID;
      result.commandLine = QueryCommandLine(process);
      CloseHandle(process);
      if (!result.exePath.empty()) {
        ParseStartupArgs(result.commandLine, result);
        if (!result.configFile.empty()) {
          result.configFile =
              MakeAbsolutePath(result.configFile, result.exePath);
        }
        break;
      }
    } while (Process32NextW(snapshot, &entry));
  }

  CloseHandle(snapshot);
  return result;
}

bool IsAddendumAlreadyRunning() {
  // The tray worker holds Local\GoScreenAddendum.SingleInstance for its
  // lifetime. OpenMutex avoids racing with the short-lived launcher process.
  HANDLE existing =
      OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\GoScreenAddendum.SingleInstance");
  if (!existing) {
    return false;
  }
  CloseHandle(existing);
  return true;
}

bool SwitchToPage(const Instance& instance, int pageNumber) {
  if (instance.exePath.empty() || pageNumber < 1) {
    return false;
  }

  std::wstring commandLine = L"\"" + instance.exePath + L"\"";
  if (!instance.configFile.empty()) {
    commandLine += L" \"";
    commandLine += instance.configFile;
    commandLine += L"\"";
  }
  if (!instance.profile.empty()) {
    commandLine += L" -profile=";
    commandLine += instance.profile;
  }
  commandLine += L" -page=";
  commandLine += std::to_wstring(pageNumber);

  STARTUPINFOW si{};
  si.cb = sizeof(si);
  PROCESS_INFORMATION pi{};

  std::vector<wchar_t> mutableCmd(commandLine.begin(), commandLine.end());
  mutableCmd.push_back(L'\0');

  const BOOL ok =
      CreateProcessW(instance.exePath.c_str(), mutableCmd.data(), nullptr,
                     nullptr, FALSE, 0, nullptr, nullptr, &si, &pi);
  if (!ok) {
    return false;
  }

  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return true;
}

}  // namespace GoScreenProcess
