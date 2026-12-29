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

#include <windows.h>

#include <string>

// Locate a running goScreen.exe and launch -page=N against it.
namespace GoScreenProcess {

// How the running goScreen instance stores settings (from its command line).
struct Instance {
  std::wstring exePath;
  DWORD pid = 0;
  std::wstring commandLine;
  // Absolute path to an INI/settings file if goScreen was started with one as
  // the first argument (documented goScreen CLI). Empty for registry.
  std::wstring configFile;
  // -profile=NAME value, or empty for the default registry profile.
  std::wstring profile;
};

// First running goScreen.exe (this addendum does not support multiple
// goScreen instances). Empty exePath if none.
Instance FindInstance();

// True if a goScreen Addendum tray worker already holds the single-instance
// mutex (safe to call from the short-lived launcher).
bool IsAddendumAlreadyRunning();

// Start goScreen with the same config file / profile as the instance, plus
// -page=<pageNumber> (1-based). Returns true if CreateProcess succeeded.
bool SwitchToPage(const Instance& instance, int pageNumber);

}  // namespace GoScreenProcess
