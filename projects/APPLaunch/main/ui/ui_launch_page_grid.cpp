/*
 * SPDX-License-Identifier: MIT
 */

#include "ui_launch_page.h"

#include "launch.h"
#include "keyboard_text_input.hpp"
#include "launcher_toast.h"
#include "model/lockscreen_wallpaper.hpp"
#include "lvgl/src/draw/lv_image_decoder_private.h"
#include "sample_log.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>

namespace {

constexpr int kGridIconSize = 42;

lv_obj_t *surface(lv_obj_t *parent, int x, int y, int width, int height,
                  unsigned color)
{
    auto *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_clear_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(object, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, width, height);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    return object;
}

lv_obj_t *caption(lv_obj_t *parent, const char *text, int x, int y, int width,
                  lv_text_align_t alignment)
{
    auto *label = lv_label_create(parent);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    lv_obj_set_style_text_color(label, lv_color_hex(0xEEF4FC), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_align(label, alignment, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_label_set_text(label, text);
    return label;
}

struct GridWallpaper
{
    std::vector<uint8_t> bytes;
    lv_image_dsc_t image{};
};

void add_grid_wallpaper(lv_obj_t *parent)
{
    const char *configured = std::getenv("ZERO_GRID_WALLPAPER");
    const auto home = lockscreen_wallpaper::home_directory();
    const std::string path = configured && *configured
        ? configured : home + "/.config/APPLaunch/grid-wallpaper.png";

    // Read through the native filesystem so absolute user paths also work
    // with an LVGL drive rooted in the installed application directory.
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto size = input.tellg();
    if (size < 24 || size > 512 * 1024) return;
    auto data = std::make_unique<GridWallpaper>();
    data->bytes.resize(static_cast<size_t>(size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char *>(data->bytes.data()), size)) return;

    constexpr std::array<uint8_t, 8> dimensions{0, 0, 1, 64, 0, 0, 0, 150};
    if (!std::equal(dimensions.begin(), dimensions.end(), data->bytes.begin() + 16))
        return;

    data->image.header.magic = LV_IMAGE_HEADER_MAGIC;
    data->image.header.cf = LV_COLOR_FORMAT_RAW_ALPHA;
    data->image.data = data->bytes.data();
    data->image.data_size = static_cast<uint32_t>(data->bytes.size());
    lv_image_header_t header{};
    if (lv_image_decoder_get_info(&data->image, &header) != LV_RESULT_OK ||
        header.w != 320 || header.h != 150)
        return;

    auto *wallpaper = lv_image_create(parent);
    lv_image_set_src(wallpaper, &data->image);
    lv_obj_set_style_image_recolor(wallpaper, lv_color_black(), 0);
    lv_obj_set_style_image_recolor_opa(wallpaper, LV_OPA_50, 0);
    lv_obj_clear_flag(wallpaper, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(wallpaper, [](lv_event_t *event) {
        auto *owned = static_cast<GridWallpaper *>(lv_event_get_user_data(event));
        lv_image_cache_drop(&owned->image);
        delete owned;
    }, LV_EVENT_DELETE, data.release());
}

std::string lower_ascii(std::string text)
{
    for (char &character : text) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    return text;
}

} // namespace

void UILaunchPage::create_grid(lv_obj_t *parent)
{
    if (!parent) return;
    grid_preferences_ = launcher_ui::grid_preferences::load();
    style_grid_status_bar();
    grid_ = surface(parent, 0, 0, 320, 150, 0x121923);
    lv_obj_set_style_bg_grad_color(grid_, lv_color_hex(0x080B11), 0);
    lv_obj_set_style_bg_grad_dir(grid_, LV_GRAD_DIR_VER, 0);
    add_grid_wallpaper(grid_);

    auto *bar = surface(grid_, 0, 0, 320, 34, 0x111823);
    lv_obj_set_style_bg_grad_color(bar, lv_color_hex(0x080D15), 0);
    lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_VER, 0);
    grid_prompt_ = caption(bar, "Applications", 9, 2, 216, LV_TEXT_ALIGN_LEFT);
    grid_page_label_ = caption(bar, "", 276, 2, 35, LV_TEXT_ALIGN_RIGHT);
    auto *search = caption(bar, "/ Search", 218, 2, 54, LV_TEXT_ALIGN_RIGHT);
    lv_obj_add_flag(search, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(search, on_grid_search_clicked, LV_EVENT_CLICKED, this);
    surface(bar, 0, 15, 320, 1, 0x344351);

    constexpr std::array names{"Frequent", "All", "Favorites", "Downloads"};
    for (size_t index = 0; index < names.size(); ++index) {
        auto *tab = surface(bar, static_cast<int>(index * 80), 16, 80, 18, 0x243D55);
        lv_obj_add_flag(tab, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(tab, on_grid_tab_clicked, LV_EVENT_CLICKED, this);
        caption(tab, names[index], 0, 3, 80, LV_TEXT_ALIGN_CENTER);
        grid_tabs_[index] = tab;
    }
    grid_empty_ = caption(grid_, "", 9, 83, 302, LV_TEXT_ALIGN_CENTER);

    for (size_t slot = 0; slot < grid_tiles_.size(); ++slot) {
        auto &tile = grid_tiles_[slot];
        const int x = 2 + 64 * static_cast<int>(slot % kGridColumns);
        const int y = 35 + 57 * static_cast<int>(slot / kGridColumns);
        tile.card = surface(grid_, x, y, 60, 57, 0x1B344D);
        lv_obj_set_style_radius(tile.card, 5, 0);
        lv_obj_set_style_border_width(tile.card, 1, 0);
        lv_obj_set_style_border_color(tile.card, lv_color_hex(0x86CAFF), 0);
        lv_obj_set_style_pad_all(tile.card, 0, 0);
        lv_obj_add_flag(tile.card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(tile.card, on_grid_clicked, LV_EVENT_CLICKED, this);

        auto *frame = surface(tile.card, 7, 0, 44, 44, 0x7B93AA);
        lv_obj_set_style_bg_opa(frame, LV_OPA_60, 0);
        lv_obj_set_style_bg_grad_color(frame, lv_color_hex(0x0B1119), 0);
        lv_obj_set_style_bg_main_stop(frame, 0, 0);
        lv_obj_set_style_bg_grad_stop(frame, 155, 0);
        lv_obj_set_style_bg_grad_dir(frame, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_radius(frame, 6, 0);
        lv_obj_set_style_border_width(frame, 1, 0);
        lv_obj_set_style_border_color(frame, lv_color_hex(0xB6CFEB), 0);
        lv_obj_set_style_border_opa(frame, LV_OPA_50, 0);
        lv_obj_set_style_pad_all(frame, 0, 0);
        tile.icon = lv_image_create(frame);
        lv_obj_set_size(tile.icon, kGridIconSize, kGridIconSize);
        lv_obj_center(tile.icon);
        tile.title = caption(tile.card, "", 0, 44, 58, LV_TEXT_ALIGN_CENTER);
        lv_obj_set_height(tile.title, lv_font_get_line_height(&lv_font_montserrat_10));
    }

    refresh_grid();
}

void UILaunchPage::style_grid_status_bar()
{
    auto *title = top_bar_component("cp0.title");
    auto *clock = top_bar_component("cp0.time");
    auto *battery = top_bar_component("cp0.battery");
    if (!title || !title->obj() || !clock || !clock->obj() || !battery || !battery->obj())
        return;

    auto *bar = lv_obj_get_parent(title->obj());
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x2B3746), 0);
    lv_obj_set_style_bg_grad_color(bar, lv_color_hex(0x121923), 0);
    lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_color(bar, lv_color_hex(0x435467), 0);

    if (auto *label = lv_obj_get_child(title->obj(), 0))
        lv_obj_set_style_text_color(label, lv_color_hex(0xDCE7F4), 0);
    lv_obj_add_flag(clock->obj(), LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(clock->obj(), LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_image_src(clock->obj(), nullptr, 0);

    auto *badge = battery->obj();
    lv_obj_set_style_bg_image_src(badge, nullptr, 0);
    lv_obj_set_style_bg_color(badge, lv_color_hex(0x192430), 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(badge, 3, 0);
    lv_obj_set_style_outline_width(badge, 1, 0);
    lv_obj_set_style_outline_pad(badge, -1, 0);
    lv_obj_set_style_outline_color(badge, lv_color_hex(0x77899C), 0);
}

void UILaunchPage::refresh_grid()
{
    const size_t count = launch_->app_count();
    const auto query = lower_ascii(grid_query_);
    const auto launches = [this](size_t index) {
        const auto &key = launch_->app_at_index(static_cast<int>(index))->catalog_key;
        const auto entry = grid_preferences_.find(key);
        return entry == grid_preferences_.end() ? 0u : entry->second.launches;
    };

    grid_apps_.clear();
    for (size_t index = 0; index < count; ++index) {
        const app *item = launch_->app_at_index(static_cast<int>(index));
        if (grid_search_active_) {
            if (lower_ascii(item->Name).find(query) != std::string::npos)
                grid_apps_.push_back(index);
            continue;
        }
        switch (grid_category_) {
        case GridCategory::All: grid_apps_.push_back(index); break;
        case GridCategory::Favorites: {
            const auto entry = grid_preferences_.find(item->catalog_key);
            if (entry != grid_preferences_.end() && entry->second.favorite)
                grid_apps_.push_back(index);
            break;
        }
        case GridCategory::Frequent:
            if (launches(index)) grid_apps_.push_back(index);
            break;
        case GridCategory::Downloads:
            if (item->origin == LauncherAppOrigin::StoreInstalled) grid_apps_.push_back(index);
            break;
        }
    }

    if (!grid_search_active_ && grid_category_ == GridCategory::Frequent) {
        std::stable_sort(grid_apps_.begin(), grid_apps_.end(),
                         [&](size_t left, size_t right) { return launches(left) > launches(right); });
    }

    auto selected = std::find(grid_apps_.begin(), grid_apps_.end(), launch_->current_app_index());
    if (selected == grid_apps_.end() && !grid_apps_.empty()) {
        selected = grid_apps_.begin();
        launch_->select_app(*selected);
    }
    const size_t current = static_cast<size_t>(selected - grid_apps_.begin());
    const size_t first = current / kGridCapacity * kGridCapacity;
    lv_label_set_text_fmt(grid_page_label_, "%u / %u",
                          static_cast<unsigned>(grid_apps_.empty() ? 0 : first / kGridCapacity + 1),
                          static_cast<unsigned>((grid_apps_.size() + kGridCapacity - 1) / kGridCapacity));
    if (grid_search_active_)
        lv_label_set_text_fmt(grid_prompt_, "Find: %s", grid_query_.c_str());
    else
        lv_label_set_text(grid_prompt_, "Applications");

    for (size_t index = 0; index < grid_tabs_.size(); ++index) {
        const bool active = !grid_search_active_ && index == static_cast<size_t>(grid_category_);
        auto *tab = grid_tabs_[index];
        lv_obj_set_style_bg_opa(tab, active ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_outline_width(tab, active && grid_tabs_focused_ ? 1 : 0, 0);
        lv_obj_set_style_outline_color(tab, lv_color_hex(0x86CAFF), 0);
        lv_obj_set_style_outline_pad(tab, -1, 0);
    }

    const char *empty = "No applications";
    if (grid_search_active_) empty = "No matches";
    else if (grid_category_ == GridCategory::Frequent) empty = "Open an app to build this list";
    else if (grid_category_ == GridCategory::Favorites) empty = "Ctrl+D to add a favorite";
    else if (grid_category_ == GridCategory::Downloads) empty = "No downloaded apps";
    lv_label_set_text(grid_empty_, grid_apps_.empty() ? empty : "");

    for (size_t slot = 0; slot < grid_tiles_.size(); ++slot) {
        auto &tile = grid_tiles_[slot];
        const size_t position = first + slot;
        if (position >= grid_apps_.size()) {
            lv_obj_add_flag(tile.card, LV_OBJ_FLAG_HIDDEN);
            lv_image_set_src(tile.icon, nullptr);
            continue;
        }
        const app *item = launch_->app_at_index(static_cast<int>(grid_apps_[position]));
        lv_image_set_src(tile.icon, home_icon_pool_.find(item->Icon, kGridIconSize));
        lv_image_set_inner_align(tile.icon, LV_IMAGE_ALIGN_CONTAIN);
        lv_label_set_text(tile.title, item->Name.c_str());
        lv_obj_clear_flag(tile.card, LV_OBJ_FLAG_HIDDEN);
        const auto focus = position == current && !grid_tabs_focused_ ? LV_OPA_COVER : LV_OPA_TRANSP;
        lv_obj_set_style_bg_opa(tile.card, focus, 0);
        lv_obj_set_style_border_opa(tile.card, focus, 0);
    }
}

void UILaunchPage::move_grid_selection(int delta, bool allow_tab_focus)
{
    const auto selected = std::find(grid_apps_.begin(), grid_apps_.end(), launch_->current_app_index());
    const auto current = static_cast<int>(selected - grid_apps_.begin());
    const bool above_first_row = delta == -static_cast<int>(kGridColumns) &&
        (selected == grid_apps_.end() || current < kGridColumns);
    if (!grid_search_active_ && above_first_row) {
        if (allow_tab_focus) {
            grid_tabs_focused_ = true;
            refresh_grid();
        }
        return;
    }
    if (selected == grid_apps_.end()) return;
    const auto last = static_cast<int>(grid_apps_.size() - 1);
    const int next = std::clamp(current + delta, 0, last);
    if (current == next) return;
    launch_->select_app(grid_apps_[next]);
    refresh_grid();
}

void UILaunchPage::set_grid_search(bool enabled)
{
    if (enabled == grid_search_active_) return;
    grid_search_active_ = enabled;
    grid_query_.clear();
    if (enabled) {
        grid_tabs_focused_ = false;
        grid_previous_context_ = cp0_keyboard_get_input_context();
        grid_previous_intercept_ = cp0_keyboard_get_lvgl_keypad_intercept();
        cp0_keyboard_set_input_context(KBD_INPUT_CONTEXT_TEXT);
        cp0_keyboard_set_lvgl_keypad_intercept(1);
    } else {
        cp0_keyboard_set_input_context(grid_previous_context_);
        cp0_keyboard_set_lvgl_keypad_intercept(grid_previous_intercept_);
    }
    refresh_grid();
}

void UILaunchPage::change_grid_category(GridCategory category)
{
    grid_category_ = category;
    set_grid_search(false);
    refresh_grid();
}

void UILaunchPage::toggle_grid_favorite()
{
    if (grid_apps_.empty()) return;
    const app *item = launch_->app_at_index(static_cast<int>(launch_->current_app_index()));
    namespace preferences = launcher_ui::grid_preferences;
    if (!preferences::update(grid_preferences_, item->catalog_key, preferences::Change::ToggleFavorite)) {
        launcher_toast().show("Could not save favorite");
        return;
    }
    const auto entry = grid_preferences_.find(item->catalog_key);
    const bool favorite = entry != grid_preferences_.end() && entry->second.favorite;
    launcher_toast().show(favorite ? "Added to Favorites" : "Removed from Favorites");
    refresh_grid();
}

void UILaunchPage::open_grid_selection()
{
    if (grid_apps_.empty()) return;
    const app *item = launch_->app_at_index(static_cast<int>(launch_->current_app_index()));
    namespace preferences = launcher_ui::grid_preferences;
    if (!preferences::update(grid_preferences_, item->catalog_key, preferences::Change::RecordLaunch))
        SLOGW("[HOME] could not save grid launch history");
    if (grid_search_active_) change_grid_category(GridCategory::All);
    launch_selected_app();
}

void UILaunchPage::handle_grid_key(const key_item &key)
{
    const uint32_t raw = key.key_code;
    if (key.key_state == KBD_KEY_RELEASED) {
        if (raw == KEY_ENTER || raw == KEY_KPENTER) {
            if (grid_tabs_focused_) {
                if (!grid_apps_.empty()) {
                    grid_tabs_focused_ = false;
                    refresh_grid();
                }
            } else {
                open_grid_selection();
            }
        }
        return;
    }
    if (grid_search_active_) {
        if (raw == KEY_ESC) {
            set_grid_search(false);
            return;
        }
        if (raw == KEY_UP || raw == KEY_DOWN || raw == KEY_LEFT || raw == KEY_RIGHT) {
            const int delta = raw == KEY_UP ? -static_cast<int>(kGridColumns) :
                              raw == KEY_DOWN ? static_cast<int>(kGridColumns) : raw == KEY_LEFT ? -1 : 1;
            move_grid_selection(delta);
            return;
        }
        using namespace launcher_ui::text_input;
        const bool changed = raw == KEY_BACKSPACE ? erase_last_codepoint(grid_query_) :
            !(key.mods & KBD_MOD_CTRL) && append_limited(grid_query_, key_text(raw, &key), 64);
        if (changed) refresh_grid();
        return;
    }

    if (key.key_state == KBD_KEY_PRESSED) {
        if (raw == KEY_SLASH) {
            set_grid_search(true);
            return;
        }
        if (raw == KEY_TAB) {
            const unsigned step = key.mods & KBD_MOD_SHIFT ? 3 : 1;
            change_grid_category(static_cast<GridCategory>((static_cast<unsigned>(grid_category_) + step) % 4));
            return;
        }
        if (raw == KEY_D && (key.mods & KBD_MOD_CTRL) && !grid_tabs_focused_) {
            toggle_grid_favorite();
            return;
        }
    }

    const uint32_t code = key.semantic_key ? key.semantic_key : raw;
    if (grid_tabs_focused_) {
        const auto category = static_cast<int>(grid_category_);
        const auto last = static_cast<int>(grid_tabs_.size() - 1);
        if ((code == KEY_Z || code == KEY_LEFT) && category > 0) {
            change_grid_category(static_cast<GridCategory>(category - 1));
        } else if ((code == KEY_C || code == KEY_RIGHT) && category < last) {
            change_grid_category(static_cast<GridCategory>(category + 1));
        } else if ((code == KEY_X || code == KEY_DOWN) &&
                   key.key_state == KBD_KEY_PRESSED && !grid_apps_.empty()) {
            grid_tabs_focused_ = false;
            refresh_grid();
        }
        return;
    }
    switch (code) {
    case KEY_Z: case KEY_LEFT: move_grid_selection(-1); break;
    case KEY_C: case KEY_RIGHT: move_grid_selection(1); break;
    case KEY_F:
    case KEY_UP:
        move_grid_selection(-static_cast<int>(kGridColumns), key.key_state == KBD_KEY_PRESSED);
        break;
    case KEY_X:
    case KEY_DOWN:
        if (key.key_state == KBD_KEY_PRESSED) move_grid_selection(static_cast<int>(kGridColumns));
        break;
    default: break;
    }
}

void UILaunchPage::on_grid_tab_clicked(lv_event_t *event) noexcept
{
    try {
        auto *page = static_cast<UILaunchPage *>(lv_event_get_user_data(event));
        const auto tab = std::find(page->grid_tabs_.begin(), page->grid_tabs_.end(),
                                   lv_event_get_current_target(event));
        if (tab != page->grid_tabs_.end()) {
            page->change_grid_category(static_cast<GridCategory>(tab - page->grid_tabs_.begin()));
            page->grid_tabs_focused_ = true;
            page->refresh_grid();
        }
    } catch (...) {
    }
}

void UILaunchPage::on_grid_search_clicked(lv_event_t *event) noexcept
{
    try {
        auto *page = static_cast<UILaunchPage *>(lv_event_get_user_data(event));
        page->set_grid_search(!page->grid_search_active_);
    } catch (...) {
    }
}

void UILaunchPage::on_grid_clicked(lv_event_t *event) noexcept
{
    try {
        auto *page = static_cast<UILaunchPage *>(lv_event_get_user_data(event));
        auto *card = lv_event_get_current_target(event);
        const auto selected = std::find(page->grid_apps_.begin(), page->grid_apps_.end(),
                                        page->launch_->current_app_index());
        const size_t first = (selected - page->grid_apps_.begin()) / kGridCapacity * kGridCapacity;
        for (size_t slot = 0; slot < page->grid_tiles_.size(); ++slot) {
            if (page->grid_tiles_[slot].card != card || first + slot >= page->grid_apps_.size()) continue;
            page->grid_tabs_focused_ = false;
            page->launch_->select_app(page->grid_apps_[first + slot]);
            page->open_grid_selection();
            return;
        }
    } catch (...) {
    }
}
