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

#include "App.hpp"
#include "GoScreenProcess.hpp"
#include "TrayPageIcons.hpp"
#include "Version.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr wchar_t kTrayWorkerArg[] = L"--tray-worker";

bool IsVersionSwitch(const wchar_t* arg) {
  return arg && (_wcsicmp(arg, L"-v") == 0 || _wcsicmp(arg, L"--version") == 0 ||
                 _wcsicmp(arg, L"/v") == 0);
}

bool IsHelpSwitch(const wchar_t* arg) {
  return arg && (_wcsicmp(arg, L"-h") == 0 || _wcsicmp(arg, L"--help") == 0 ||
                 _wcsicmp(arg, L"/h") == 0 || wcscmp(arg, L"/?") == 0 ||
                 wcscmp(arg, L"-?") == 0);
}

bool IsExitSwitch(const wchar_t* arg) {
  return arg && (_wcsicmp(arg, L"-x") == 0 || _wcsicmp(arg, L"--exit") == 0 ||
                 _wcsicmp(arg, L"/x") == 0);
}

bool IsRestartSwitch(const wchar_t* arg) {
  return arg && (_wcsicmp(arg, L"-r") == 0 || _wcsicmp(arg, L"--restart") == 0 ||
                 _wcsicmp(arg, L"/r") == 0);
}

bool IsTrayWorkerArg(const wchar_t* arg) {
  return arg && wcscmp(arg, kTrayWorkerArg) == 0;
}

void PrintHelp() {
  std::printf(
      "goScreen Addendum %s\r\n"
      "\r\n"
      "Usage: GoScreenAddendum.exe [option]\r\n"
      "\r\n"
      "  (no option)  Start tray page icons (waits if goScreen is not up yet)\r\n"
      "  -h, --help   Show this help\r\n"
      "  -v, --version  Print version\r\n"
      "  -x, --exit   Exit the running addendum\r\n"
      "  -r, --restart  Reload from goScreen, or start if not running\r\n"
      "\r\n"
      "Tray: right-click a page icon for Restart / Exit.\r\n",
      GSA_VERSION_STRING);
  std::fflush(stdout);
}

// Spawn a detached copy that runs the tray UI, then exit so the shell returns.
bool SpawnDetachedTrayWorker() {
  wchar_t path[MAX_PATH]{};
  if (GetModuleFileNameW(nullptr, path, MAX_PATH) == 0) {
    return false;
  }

  // CreateProcess may modify the command-line buffer.
  std::wstring command = L"\"";
  command += path;
  command += L"\" ";
  command += kTrayWorkerArg;
  std::vector<wchar_t> mutableCmd(command.begin(), command.end());
  mutableCmd.push_back(L'\0');

  STARTUPINFOW si{};
  si.cb = sizeof(si);
  PROCESS_INFORMATION pi{};

  const DWORD flags = DETACHED_PROCESS | CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP;
  if (!CreateProcessW(path, mutableCmd.data(), nullptr, nullptr, FALSE, flags,
                      nullptr, nullptr, &si, &pi)) {
    return false;
  }

  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return true;
}

bool StartTrayWorkerOrFail() {
  if (GoScreenProcess::IsAddendumAlreadyRunning()) {
    MessageBoxW(nullptr, L"goScreen Addendum is already running.",
                L"goScreen Addendum", MB_OK | MB_ICONINFORMATION);
    return false;
  }
  // goScreen may start later (logon race). The tray worker waits with a
  // greyed icon until goScreen appears.
  if (!SpawnDetachedTrayWorker()) {
    std::fprintf(stderr,
                 "goScreen Addendum: failed to start tray worker (%lu)\r\n",
                 GetLastError());
    return false;
  }
  return true;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
  // Help and version must work even when another addendum instance is already
  // running: handle them before any single-instance / start logic.
  for (int i = 1; i < argc; ++i) {
    if (IsHelpSwitch(argv[i])) {
      PrintHelp();
      return 0;
    }
    if (IsVersionSwitch(argv[i])) {
      // Console subsystem + short-lived process: shell waits, prompt stays clean.
      std::printf("goScreen Addendum %s\r\n", GSA_VERSION_STRING);
      std::fflush(stdout);
      return 0;
    }
  }

  bool trayWorker = false;
  bool wantExit = false;
  bool wantRestart = false;
  for (int i = 1; i < argc; ++i) {
    if (IsExitSwitch(argv[i])) {
      wantExit = true;
      continue;
    }
    if (IsRestartSwitch(argv[i])) {
      wantRestart = true;
      continue;
    }
    if (IsTrayWorkerArg(argv[i])) {
      trayWorker = true;
    }
  }

  if (wantExit) {
    if (!TrayPageIcons::RequestExit()) {
      std::printf("goScreen Addendum is not running.\r\n");
      std::fflush(stdout);
      return 0;
    }
    return 0;
  }

  if (wantRestart) {
    if (TrayPageIcons::RequestRestart()) {
      return 0;
    }
    // Not running: start a fresh instance (same as a normal launch).
    return StartTrayWorkerOrFail() ? 0 : 1;
  }

  if (!trayWorker) {
    return StartTrayWorkerOrFail() ? 0 : 1;
  }

  HINSTANCE instance = GetModuleHandleW(nullptr);
  App app(instance);
  if (!app.Initialize()) {
    return 1;
  }
  return app.Run();
}
