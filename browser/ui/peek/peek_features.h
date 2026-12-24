/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_PEEK_PEEK_FEATURES_H_
#define BRAVE_BROWSER_UI_PEEK_PEEK_FEATURES_H_

#include "base/feature_list.h"

class PrefService;

namespace peek::features {

BASE_DECLARE_FEATURE(kBravePeek);

// Whether windows of a profile with `prefs` get Peek, either through the
// feature or because the user turned Flow mode on.
bool IsPeekEnabled(const PrefService& prefs);

}  // namespace peek::features

#endif  // BRAVE_BROWSER_UI_PEEK_PEEK_FEATURES_H_
