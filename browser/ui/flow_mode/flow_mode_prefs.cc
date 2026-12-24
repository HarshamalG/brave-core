/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/flow_mode_prefs.h"

#include "base/feature_list.h"
#include "brave/browser/ui/flow_mode/flow_mode_features.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"

namespace flow_mode {

void RegisterProfilePrefs(PrefRegistrySimple* registry) {
  registry->RegisterBooleanPref(kFlowModeEnabled, false);
  registry->RegisterIntegerPref(kAutoArchiveAfterHours, 0);
}

bool IsEnabled(const PrefService& prefs) {
  return base::FeatureList::IsEnabled(features::kFlowMode) &&
         prefs.GetBoolean(kFlowModeEnabled);
}

std::optional<base::TimeDelta> GetAutoArchiveThreshold(
    const PrefService& prefs) {
  if (!IsEnabled(prefs)) {
    return std::nullopt;
  }
  const int hours = prefs.GetInteger(kAutoArchiveAfterHours);
  // The pref file can be edited by hand. A negative value would archive every
  // background tab.
  if (hours <= 0) {
    return std::nullopt;
  }
  return base::Hours(hours);
}

}  // namespace flow_mode
