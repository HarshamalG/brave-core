/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/flow_mode/flow_mode_prefs.h"

#include "base/test/scoped_feature_list.h"
#include "base/time/time.h"
#include "brave/browser/ui/flow_mode/flow_mode_features.h"
#include "components/prefs/testing_pref_service.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace flow_mode {

class FlowModePrefsTest : public testing::Test {
 public:
  void SetUp() override { RegisterProfilePrefs(prefs_.registry()); }

 protected:
  TestingPrefServiceSimple prefs_;
};

TEST_F(FlowModePrefsTest, OffByDefault) {
  EXPECT_FALSE(IsEnabled(prefs_));
  EXPECT_FALSE(GetAutoArchiveThreshold(prefs_));
}

TEST_F(FlowModePrefsTest, AutoArchiveIsNeverByDefault) {
  prefs_.SetBoolean(kFlowModeEnabled, true);
  EXPECT_TRUE(IsEnabled(prefs_));
  EXPECT_FALSE(GetAutoArchiveThreshold(prefs_));
}

TEST_F(FlowModePrefsTest, AutoArchiveNeedsFlowMode) {
  prefs_.SetInteger(kAutoArchiveAfterHours, 12);
  EXPECT_FALSE(GetAutoArchiveThreshold(prefs_));

  prefs_.SetBoolean(kFlowModeEnabled, true);
  EXPECT_EQ(base::Hours(12), GetAutoArchiveThreshold(prefs_));
}

TEST_F(FlowModePrefsTest, NegativeAutoArchiveIsNever) {
  prefs_.SetBoolean(kFlowModeEnabled, true);
  prefs_.SetInteger(kAutoArchiveAfterHours, -1);
  EXPECT_FALSE(GetAutoArchiveThreshold(prefs_));
}

TEST_F(FlowModePrefsTest, FeatureOverridesPref) {
  base::test::ScopedFeatureList feature_list;
  feature_list.InitAndDisableFeature(features::kFlowMode);
  prefs_.SetBoolean(kFlowModeEnabled, true);
  EXPECT_FALSE(IsEnabled(prefs_));
}

}  // namespace flow_mode
