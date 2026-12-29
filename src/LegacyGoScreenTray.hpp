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

namespace LegacyGoScreenTray {

// Remove leftover goScreen page-button tray entries (tooltips "1".."N"), not
// the main goScreen tray icon. Also sets Main\SysTrayButtons=0 when present.
// Page-icon order and visibility for this addendum are left to the user.
void PurgeLegacyPageButtons();

// Remove stale NotifyIconSettings for GoScreenAddendum.exe that have no
// IconGuid (HWND+uID identity from older builds). GUID-backed entries are
// kept so IsPromoted / order survive restarts.
void PurgeOrphanAddendumIcons();

}  // namespace LegacyGoScreenTray
