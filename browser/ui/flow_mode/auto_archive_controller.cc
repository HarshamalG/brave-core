/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/auto_archive_controller.h"

#include <optional>

#include "base/check_deref.h"
#include "base/location.h"
#include "brave/browser/ui/flow_mode/auto_archive_utils.h"
#include "brave/browser/ui/flow_mode/flow_mode_prefs.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/alert/tab_alert_controller.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"

namespace flow_mode {

namespace {

// Thresholds are measured in hours, so this only has to be short enough for
// tabs not to visibly outstay them.
constexpr base::TimeDelta kCheckInterval = base::Minutes(10);

AutoArchiveTabState GetTabState(const tabs::TabInterface& tab) {
  content::WebContents* contents = tab.GetContents();
  const auto* alerts = tabs::TabAlertController::From(&tab);
  return {
      .last_active_time = tab.GetLastActiveTime(),
      .in_use = tab.IsActivated() || tab.IsVisible() || tab.IsSelected(),
      .kept_by_user = tab.IsPinned() || tab.GetGroup().has_value(),
      .has_alert = alerts && alerts->GetAlertToShow().has_value(),
      .may_block_close =
          tab.IsBlocked() || (contents && contents->NeedToFireBeforeUnload()),
  };
}

}  // namespace

AutoArchiveController::AutoArchiveController(BrowserWindowInterface& browser)
    : browser_(browser) {
  timer_.Start(FROM_HERE, kCheckInterval, this,
               &AutoArchiveController::OnTimer);
}

AutoArchiveController::~AutoArchiveController() = default;

void AutoArchiveController::ArchiveInactiveTabs(base::Time now) {
  const std::optional<base::TimeDelta> threshold =
      GetAutoArchiveThreshold(CHECK_DEREF(browser_->GetProfile()->GetPrefs()));
  if (!threshold) {
    return;
  }

  // Not editable while the user is dragging a tab.
  TabStripModel* model = browser_->GetTabStripModel();
  if (model->closing_all() || !model->delegate()->IsTabStripEditable()) {
    return;
  }

  // Backwards, so that closing a tab leaves the indices still to visit alone.
  for (int i = model->count() - 1; i >= 0; --i) {
    // Closing a tab can take others with it.
    if (!model->ContainsIndex(i)) {
      continue;
    }
    if (ShouldArchiveTab(GetTabState(CHECK_DEREF(model->GetTabAtIndex(i))), now,
                         *threshold)) {
      model->CloseWebContentsAt(i, TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
    }
  }
}

void AutoArchiveController::OnTimer() {
  ArchiveInactiveTabs(base::Time::Now());
}

}  // namespace flow_mode
