/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/auto_archive_utils.h"

#include "base/time/time.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace flow_mode {

namespace {

constexpr base::TimeDelta kThreshold = base::Hours(12);

base::Time Now() {
  return base::Time::UnixEpoch() + base::Days(20000);
}

AutoArchiveTabState StaleTab() {
  return {.last_active_time = Now() - kThreshold - base::Hours(1)};
}

}  // namespace

TEST(AutoArchiveUtilsTest, ArchivesOnlyOnceThresholdIsReached) {
  EXPECT_TRUE(ShouldArchiveTab(StaleTab(), Now(), kThreshold));
  EXPECT_TRUE(ShouldArchiveTab({.last_active_time = Now() - kThreshold}, Now(),
                               kThreshold));
  EXPECT_FALSE(ShouldArchiveTab(
      {.last_active_time = Now() - kThreshold + base::Seconds(1)}, Now(),
      kThreshold));
}

TEST(AutoArchiveUtilsTest, KeepsTabsTheUserWouldMiss) {
  AutoArchiveTabState in_use = StaleTab();
  in_use.in_use = true;
  EXPECT_FALSE(ShouldArchiveTab(in_use, Now(), kThreshold));

  AutoArchiveTabState kept_by_user = StaleTab();
  kept_by_user.kept_by_user = true;
  EXPECT_FALSE(ShouldArchiveTab(kept_by_user, Now(), kThreshold));

  AutoArchiveTabState has_alert = StaleTab();
  has_alert.has_alert = true;
  EXPECT_FALSE(ShouldArchiveTab(has_alert, Now(), kThreshold));

  AutoArchiveTabState may_block_close = StaleTab();
  may_block_close.may_block_close = true;
  EXPECT_FALSE(ShouldArchiveTab(may_block_close, Now(), kThreshold));
}

TEST(AutoArchiveUtilsTest, KeepsTabWithUnknownLastActiveTime) {
  EXPECT_FALSE(ShouldArchiveTab({}, Now(), kThreshold));
}

// The system clock can move backwards.
TEST(AutoArchiveUtilsTest, KeepsTabLastActiveInTheFuture) {
  EXPECT_FALSE(ShouldArchiveTab({.last_active_time = Now() + base::Days(30)},
                                Now(), kThreshold));
}

}  // namespace flow_mode
