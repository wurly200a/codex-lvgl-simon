#include "ui.hpp"
#include "esp_lvgl_port.h"  // added
#include "esp_random.h"
#include "colorbars.hpp"
using std::string; using std::vector;

static const int kPanelInputMap[4] = {1, 0, 3, 2};

static inline std::string to_safe_text(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    const size_t maxlen = 80;
    size_t count = 0;
    for (unsigned char c : in) {
        if (count >= maxlen) break;
        if (c >= 0x20 && c <= 0x7E) out.push_back((char)c);
        else out.push_back('?');
        ++count;
    }
    return out;
}

void Ui::build() {
    lvgl_port_lock(0);

    lv_obj_t* scr = lv_screen_active();

    lv_obj_set_style_text_font(scr, &lv_font_montserrat_14, 0);
    lv_obj_set_style_bg_color(scr, lv_color_white(), 0);

    status_lbl_ = lv_label_create(scr);
    lv_obj_set_style_text_color(status_lbl_, lv_color_black(), 0);
    lv_label_set_text(status_lbl_, "READY");
    lv_obj_align(status_lbl_, LV_ALIGN_TOP_MID, 0, 8);

    list_cont_ = lv_obj_create(scr);
    lv_obj_remove_style_all(list_cont_);
    lv_obj_set_size(list_cont_, lv_pct(92), lv_pct(65));
    lv_obj_align(list_cont_, LV_ALIGN_TOP_MID, 0, 32);
    lv_obj_set_style_pad_all(list_cont_, 6, 0);
    lv_obj_set_style_pad_gap(list_cont_, 6, 0);
    lv_obj_set_style_bg_color(list_cont_, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(list_cont_, LV_OPA_COVER, 0);
    lv_obj_set_layout(list_cont_, LV_LAYOUT_GRID);

    static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    lv_obj_set_grid_dsc_array(list_cont_, col_dsc, row_dsc);

    const lv_palette_t panel_palettes[4] = {
        LV_PALETTE_RED,
        LV_PALETTE_GREEN,
        LV_PALETTE_BLUE,
        LV_PALETTE_YELLOW
    };

    for (int i = 0; i < 4; ++i) {
        panel_colors_[i] = lv_palette_main(panel_palettes[i]);
        panel_highlight_colors_[i] = lv_palette_lighten(panel_palettes[i], 2);
        lv_obj_t* panel = lv_obj_create(list_cont_);
        lv_obj_remove_style_all(panel);
        lv_obj_set_style_bg_color(panel, panel_colors_[i], 0);
        lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(panel, 8, 0);
        lv_obj_set_grid_cell(panel,
                             LV_GRID_ALIGN_STRETCH, i % 2, 1,
                             LV_GRID_ALIGN_STRETCH, i / 2, 1);
        lv_obj_add_flag(panel, LV_OBJ_FLAG_CLICKABLE);
        auto* pdata = new PanelData{this, i};
        lv_obj_add_event_cb(panel, &Ui::panel_event_cb, LV_EVENT_ALL, pdata);
        panels_[i] = panel;
    }

    btn_ok_ = lv_button_create(scr);
    lv_obj_set_size(btn_ok_, 120, 40);
    lv_obj_align(btn_ok_, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(btn_ok_, lv_palette_main(LV_PALETTE_BLUE), 0);
    lv_obj_add_event_cb(btn_ok_, &Ui::ok_btn_event_cb, LV_EVENT_CLICKED, this);
    lv_obj_t* btn_lbl = lv_label_create(btn_ok_);
    lv_obj_set_style_text_color(btn_lbl, lv_color_white(), 0);
    lv_label_set_text(btn_lbl, "START");
    lv_obj_center(btn_lbl);

    lvgl_port_unlock();
}

void Ui::show_file_list(const vector<string>& files) {
    if (!list_cont_) return;
    lvgl_port_lock(0);
    // Clear previous children safely
    lv_obj_clean(list_cont_);
    if (files.empty()) {
        lv_obj_t* lbl = lv_label_create(list_cont_);
        lv_label_set_text(lbl, "(No files)" );
    } else {
        const size_t max_items = 128;
        size_t shown = 0;
        for (const auto& name : files) {
            if (shown >= max_items) break;
            lv_obj_t* row = lv_button_create(list_cont_);
            lv_obj_remove_style_all(row);
            lv_obj_set_style_bg_opa(row, LV_OPA_0, 0);
            lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);

            lv_obj_t* lbl = lv_label_create(row);
            std::string safe = to_safe_text(name);
            lv_label_set_text(lbl, safe.c_str());
            lv_obj_set_style_text_color(lbl, lv_color_black(), 0);
            // Make row clickable and attach data + handler
            lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
            auto* data = new RowData{this, name};
            lv_obj_add_event_cb(row, &Ui::row_event_cb, LV_EVENT_ALL, data);
            ++shown;
        }
        if (files.size() > max_items) {
            lv_obj_t* more = lv_label_create(list_cont_);
            char buf[48];
            size_t rem = files.size() - max_items;
            lv_snprintf(buf, sizeof(buf), "+%u more...", (unsigned)rem);
            lv_label_set_text(more, buf);
        }
    }
    lvgl_port_unlock();
}

void Ui::show_file_list_from_lvgl(const vector<string>& files) {
    if (!list_cont_) return;
    // Hide container during rebuild to avoid redraw during deletion
    lv_obj_add_flag(list_cont_, LV_OBJ_FLAG_HIDDEN);
    // Clear previous children safely
    lv_obj_clean(list_cont_);
    if (files.empty()) {
        lv_obj_t* lbl = lv_label_create(list_cont_);
        lv_label_set_text(lbl, "(No files)" );
    } else {
        const size_t max_items = 128;
        size_t shown = 0;
        for (const auto& name : files) {
            if (shown >= max_items) break;
            lv_obj_t* row = lv_button_create(list_cont_);
            lv_obj_remove_style_all(row);
            lv_obj_set_style_bg_opa(row, LV_OPA_0, 0);
            lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);

            lv_obj_t* lbl = lv_label_create(row);
            std::string safe = to_safe_text(name);
            lv_label_set_text(lbl, safe.c_str());
            lv_obj_set_style_text_color(lbl, lv_color_black(), 0);
            // Make row clickable and attach data + handler
            lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
            auto* data = new RowData{this, name};
            lv_obj_add_event_cb(row, &Ui::row_event_cb, LV_EVENT_ALL, data);
            ++shown;
        }
        if (files.size() > max_items) {
            lv_obj_t* more = lv_label_create(list_cont_);
            char buf[48];
            size_t rem = files.size() - max_items;
            lv_snprintf(buf, sizeof(buf), "+%u more...", (unsigned)rem);
            lv_label_set_text(more, buf);
        }
    }
    // Show and reset scroll
    lv_obj_clear_flag(list_cont_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_scroll_to_y(list_cont_, 0, LV_ANIM_OFF);
}

void Ui::row_event_cb(lv_event_t* e) {
    auto code = lv_event_get_code(e);
    auto* data = static_cast<RowData*>(lv_event_get_user_data(e));
    if (!data || !data->self) return;
    if (code == LV_EVENT_CLICKED) {
        lv_obj_t* target = (lv_obj_t*)lv_event_get_target(e);
        data->self->set_row_selected(target, data->name);
    } else if (code == LV_EVENT_DELETE) {
        delete data;
    }
}

void Ui::ok_btn_event_cb(lv_event_t* e) {
    Ui* self = static_cast<Ui*>(lv_event_get_user_data(e));
    if (!self) return;
    self->start_demo_sequence();
}

void Ui::panel_event_cb(lv_event_t* e) {
    auto code = lv_event_get_code(e);
    auto* data = static_cast<PanelData*>(lv_event_get_user_data(e));
    if (!data || !data->self) return;
    if (code == LV_EVENT_CLICKED) {
        data->self->handle_panel_tap(data->index);
    } else if (code == LV_EVENT_DELETE) {
        delete data;
    }
}

void Ui::set_row_selected(lv_obj_t* row, const std::string& name) {
    // Clear previous selection visuals
    if (selected_row_) {
        // reset bg
        lv_obj_set_style_bg_opa(selected_row_, LV_OPA_0, 0);
        // set label text color to black
        lv_obj_t* lbl = lv_obj_get_child(selected_row_, 0);
        if (lbl) lv_obj_set_style_text_color(lbl, lv_color_black(), 0);
    }
    selected_row_ = row;
    selected_name_ = name;
    if (selected_row_) {
        lv_obj_set_style_bg_color(selected_row_, lv_palette_main(LV_PALETTE_BLUE), 0);
        lv_obj_set_style_bg_opa(selected_row_, LV_OPA_COVER, 0);
        lv_obj_t* lbl = lv_obj_get_child(selected_row_, 0);
        if (lbl) lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
    }
}

void Ui::clear_row_selected() {
    if (selected_row_) {
        lv_obj_set_style_bg_opa(selected_row_, LV_OPA_0, 0);
        lv_obj_t* lbl = lv_obj_get_child(selected_row_, 0);
        if (lbl) lv_obj_set_style_text_color(lbl, lv_color_black(), 0);
        selected_row_ = nullptr;
    }
    selected_name_.clear();
}

void Ui::start_demo_sequence() {
    if (demo_timer_) return;
    for (size_t i = 0; i < demo_seq_.size(); ++i) {
        demo_seq_[i] = esp_random() % panels_.size();
    }
    demo_phase_ = 0;
    input_index_ = 0;
    state_ = GameState::Showing;
    for (size_t i = 0; i < panels_.size(); ++i) {
        set_panel_highlight(static_cast<int>(i), false);
    }
    if (status_lbl_) lv_label_set_text(status_lbl_, "SHOW");
    if (btn_ok_) lv_obj_add_state(btn_ok_, LV_STATE_DISABLED);
    demo_timer_ = lv_timer_create(&Ui::demo_timer_cb, 500, this);
    lv_timer_ready(demo_timer_);
}

void Ui::stop_demo_sequence() {
    if (demo_timer_) {
        lv_timer_del(demo_timer_);
        demo_timer_ = nullptr;
    }
    demo_phase_ = 0;
    state_ = GameState::Input;
    if (status_lbl_) lv_label_set_text(status_lbl_, "GO");
    if (btn_ok_) lv_obj_clear_state(btn_ok_, LV_STATE_DISABLED);
}

void Ui::demo_timer_cb(lv_timer_t* t) {
    Ui* self = static_cast<Ui*>(lv_timer_get_user_data(t));
    if (!self) return;

    const int total_phases = static_cast<int>(self->demo_seq_.size()) * 2;
    if (self->demo_phase_ >= total_phases) {
        self->stop_demo_sequence();
        return;
    }

    const int seq_index = self->demo_phase_ / 2;
    const bool highlight = (self->demo_phase_ % 2) == 0;
    const int panel_index = self->demo_seq_[seq_index];
    self->set_panel_highlight(panel_index, highlight);
    self->demo_phase_++;
}

void Ui::set_panel_highlight(int index, bool on) {
    if (index < 0 || index >= static_cast<int>(panels_.size())) return;
    lv_obj_t* panel = panels_[index];
    if (!panel) return;
    lv_color_t color = on ? panel_highlight_colors_[index] : panel_colors_[index];
    lv_obj_set_style_bg_color(panel, color, 0);
}

void Ui::handle_panel_tap(int index) {
    if (state_ != GameState::Input) return;
    if (index < 0 || index >= static_cast<int>(panels_.size())) return;
    if (input_index_ >= static_cast<int>(demo_seq_.size())) return;

    const int logical_index = kPanelInputMap[index];
    if (logical_index == demo_seq_[input_index_]) {
        input_index_++;
        if (input_index_ >= static_cast<int>(demo_seq_.size())) {
            state_ = GameState::Result;
            if (status_lbl_) lv_label_set_text(status_lbl_, "OK");
        }
    } else {
        state_ = GameState::Result;
        if (status_lbl_) lv_label_set_text(status_lbl_, "MISS");
    }
}
