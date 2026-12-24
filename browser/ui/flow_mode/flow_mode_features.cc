/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/flow_mode_features.h"

namespace flow_mode::features {

// Offers the Flow mode setting. Flow mode itself stays off until the user turns
// the setting on.
BASE_FEATURE(kFlowMode, base::FEATURE_ENABLED_BY_DEFAULT);

}  // namespace flow_mode::features
