
#pragma once
#include "lvgl.h"
#include <vector>
#include <string>
#include <functional>

class Ui {
public:
    explicit Ui(lv_display_t* disp) : disp_(disp) {}
    void build();
    void show_file_list(const std::vector<std::string>& files);
    // Call this only from LVGL thread (e.g., via lv_async_call)
    void show_file_list_from_lvgl(const std::vector<std::string>& files);

    // Set callback invoked when user presses OK (play request)
    void set_on_play_request(std::function<void(const std::string&)> cb) { on_play_request_ = std::move(cb); }
    // Currently selected filename (empty if none)
    const std::string& selected_name() const { return selected_name_; }
private:
    static constexpr int kPanelCount = 4;
    static constexpr int kSeqLen = 3;
    lv_display_t* disp_ = nullptr;
    lv_obj_t* list_cont_ = nullptr;
    lv_obj_t* btn_ok_ = nullptr;
    lv_obj_t* btn_ok_lbl_ = nullptr;
    lv_obj_t* status_lbl_ = nullptr;
    lv_obj_t* panels_[kPanelCount] = {nullptr, nullptr, nullptr, nullptr};
    lv_palette_t panel_palettes_[kPanelCount] = {
        LV_PALETTE_GREEN, LV_PALETTE_RED, LV_PALETTE_BLUE, LV_PALETTE_YELLOW
    };
    lv_timer_t* seq_timer_ = nullptr;
    uint8_t sequence_[kSeqLen] = {0, 0, 0};
    int show_index_ = 0;
    bool flash_on_ = false;
    bool showing_ = false;
    int input_index_ = 0;
    bool accepting_input_ = false;
    std::function<void(const std::string&)> on_play_request_;
    lv_obj_t* selected_row_ = nullptr;
    std::string selected_name_;

    struct RowData { Ui* self; std::string name; };
    static void row_event_cb(lv_event_t* e);
    static void ok_btn_event_cb(lv_event_t* e);
    static void panel_event_cb(lv_event_t* e);
    static void seq_timer_cb(lv_timer_t* timer);
    void set_row_selected(lv_obj_t* row, const std::string& name);
    void clear_row_selected();
    void start_sequence();
    void stop_sequence();

public:
    // Update the status label and OK button label based on playing state
    void set_play_status(bool playing, const std::string& name_or_hint);
};
