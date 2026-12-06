/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <map>
#include <string>

namespace launcher_ui::grid_preferences {

struct Entry
{
    bool favorite = false;
    unsigned launches = 0;
};

using Entries = std::map<std::string, Entry>;

enum class Change { ToggleFavorite, RecordLaunch };

Entries load();
bool update(Entries &current, const std::string &key, Change change);

} // namespace launcher_ui::grid_preferences
