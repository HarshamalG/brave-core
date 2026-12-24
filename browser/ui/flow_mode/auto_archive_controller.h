/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_FLOW_MODE_AUTO_ARCHIVE_CONTROLLER_H_
#define BRAVE_BROWSER_UI_FLOW_MODE_AUTO_ARCHIVE_CONTROLLER_H_

#include "base/memory/raw_ref.h"
#include "base/time/time.h"
#include "base/timer/timer.h"

class BrowserWindowInterface;

namespace flow_mode {

// Closes tabs of one window that went unused for longer than the user's
// auto-archive setting. They can be reopened from history or with "Reopen
// closed tab", so this must not be created for windows that record neither,
// such as private ones.
class AutoArchiveController {
 public:
  explicit AutoArchiveController(BrowserWindowInterface& browser);
  AutoArchiveController(const AutoArchiveController&) = delete;
  AutoArchiveController& operator=(const AutoArchiveController&) = delete;
  ~AutoArchiveController();

  // Archives every eligible tab as of `now`. Does nothing while auto-archive is
  // off. Called periodically; public for tests.
  void ArchiveInactiveTabs(base::Time now);

 private:
  void OnTimer();

  const raw_ref<BrowserWindowInterface> browser_;
  base::RepeatingTimer timer_;
};

}  // namespace flow_mode

#endif  // BRAVE_BROWSER_UI_FLOW_MODE_AUTO_ARCHIVE_CONTROLLER_H_
