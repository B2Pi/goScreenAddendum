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

#include <string>

// Locate a running goScreen.exe and launch -page=N against it.
namespace GoScreenProcess {

// Full path to goScreen.exe from a running process, or empty if not found.
std::wstring FindExecutablePath();

// Start "<exe>" -page=<pageNumber>. pageNumber is 1-based.
// Returns true if CreateProcess succeeded.
bool SwitchToPage(const std::wstring& exePath, int pageNumber);

}  // namespace GoScreenProcess
