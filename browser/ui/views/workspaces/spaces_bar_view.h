/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_VIEWS_WORKSPACES_SPACES_BAR_VIEW_H_
#define BRAVE_BROWSER_UI_VIEWS_WORKSPACES_SPACES_BAR_VIEW_H_

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "base/memory/weak_ptr.h"
#include "base/uuid.h"
#include "components/prefs/pref_change_registrar.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

class BrowserWindowInterface;
class WorkspaceService;

namespace views {
class LabelButton;
}  // namespace views

// A row of buttons under the vertical tabs that switches the window between
// spaces, part of Flow mode. A button that opens the full spaces bubble leads
// the row and always stays visible; buttons that don't fit are dropped, the
// current space's last.
class SpacesBarView : public views::View {
  METADATA_HEADER(SpacesBarView, views::View)

 public:
  // Returns nullptr when windows like `browser` have no spaces bar: Flow mode
  // is off, or the window or its profile can't hold spaces.
  static std::unique_ptr<SpacesBarView> MaybeCreate(
      BrowserWindowInterface* browser);

  SpacesBarView(BrowserWindowInterface& browser, WorkspaceService& service);
  SpacesBarView(const SpacesBarView&) = delete;
  SpacesBarView& operator=(const SpacesBarView&) = delete;
  ~SpacesBarView() override;

  // In display order, starting with the unmanaged space.
  const std::vector<raw_ptr<views::LabelButton>>& space_buttons_for_testing()
      const {
    return space_buttons_;
  }

 private:
  // What the bar is showing, to tell whether it is out of date.
  struct State {
    State();
    State(State&&);
    State& operator=(State&&);
    ~State();

    bool operator==(const State&) const;

    // Sorted by name, so that buttons stay put as spaces are used.
    std::vector<std::pair<base::Uuid, std::string>> spaces;
    // The space in this window, or nullopt when it shows the unmanaged one.
    std::optional<base::Uuid> current;
  };

  State ReadState() const;

  // Updates the bar after the current stack unwinds. Changes are often caused
  // by one of the bar's own buttons, which updating destroys.
  void ScheduleUpdate();
  void Update();
  void RebuildSpaceButtons();

  void OnBubbleButtonPressed();
  void OnUnmanagedSpacePressed();
  void OnSpacePressed(const base::Uuid& id);

  const raw_ref<BrowserWindowInterface> browser_;
  const raw_ref<WorkspaceService> service_;

  State state_;
  bool update_scheduled_ = false;

  raw_ptr<views::LabelButton> bubble_button_ = nullptr;
  std::vector<raw_ptr<views::LabelButton>> space_buttons_;

  base::CallbackListSubscription workspaces_changed_subscription_;
  PrefChangeRegistrar pref_change_registrar_;

  base::WeakPtrFactory<SpacesBarView> weak_factory_{this};
};

#endif  // BRAVE_BROWSER_UI_VIEWS_WORKSPACES_SPACES_BAR_VIEW_H_
