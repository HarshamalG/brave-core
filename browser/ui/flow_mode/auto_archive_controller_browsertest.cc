/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/auto_archive_controller.h"

#include <vector>

#include "base/time/time.h"
#include "brave/browser/ui/flow_mode/flow_mode_prefs.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/test/base/in_process_browser_test.h"
#include "components/prefs/pref_service.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/test/browser_test.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace flow_mode {

class AutoArchiveControllerBrowserTest : public InProcessBrowserTest {
 public:
  void SetUpOnMainThread() override {
    InProcessBrowserTest::SetUpOnMainThread();
    // Two background tabs, then the active one.
    chrome::AddTabAt(browser(), GURL("about:blank"), /*index=*/-1,
                     /*foreground=*/true);
    chrome::AddTabAt(browser(), GURL("about:blank"), /*index=*/-1,
                     /*foreground=*/true);
    ASSERT_EQ(3, model()->count());
    ASSERT_EQ(2, model()->active_index());
  }

 protected:
  void EnableAutoArchive() {
    PrefService* prefs = browser()->GetProfile()->GetPrefs();
    prefs->SetBoolean(kFlowModeEnabled, true);
    prefs->SetInteger(kAutoArchiveAfterHours, 12);
  }

  void ArchiveAfter(base::TimeDelta delta) {
    AutoArchiveController(*browser())
        .ArchiveInactiveTabs(base::Time::Now() + delta);
  }

  TabStripModel* model() { return browser()->GetTabStripModel(); }
};

IN_PROC_BROWSER_TEST_F(AutoArchiveControllerBrowserTest, DoesNothingWhenOff) {
  ArchiveAfter(base::Days(365));
  EXPECT_EQ(3, model()->count());
}

IN_PROC_BROWSER_TEST_F(AutoArchiveControllerBrowserTest,
                       ClosesOnlyInactiveTabs) {
  EnableAutoArchive();
  tabs::TabInterface* active = model()->GetActiveTab();

  ArchiveAfter(base::Hours(1));
  EXPECT_EQ(3, model()->count());

  ArchiveAfter(base::Hours(13));
  ASSERT_EQ(1, model()->count());
  EXPECT_EQ(active, model()->GetTabAtIndex(0));
}

IN_PROC_BROWSER_TEST_F(AutoArchiveControllerBrowserTest,
                       KeepsPinnedAndGroupedTabs) {
  EnableAutoArchive();
  model()->SetTabPinned(0, true);
  model()->AddToNewGroup(std::vector<int>{1});

  ArchiveAfter(base::Hours(13));
  EXPECT_EQ(3, model()->count());
}

}  // namespace flow_mode
