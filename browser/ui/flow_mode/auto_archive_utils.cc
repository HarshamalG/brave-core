/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/auto_archive_utils.h"

namespace flow_mode {

bool ShouldArchiveTab(const AutoArchiveTabState& state,
                      base::Time now,
                      base::TimeDelta threshold) {
  if (state.in_use || state.kept_by_user || state.has_alert ||
      state.may_block_close || state.last_active_time.is_null()) {
    return false;
  }
  return now - state.last_active_time >= threshold;
}

}  // namespace flow_mode
