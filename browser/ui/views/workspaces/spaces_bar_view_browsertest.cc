/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/workspaces/spaces_bar_view.h"

#include <memory>
#include <string>
#include <vector>

#include "base/test/run_until.h"
#include "base/test/scoped_feature_list.h"
#include "base/uuid.h"
#include "brave/browser/ui/flow_mode/flow_mode_prefs.h"
#include "brave/browser/workspaces/features.h"
#include "brave/browser/workspaces/workspace_metadata.h"
#include "brave/browser/workspaces/workspace_service.h"
#include "brave/browser/workspaces/workspace_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/test/base/in_process_browser_test.h"
#include "components/prefs/pref_service.h"
#include "content/public/test/browser_test.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "ui/events/base_event_utils.h"
#include "ui/events/event.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/test/button_test_api.h"

class SpacesBarViewBrowserTest : public InProcessBrowserTest {
 public:
  // WorkspaceService is created at profile startup, before a test can set the
  // Flow mode pref, so the feature is what brings it up here.
  SpacesBarViewBrowserTest() {
    feature_list_.InitAndEnableFeature(features::kWorkspaces);
  }

  void SetUpOnMainThread() override {
    InProcessBrowserTest::SetUpOnMainThread();
    SetFlowModeEnabled(true);
  }

 protected:
  void SetFlowModeEnabled(bool enabled) {
    browser()->GetProfile()->GetPrefs()->SetBoolean(flow_mode::kFlowModeEnabled,
                                                    enabled);
  }

  WorkspaceService* service() {
    return WorkspaceServiceFactory::GetForProfile(browser()->GetProfile());
  }

  std::vector<std::u16string> GetLabels(const SpacesBarView& bar) {
    std::vector<std::u16string> labels;
    for (const auto& button : bar.space_buttons_for_testing()) {
      labels.emplace_back(button->GetText());
    }
    return labels;
  }

 private:
  base::test::ScopedFeatureList feature_list_;
};

IN_PROC_BROWSER_TEST_F(SpacesBarViewBrowserTest, NeedsFlowMode) {
  EXPECT_TRUE(SpacesBarView::MaybeCreate(browser()));

  SetFlowModeEnabled(false);
  EXPECT_FALSE(SpacesBarView::MaybeCreate(browser()));
}

IN_PROC_BROWSER_TEST_F(SpacesBarViewBrowserTest, AbsentInPrivateWindow) {
  EXPECT_FALSE(SpacesBarView::MaybeCreate(
      CreateIncognitoBrowser(browser()->GetProfile())));
}

IN_PROC_BROWSER_TEST_F(SpacesBarViewBrowserTest, ListsSpacesByName) {
  service()->CreateWorkspace("work");
  service()->CreateWorkspace("Home");

  auto bar = SpacesBarView::MaybeCreate(browser());
  ASSERT_TRUE(bar);
  EXPECT_EQ((std::vector<std::u16string>{u"\u2022", u"H", u"W"}),
            GetLabels(*bar));
}

IN_PROC_BROWSER_TEST_F(SpacesBarViewBrowserTest, FollowsCreateAndDelete) {
  auto bar = SpacesBarView::MaybeCreate(browser());
  ASSERT_TRUE(bar);
  ASSERT_EQ(1u, bar->space_buttons_for_testing().size());

  const WorkspaceMetadata space = service()->CreateWorkspace("Work");
  EXPECT_TRUE(base::test::RunUntil(
      [&] { return bar->space_buttons_for_testing().size() == 2u; }));

  service()->DeleteWorkspace(space.id);
  EXPECT_TRUE(base::test::RunUntil(
      [&] { return bar->space_buttons_for_testing().size() == 1u; }));
}

IN_PROC_BROWSER_TEST_F(SpacesBarViewBrowserTest, PressingSpaceSwitchesToIt) {
  const WorkspaceMetadata space = service()->CreateWorkspace("Work");
  auto bar = SpacesBarView::MaybeCreate(browser());
  ASSERT_TRUE(bar);
  ASSERT_EQ(2u, bar->space_buttons_for_testing().size());

  views::test::ButtonTestApi(bar->space_buttons_for_testing()[1])
      .NotifyClick(ui::MouseEvent(ui::EventType::kMousePressed, gfx::Point(),
                                  gfx::Point(), ui::EventTimeForNow(),
                                  ui::EF_LEFT_MOUSE_BUTTON,
                                  ui::EF_LEFT_MOUSE_BUTTON));

  EXPECT_TRUE(base::test::RunUntil(
      [&] { return service()->GetWindowForWorkspace(space.id).has_value(); }));
  EXPECT_TRUE(service()->IsWindowPutAway(browser()));
}
