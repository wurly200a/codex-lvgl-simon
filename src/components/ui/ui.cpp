#include "ui.hpp"
#include "esp_lvgl_port.h"  // added
#include "colorbars.hpp"
#include "esp_random.h"
using std::string; using std::vector;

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

    lv_obj_t* title = lv_label_create(scr);
    lv_obj_set_style_text_color(title, lv_color_black(), 0);
    lv_label_set_text(title, "SIMON");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 6);

    status_lbl_ = lv_label_create(scr);
    lv_obj_set_style_text_color(status_lbl_, lv_color_black(), 0);
    lv_label_set_text(status_lbl_, "STATUS: READY");
    lv_obj_align(status_lbl_, LV_ALIGN_TOP_MID, 0, 26);

    list_cont_ = lv_obj_create(scr);
    lv_obj_remove_style_all(list_cont_);
    lv_obj_set_size(list_cont_, lv_pct(90), lv_pct(60));
    lv_obj_align(list_cont_, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_bg_opa(list_cont_, LV_OPA_0, 0);
    lv_obj_set_style_pad_all(list_cont_, 6, 0);

    static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    lv_obj_set_layout(list_cont_, LV_LAYOUT_GRID);
    lv_obj_set_grid_dsc_array(list_cont_, col_dsc, row_dsc);

    for (int i = 0; i < 4; ++i) {
        lv_obj_t* panel = lv_button_create(list_cont_);
        lv_obj_set_style_bg_color(panel, lv_palette_main(panel_palettes_[i]), 0);
        lv_obj_set_style_radius(panel, 10, 0);
        lv_obj_set_grid_cell(panel, LV_GRID_ALIGN_STRETCH, i % 2, 1,
                             LV_GRID_ALIGN_STRETCH, i / 2, 1);
        lv_obj_add_event_cb(panel, &Ui::panel_event_cb, LV_EVENT_CLICKED, this);
        panels_[i] = panel;
    }

    btn_ok_ = lv_button_create(scr);
    lv_obj_set_size(btn_ok_, 140, 44);
    lv_obj_align(btn_ok_, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(btn_ok_, lv_palette_main(LV_PALETTE_BLUE), 0);
    lv_obj_add_event_cb(btn_ok_, &Ui::ok_btn_event_cb, LV_EVENT_CLICKED, this);
    btn_ok_lbl_ = lv_label_create(btn_ok_);
    lv_obj_set_style_text_color(btn_ok_lbl_, lv_color_white(), 0);
    lv_label_set_text(btn_ok_lbl_, "START");
    lv_obj_center(btn_ok_lbl_);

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
    self->start_sequence();
}

void Ui::panel_event_cb(lv_event_t* e) {
    Ui* self = static_cast<Ui*>(lv_event_get_user_data(e));
    if (!self || !self->accepting_input_) return;
    lv_obj_t* target = static_cast<lv_obj_t*>(lv_event_get_target(e));
    int idx = -1;
    for (int i = 0; i < kPanelCount; ++i) {
        if (self->panels_[i] == target) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return;
    if (self->sequence_[self->input_index_] == static_cast<uint8_t>(idx)) {
        self->input_index_++;
        if (self->input_index_ >= kSeqLen) {
            self->accepting_input_ = false;
            lv_label_set_text(self->status_lbl_, "STATUS: OK");
        }
    } else {
        self->accepting_input_ = false;
        lv_label_set_text(self->status_lbl_, "STATUS: MISS");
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

void Ui::start_sequence() {
    if (showing_) return;
    accepting_input_ = false;
    showing_ = true;
    show_index_ = 0;
    flash_on_ = false;
    input_index_ = 0;
    for (int i = 0; i < kSeqLen; ++i) {
        sequence_[i] = static_cast<uint8_t>(esp_random() % kPanelCount);
    }
    lv_label_set_text(status_lbl_, "STATUS: WATCH");
    lv_obj_add_state(btn_ok_, LV_STATE_DISABLED);
    if (seq_timer_) {
        lv_timer_del(seq_timer_);
        seq_timer_ = nullptr;
    }
    seq_timer_ = lv_timer_create(&Ui::seq_timer_cb, 350, this);
}

void Ui::stop_sequence() {
    if (seq_timer_) {
        lv_timer_del(seq_timer_);
        seq_timer_ = nullptr;
    }
    for (int i = 0; i < kPanelCount; ++i) {
        if (panels_[i]) {
            lv_obj_set_style_bg_color(panels_[i], lv_palette_main(panel_palettes_[i]), 0);
        }
    }
    lv_obj_clear_state(btn_ok_, LV_STATE_DISABLED);
    lv_label_set_text(status_lbl_, "STATUS: GO");
    accepting_input_ = true;
    showing_ = false;
}

void Ui::seq_timer_cb(lv_timer_t* timer) {
    Ui* self = static_cast<Ui*>(lv_timer_get_user_data(timer));
    if (!self) return;
    if (self->show_index_ >= kSeqLen) {
        self->stop_sequence();
        return;
    }
    uint8_t idx = self->sequence_[self->show_index_];
    if (idx >= kPanelCount || !self->panels_[idx]) {
        self->stop_sequence();
        return;
    }
    if (!self->flash_on_) {
        lv_color_t bright = lv_palette_lighten(self->panel_palettes_[idx], 2);
        lv_obj_set_style_bg_color(self->panels_[idx], bright, 0);
        self->flash_on_ = true;
    } else {
        lv_obj_set_style_bg_color(self->panels_[idx],
                                  lv_palette_main(self->panel_palettes_[idx]), 0);
        self->flash_on_ = false;
        self->show_index_++;
    }
}
