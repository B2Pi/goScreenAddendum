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

namespace GoScreenConfig {

struct Config {
  int pageCount = 0;
  std::wstring fontRaw;          // Main\Font
  int fontDpi = 96;              // Main\FontDpi
  std::wstring buttonColorsRaw;  // Main\ButtonColors
  int iconWidth = 16;            // Main\IconWidth
};

// Read page count and Control bar appearance from HKCU goScreen keys.
// Returns false if page count cannot be determined.
bool Load(Config& out);

}  // namespace GoScreenConfig
