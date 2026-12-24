/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_FLOW_MODE_AUTO_ARCHIVE_UTILS_H_
#define BRAVE_BROWSER_UI_FLOW_MODE_AUTO_ARCHIVE_UTILS_H_

#include "base/time/time.h"

namespace flow_mode {

// The parts of a tab's state that decide whether it can be archived.
struct AutoArchiveTabState {
  // Null when the tab's contents are gone and nothing is known about it.
  base::Time last_active_time;
  // On screen, or part of the user's current selection.
  bool in_use = false;
  // Pinned or grouped: the user chose to keep it.
  bool kept_by_user = false;
  // Playing media, capturing, sharing or otherwise showing a tab alert.
  bool has_alert = false;
  // Closing it could ask the user to confirm, which means it may hold unsaved
  // work.
  bool may_block_close = false;
};

// Whether a tab in `state` has gone unused for at least `threshold` at `now`
// and can be closed without the user losing anything.
bool ShouldArchiveTab(const AutoArchiveTabState& state,
                      base::Time now,
                      base::TimeDelta threshold);

}  // namespace flow_mode

#endif  // BRAVE_BROWSER_UI_FLOW_MODE_AUTO_ARCHIVE_UTILS_H_
