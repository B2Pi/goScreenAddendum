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

#include "Appearance.hpp"

#include <cstdlib>
#include <string>
#include <vector>

namespace Appearance {
namespace {

// Main\Font looks like: -16 0 0 0 400 0 0 0 0 0 0 0 "MS Shell Dlg" 0
HFONT CreateFontFromRegistry(const std::wstring& fontRaw, int fontDpi) {
  if (fontRaw.empty()) {
    return CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                       L"MS Shell Dlg");
  }

  LOGFONTW lf{};
  std::wstring face;

  // Parse leading numeric LOGFONT fields, then a quoted face name.
  const wchar_t* p = fontRaw.c_str();
  auto nextInt = [&](LONG& dest) {
    while (*p == L' ') {
      ++p;
    }
    wchar_t* end = nullptr;
    dest = static_cast<LONG>(wcstol(p, &end, 10));
    p = end ? end : p;
  };

  nextInt(lf.lfHeight);
  nextInt(lf.lfWidth);
  nextInt(lf.lfEscapement);
  nextInt(lf.lfOrientation);
  LONG weight = FW_NORMAL;
  nextInt(weight);
  lf.lfWeight = weight;

  LONG italic = 0, underline = 0, strike = 0;
  nextInt(italic);
  nextInt(underline);
  nextInt(strike);
  lf.lfItalic = italic ? 1 : 0;
  lf.lfUnderline = underline ? 1 : 0;
  lf.lfStrikeOut = strike ? 1 : 0;

  LONG charset = 0, outPrec = 0, clipPrec = 0, quality = 0, pitch = 0;
  nextInt(charset);
  nextInt(outPrec);
  nextInt(clipPrec);
  nextInt(quality);
  nextInt(pitch);
  lf.lfCharSet = static_cast<BYTE>(charset);
  lf.lfOutPrecision = static_cast<BYTE>(outPrec);
  lf.lfClipPrecision = static_cast<BYTE>(clipPrec);
  lf.lfQuality = static_cast<BYTE>(quality);
  lf.lfPitchAndFamily = static_cast<BYTE>(pitch);

  while (*p == L' ') {
    ++p;
  }
  if (*p == L'"') {
    ++p;
    while (*p && *p != L'"') {
      face.push_back(*p++);
    }
  }

  if (face.empty()) {
    face = L"MS Shell Dlg";
  }
  wcsncpy_s(lf.lfFaceName, face.c_str(), _TRUNCATE);

  // Registry height is typically already in logical units for FontDpi.
  (void)fontDpi;
  return CreateFontIndirectW(&lf);
}

// ButtonColors sample: 1 f0f0f0 1 f0f0f0 1 f0f0f0 b0b0b0 b0b0b0 b0b0b0
void ParseButtonColors(const std::wstring& raw, COLORREF& face,
                       COLORREF& faceActive) {
  std::vector<std::wstring> tokens;
  std::wstring cur;
  for (wchar_t ch : raw) {
    if (ch == L' ') {
      if (!cur.empty()) {
        tokens.push_back(cur);
        cur.clear();
      }
    } else {
      cur.push_back(ch);
    }
  }
  if (!cur.empty()) {
    tokens.push_back(cur);
  }

  auto hexColor = [](const std::wstring& s) -> COLORREF {
    unsigned long v = wcstoul(s.c_str(), nullptr, 16);
    const BYTE r = static_cast<BYTE>((v >> 16) & 0xFF);
    const BYTE g = static_cast<BYTE>((v >> 8) & 0xFF);
    const BYTE b = static_cast<BYTE>(v & 0xFF);
    return RGB(r, g, b);
  };

  // Prefer first face color and first "active-ish" gray token if present.
  if (tokens.size() >= 2) {
    face = hexColor(tokens[1]);
  }
  if (tokens.size() >= 7) {
    faceActive = hexColor(tokens[6]);
  } else if (tokens.size() >= 2) {
    faceActive = face;
  }
}

}  // namespace

Style FromConfig(const GoScreenConfig::Config& config) {
  Style style;
  style.font = CreateFontFromRegistry(config.fontRaw, config.fontDpi);
  style.iconWidth = config.iconWidth > 0 ? config.iconWidth : 16;
  ParseButtonColors(config.buttonColorsRaw, style.face, style.faceActive);
  return style;
}

void Release(Style& style) {
  if (style.font) {
    DeleteObject(style.font);
    style.font = nullptr;
  }
}

}  // namespace Appearance
