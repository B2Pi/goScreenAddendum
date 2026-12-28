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
#include "Version.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr wchar_t kTrayWorkerArg[] = L"--tray-worker";

bool IsVersionSwitch(const wchar_t* arg) {
  return arg && (wcscmp(arg, L"-v") == 0 || wcscmp(arg, L"--version") == 0 ||
                 wcscmp(arg, L"/v") == 0);
}

bool IsTrayWorkerArg(const wchar_t* arg) {
  return arg && wcscmp(arg, kTrayWorkerArg) == 0;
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

}  // namespace

int wmain(int argc, wchar_t** argv) {
  bool trayWorker = false;
  for (int i = 1; i < argc; ++i) {
    if (IsVersionSwitch(argv[i])) {
      // Console subsystem + short-lived process: shell waits, prompt stays clean.
      std::printf("goScreen Addendum %s\r\n", GSA_VERSION_STRING);
      std::fflush(stdout);
      return 0;
    }
    if (IsTrayWorkerArg(argv[i])) {
      trayWorker = true;
    }
  }

  if (!trayWorker) {
    if (!SpawnDetachedTrayWorker()) {
      std::fprintf(stderr,
                   "goScreen Addendum: failed to start tray worker (%lu)\r\n",
                   GetLastError());
      return 1;
    }
    return 0;
  }

  HINSTANCE instance = GetModuleHandleW(nullptr);
  App app(instance);
  if (!app.Initialize()) {
    return 1;
  }
  return app.Run();
}
