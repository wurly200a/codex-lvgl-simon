
#pragma once
#include "lvgl.h"
#include <array>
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
    lv_display_t* disp_ = nullptr;
    lv_obj_t* list_cont_ = nullptr;
    lv_obj_t* btn_ok_ = nullptr;
    lv_obj_t* status_lbl_ = nullptr;
    std::function<void(const std::string&)> on_play_request_;
    lv_obj_t* selected_row_ = nullptr;
    std::string selected_name_;
    std::array<lv_obj_t*, 4> panels_{};
    std::array<lv_color_t, 4> panel_colors_{};
    std::array<lv_color_t, 4> panel_highlight_colors_{};
    std::array<int, 3> demo_seq_{};
    lv_timer_t* demo_timer_ = nullptr;
    int demo_phase_ = 0;
    int input_index_ = 0;
    enum class GameState {
        Idle,
        Showing,
        Input,
        Result
    };
    GameState state_ = GameState::Idle;

    struct RowData { Ui* self; std::string name; };
    struct PanelData { Ui* self; int index; };
    static void row_event_cb(lv_event_t* e);
    static void ok_btn_event_cb(lv_event_t* e);
    static void panel_event_cb(lv_event_t* e);
    void set_row_selected(lv_obj_t* row, const std::string& name);
    void clear_row_selected();
    static void demo_timer_cb(lv_timer_t* t);
    void start_demo_sequence();
    void stop_demo_sequence();
    void set_panel_highlight(int index, bool on);
    void handle_panel_tap(int index);

public:
    // Update the status label and OK button label based on playing state
    void set_play_status(bool playing, const std::string& name_or_hint);
};
