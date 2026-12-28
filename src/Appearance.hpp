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

#include "GoScreenConfig.hpp"

#include <windows.h>

namespace Appearance {

struct Style {
  HFONT font = nullptr;
  COLORREF face = RGB(0xF0, 0xF0, 0xF0);
  COLORREF faceActive = RGB(0xB0, 0xB0, 0xB0);
  COLORREF text = RGB(0, 0, 0);
  int iconWidth = 16;
};

// Build GDI style from config. Caller must Release() when done.
Style FromConfig(const GoScreenConfig::Config& config);

void Release(Style& style);

}  // namespace Appearance
