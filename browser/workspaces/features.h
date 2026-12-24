/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_WORKSPACES_FEATURES_H_
#define BRAVE_BROWSER_WORKSPACES_FEATURES_H_

#include "base/feature_list.h"

class PrefService;

namespace features {

BASE_DECLARE_FEATURE(kWorkspaces);

// Whether a profile with `prefs` has workspaces, either through the feature or
// because its user turned Flow mode on. Can change while the browser runs, but
// WorkspaceService is only created at profile startup.
bool IsWorkspacesEnabled(const PrefService& prefs);

}  // namespace features

#endif  // BRAVE_BROWSER_WORKSPACES_FEATURES_H_
