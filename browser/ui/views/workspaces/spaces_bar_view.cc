/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/workspaces/spaces_bar_view.h"

#include <algorithm>
#include <string_view>
#include <tuple>

#include "base/check_deref.h"
#include "base/functional/bind.h"
#include "base/i18n/break_iterator.h"
#include "base/i18n/case_conversion.h"
#include "base/location.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "base/types/to_address.h"
#include "brave/browser/ui/color/brave_color_id.h"
#include "brave/browser/ui/flow_mode/flow_mode_prefs.h"
#include "brave/browser/ui/views/workspaces/workspaces_bubble_controller.h"
#include "brave/browser/workspaces/pref_names.h"
#include "brave/browser/workspaces/workspace_metadata.h"
#include "brave/browser/workspaces/workspace_service.h"
#include "brave/browser/workspaces/workspace_service_factory.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "brave/grit/brave_generated_resources.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "components/prefs/pref_service.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/base_window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/layout/flex_layout.h"
#include "ui/views/layout/flex_layout_types.h"
#include "ui/views/view_class_properties.h"

namespace {

constexpr int kButtonSize = 28;
constexpr int kButtonRadius = 8;
constexpr int kButtonSpacing = 2;
constexpr int kBarPadding = 4;
constexpr int kIconSize = 16;

// Buttons with a higher order are the first to go when space runs out.
constexpr int kBubbleButtonOrder = 1;
constexpr int kCurrentSpaceOrder = 2;
constexpr int kOtherSpaceOrder = 3;

// Marks the unmanaged space, which has no name of its own to abbreviate.
constexpr std::u16string_view kUnmanagedSpaceLabel = u"\u2022";

// Returns the first character of `name` as the user sees it, so an emoji or an
// accented letter is kept whole.
std::u16string GetSpaceLabel(std::string_view name) {
  const std::u16string name16 = base::UTF8ToUTF16(name);
  const std::u16string_view trimmed =
      base::TrimWhitespace(name16, base::TRIM_ALL);
  base::i18n::BreakIterator iterator(
      trimmed, base::i18n::BreakIterator::BREAK_CHARACTER);
  if (!iterator.Init() || !iterator.Advance()) {
    return std::u16string();
  }
  return base::i18n::ToUpper(iterator.GetString());
}

std::unique_ptr<views::LabelButton> CreateButton(
    views::Button::PressedCallback callback,
    std::u16string_view label,
    const std::u16string& name,
    int flex_order) {
  auto button =
      std::make_unique<views::LabelButton>(std::move(callback), label);
  button->SetBorder(views::NullBorder());
  button->SetPreferredSize(gfx::Size(kButtonSize, kButtonSize));
  button->SetHorizontalAlignment(gfx::ALIGN_CENTER);
  button->SetEnabledTextColors(kColorBraveVerticalTabNTBTextColor);
  button->SetTooltipText(name);
  button->GetViewAccessibility().SetName(name);
  button->SetProperty(
      views::kFlexBehaviorKey,
      views::FlexSpecification(views::MinimumFlexSizeRule::kPreferredSnapToZero,
                               views::MaximumFlexSizeRule::kPreferred)
          .WithOrder(flex_order));

  views::InstallRoundRectHighlightPathGenerator(button.get(), gfx::Insets(),
                                                kButtonRadius);
  views::InkDrop::Get(button.get())
      ->SetMode(views::InkDropHost::InkDropMode::ON);
  views::InkDrop::Get(button.get())
      ->SetBaseColor(kColorBraveVerticalTabNTBIconColor);
  return button;
}

std::unique_ptr<views::LabelButton> CreateSpaceButton(
    views::Button::PressedCallback callback,
    std::u16string_view label,
    const std::u16string& name,
    bool is_current) {
  auto button =
      CreateButton(std::move(callback), label, name,
                   is_current ? kCurrentSpaceOrder : kOtherSpaceOrder);
  // The current space is set apart by its background only, so spell it out for
  // screen readers.
  button->GetViewAccessibility().SetRole(ax::mojom::Role::kToggleButton);
  button->GetViewAccessibility().SetCheckedState(
      is_current ? ax::mojom::CheckedState::kTrue
                 : ax::mojom::CheckedState::kFalse);
  if (is_current) {
    button->SetBackground(views::CreateRoundedRectBackground(
        kColorBraveVerticalTabActiveBackground, kButtonRadius));
  }
  return button;
}

}  // namespace

SpacesBarView::State::State() = default;
SpacesBarView::State::State(State&&) = default;
SpacesBarView::State& SpacesBarView::State::operator=(State&&) = default;
SpacesBarView::State::~State() = default;
bool SpacesBarView::State::operator==(const State&) const = default;

// static
std::unique_ptr<SpacesBarView> SpacesBarView::MaybeCreate(
    BrowserWindowInterface* browser) {
  Profile* profile = browser->GetProfile();
  if (browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      profile->IsOffTheRecord() ||
      !flow_mode::IsEnabled(CHECK_DEREF(profile->GetPrefs()))) {
    return nullptr;
  }
  // Null when Flow mode was turned on after the profile was loaded.
  auto* service = WorkspaceServiceFactory::GetForProfile(profile);
  if (!service) {
    return nullptr;
  }
  return std::make_unique<SpacesBarView>(*browser, *service);
}

