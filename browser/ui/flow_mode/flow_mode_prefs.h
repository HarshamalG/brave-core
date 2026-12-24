/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_FLOW_MODE_FLOW_MODE_PREFS_H_
#define BRAVE_BROWSER_UI_FLOW_MODE_FLOW_MODE_PREFS_H_

#include <optional>

#include "base/time/time.h"

class PrefRegistrySimple;
class PrefService;

// Flow mode is an opt-in bundle of tab management features: Spaces with a
// switcher bar, Peek, and automatic archiving of inactive tabs.
namespace flow_mode {

// Whether the user turned Flow mode on for the profile.
inline constexpr char kFlowModeEnabled[] = "brave.flow_mode.enabled";

// Hours a tab can go unused before it is archived. 0 means never.
inline constexpr char kAutoArchiveAfterHours[] =
    "brave.flow_mode.auto_archive_after_hours";

void RegisterProfilePrefs(PrefRegistrySimple* registry);

// Whether Flow mode is on: the feature is available and the user opted in.
bool IsEnabled(const PrefService& prefs);

// How long a tab can go unused before it is archived, or nullopt when tabs are
// never archived. Always nullopt while Flow mode is off.
std::optional<base::TimeDelta> GetAutoArchiveThreshold(
    const PrefService& prefs);

}  // namespace flow_mode

#endif  // BRAVE_BROWSER_UI_FLOW_MODE_FLOW_MODE_PREFS_H_