SpacesBarView::SpacesBarView(BrowserWindowInterface& browser,
                             WorkspaceService& service)
    : browser_(browser), service_(service) {
  SetLayoutManager(std::make_unique<views::FlexLayout>())
      ->SetOrientation(views::LayoutOrientation::kHorizontal)
      .SetCrossAxisAlignment(views::LayoutAlignment::kCenter)
      .SetInteriorMargin(gfx::Insets(kBarPadding))
      .SetCollapseMargins(true)
      .SetIgnoreDefaultMainAxisMargins(true)
      .SetDefault(views::kMarginsKey, gfx::Insets::VH(0, kButtonSpacing));
  // Never makes a vertical tab strip wider than it wants to be.
  SetProperty(
      views::kFlexBehaviorKey,
      views::FlexSpecification(views::LayoutOrientation::kVertical,
                               views::MinimumFlexSizeRule::kPreferred,
                               views::MaximumFlexSizeRule::kPreferred,
                               /*adjust_height_for_width=*/false,
                               views::MinimumFlexSizeRule::kScaleToZero));

  bubble_button_ = AddChildView(
      CreateButton(base::BindRepeating(&SpacesBarView::OnBubbleButtonPressed,
                                       base::Unretained(this)),
                   std::u16string_view(),
                   l10n_util::GetStringUTF16(IDS_ACCNAME_WORKSPACES_BUTTON),
                   kBubbleButtonOrder));
  bubble_button_->SetImageModel(
      views::Button::STATE_NORMAL,
      ui::ImageModel::FromVectorIcon(
          kLeoSpacesIcon, kColorBraveVerticalTabNTBIconColor, kIconSize));

  // Covers a space being shown in a window.
  workspaces_changed_subscription_ =
      service.RegisterWorkspacesChanged(base::BindRepeating(
          &SpacesBarView::ScheduleUpdate, base::Unretained(this)));
  // Covers spaces being created and deleted, which that doesn't always report.
  pref_change_registrar_.Init(browser.GetProfile()->GetPrefs());
  pref_change_registrar_.Add(kWorkspacesMetadataPref,
                             base::BindRepeating(&SpacesBarView::ScheduleUpdate,
                                                 base::Unretained(this)));

  state_ = ReadState();
  RebuildSpaceButtons();
}

SpacesBarView::~SpacesBarView() = default;

SpacesBarView::State SpacesBarView::ReadState() const {
  State state;
  for (WorkspaceMetadata& workspace : service_->ListWorkspaces()) {
    state.spaces.emplace_back(std::move(workspace.id),
                              std::move(workspace.name));
  }
  std::ranges::sort(state.spaces, [](const auto& a, const auto& b) {
    const int order = base::CompareCaseInsensitiveASCII(a.second, b.second);
    return order != 0 ? order < 0 : a.first < b.first;
  });
  state.current = service_->GetWorkspaceForWindow(browser_->GetSessionID());
  return state;
}

void SpacesBarView::ScheduleUpdate() {
  if (update_scheduled_) {
    return;
  }
  update_scheduled_ = true;
  base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(&SpacesBarView::Update, weak_factory_.GetWeakPtr()));
}

void SpacesBarView::Update() {
  update_scheduled_ = false;
  State state = ReadState();
  // Saving a space's tabs also lands here, without changing anything shown.
  if (state == state_) {
    return;
  }
  state_ = std::move(state);
  RebuildSpaceButtons();
}

void SpacesBarView::RebuildSpaceButtons() {
  // Cleared first, so no pointer in it is left dangling.
  std::vector<raw_ptr<views::LabelButton>> old_buttons =
      std::exchange(space_buttons_, {});
  while (!old_buttons.empty()) {
    views::LabelButton* button = old_buttons.back();
    old_buttons.pop_back();
    RemoveChildViewT(button);
  }

  space_buttons_.push_back(AddChildView(CreateSpaceButton(
      base::BindRepeating(&SpacesBarView::OnUnmanagedSpacePressed,
                          base::Unretained(this)),
      kUnmanagedSpaceLabel,
      l10n_util::GetStringUTF16(IDS_WORKSPACE_UNMANAGED_SPACE_NAME),
      /*is_current=*/!state_.current.has_value())));
  for (const auto& [id, name] : state_.spaces) {
    space_buttons_.push_back(AddChildView(
        CreateSpaceButton(base::BindRepeating(&SpacesBarView::OnSpacePressed,
                                              base::Unretained(this), id),
                          GetSpaceLabel(name), base::UTF8ToUTF16(name),
                          /*is_current=*/state_.current == id)));
  }
}

void SpacesBarView::OnBubbleButtonPressed() {
  // Created for every window that has spaces.
  CHECK_DEREF(WorkspacesBubbleController::From(base::to_address(browser_)))
      .ShowBubble(bubble_button_, base::to_address(browser_));
}

void SpacesBarView::OnUnmanagedSpacePressed() {
  service_->SwitchWindowToUnmanaged(base::to_address(browser_));
}

void SpacesBarView::OnSpacePressed(const base::Uuid& id) {
  // A space can only be in one window, so go to it if that is another one.
  if (service_->IsWorkspaceOnScreenElsewhere(id, browser_->GetSessionID())) {
    if (std::optional<SessionID> window_id =
            service_->GetWindowForWorkspace(id)) {
      if (auto* window = BrowserWindowInterface::FromSessionID(*window_id)) {
        window->GetWindow()->Activate();
      }
    }
    return;
  }
  service_->SwitchWindowToWorkspace(id, base::to_address(browser_));
}

BEGIN_METADATA(SpacesBarView)
END_METADATA

// Used by the chromium_src override of VerticalTabStripRegionView, which can't
// depend on this target.
std::unique_ptr<views::View> BraveMaybeCreateSpacesBar(
    BrowserWindowInterface* browser) {
  return SpacesBarView::MaybeCreate(browser);
}
