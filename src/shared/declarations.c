/* Shared night-theme roles: content surfaces sink below the page; selection stays visible. */
#define NIGHT_WINDOW RGB(10, 10, 10)
#define NIGHT_SURFACE RGB(0, 0, 0)
#define NIGHT_RAISED RGB(0, 0, 0)
#define NIGHT_HOVER RGB(6, 6, 6)
#define NIGHT_SELECTED RGB(38, 38, 38)
#define NIGHT_SEPARATOR RGB(4, 4, 4)
#define NIGHT_BORDER RGB(24, 24, 24)
/* Checked commit toggles (New Branch / Amend Last / Whole Project) read brighter than the shared selected surface. */
#define NIGHT_TOGGLE_ON RGB(58, 58, 58)
#define NIGHT_TOGGLE_ON_BORDER RGB(124, 124, 124)
#define NIGHT_PRIMARY RGB(160, 160, 160)
#define NIGHT_BRIGHT RGB(255, 255, 255)
#define NIGHT_TEXT RGB(104, 104, 104)
#define NIGHT_HEADING RGB(72, 72, 72)
/* Show Log messages step down from the current-branch tip, which stays the brightest row. */
#define NIGHT_LOG_MESSAGE RGB(88, 88, 88)
/* Show Log date days sit halfway between the primary and tertiary tones. */
#define NIGHT_LOG_DATE_DAY RGB(104, 104, 104)
#define NIGHT_SECONDARY RGB(64, 64, 64)
#define NIGHT_DIM RGB(48, 48, 48)
#define NIGHT_GRAPH RGB(48, 57, 50)
/* Show Log ref pills: branch tips read red, every other ref reads green. */
#define NIGHT_BRANCH_FILL RGB(214, 42, 42)
#define NIGHT_BRANCH_TEXT RGB(255, 246, 245)
#define NIGHT_REF_FILL RGB(70, 206, 99)
#define NIGHT_REF_TEXT RGB(9, 32, 15)
/* The commit window's branch label keeps the older muted tone. */
#define NIGHT_BRANCH_LABEL RGB(140, 105, 103)
#define NIGHT_ADD RGB(106, 139, 112)
#define NIGHT_DELETE RGB(151, 108, 108)
#define NIGHT_EDIT RGB(143, 130, 94)
#define NIGHT_EDIT_DIM RGB(91, 84, 64)
#define NIGHT_ADD_DIM RGB(74, 96, 79)

static COLORREF g_commit_background_color = NIGHT_WINDOW;
static COLORREF g_commit_panel_color = NIGHT_SURFACE;
static COLORREF g_commit_filter_idle_color = NIGHT_SURFACE;
static COLORREF g_commit_filter_idle_border_color = NIGHT_BORDER;
static COLORREF g_commit_text_color = NIGHT_TEXT;
static COLORREF g_commit_header_color = NIGHT_RAISED;
static COLORREF g_commit_group_border_color = NIGHT_BORDER;
static COLORREF g_commit_header_bg_color = NIGHT_RAISED;
static COLORREF g_commit_header_divider_color = NIGHT_SEPARATOR;
static COLORREF g_commit_header_text_color = NIGHT_HEADING;
static COLORREF g_commit_checkbox_fill_color = NIGHT_SURFACE;
static COLORREF g_commit_checkbox_border_color = NIGHT_BORDER;
static COLORREF g_commit_row_selected_color = NIGHT_SELECTED;
static COLORREF g_commit_muted_text_color = NIGHT_SECONDARY;
static COLORREF g_commit_tertiary_text_color = NIGHT_DIM;
static COLORREF g_commit_graph_color = NIGHT_GRAPH;
static COLORREF g_commit_drag_box_color = NIGHT_SECONDARY;
static COLORREF g_commit_button_submit_disabled_color = NIGHT_SURFACE;
static COLORREF g_commit_button_submit_pressed_color = NIGHT_SELECTED;
static COLORREF g_commit_button_submit_normal_color = NIGHT_RAISED;
static COLORREF g_commit_button_toggle_disabled_color = NIGHT_SURFACE;
static COLORREF g_commit_button_toggle_active_color = NIGHT_SELECTED;
static COLORREF g_commit_button_toggle_on_color = NIGHT_TOGGLE_ON;
static COLORREF g_commit_button_toggle_on_border_color = NIGHT_TOGGLE_ON_BORDER;
static COLORREF g_commit_button_toggle_on_text_color = NIGHT_TEXT;
static COLORREF g_commit_button_toggle_normal_color = NIGHT_RAISED;
static COLORREF g_commit_button_project_off_color = NIGHT_RAISED;
static COLORREF g_commit_button_project_off_border_color = NIGHT_BORDER;
static COLORREF g_commit_button_default_disabled_color = NIGHT_SURFACE;
static COLORREF g_commit_button_default_pressed_color = NIGHT_SELECTED;
static COLORREF g_commit_button_default_normal_color = NIGHT_RAISED;
static COLORREF g_commit_button_text_disabled_color = NIGHT_DIM;
static COLORREF g_commit_button_text_normal_color = NIGHT_SECONDARY;
static COLORREF g_commit_label_tone_color = NIGHT_HEADING;
static COLORREF g_commit_branch_accent_color = NIGHT_BRANCH_LABEL;
static COLORREF g_commit_counts_secondary_text_color = NIGHT_SECONDARY;
static COLORREF g_commit_size_preview_color = NIGHT_SECONDARY;
static COLORREF g_commit_size_preview_unit_color = NIGHT_DIM;
static COLORREF g_type_add_color = NIGHT_ADD;
static COLORREF g_type_del_color = NIGHT_DELETE;
static COLORREF g_type_edit_color = NIGHT_EDIT;
static COLORREF g_type_edit_soft_color = NIGHT_EDIT_DIM;
static COLORREF g_type_add_dim_color = NIGHT_ADD_DIM;
static COLORREF g_lines_add_color = NIGHT_ADD;
static COLORREF g_lines_del_color = NIGHT_DELETE;

/* The changes grid is the commit window's primary decision surface. */
static COLORREF g_changes_header_text_color = RGB(72, 72, 72);
static COLORREF g_changes_path_text_color = RGB(164, 164, 164);
static COLORREF g_changes_detail_text_color = RGB(128, 128, 128);
static COLORREF g_changes_add_color = RGB(125, 211, 142);
static COLORREF g_changes_delete_color = RGB(239, 137, 137);
static COLORREF g_changes_edit_color = RGB(235, 205, 112);
static COLORREF g_changes_edit_soft_color = RGB(202, 181, 109);
static COLORREF g_changes_size_text_color = RGB(144, 144, 144);
static COLORREF g_changes_size_unit_color = RGB(104, 104, 104);

static COLORREF g_commit_primary_text_color = NIGHT_PRIMARY;
/* The commit carrying the current-branch pill is the Show Log headline row. */
static COLORREF g_commit_tip_subject_color = NIGHT_BRIGHT;
static COLORREF g_log_message_text_color = NIGHT_LOG_MESSAGE;
/* The day number is the log date column's primary scanning cue. */
static COLORREF g_log_date_day_text_color = NIGHT_LOG_DATE_DAY;
static const COLORREF g_log_lane_colors[] = {
    NIGHT_GRAPH, RGB(60, 71, 64), RGB(70, 79, 71), RGB(58, 70, 62),
    RGB(68, 76, 69), RGB(59, 68, 62), RGB(72, 81, 73), RGB(62, 74, 66)
};

static HFONT g_ui_font;
static HFONT g_ui_bold_font;
static HFONT g_ui_small_font;
static WNDPROC g_commit_message_edit_prev_proc;
static WNDPROC g_commit_group_box_prev_proc;
static WNDPROC g_commit_filter_edit_prev_proc;
static int commit_changes_view_sync_scrollbar(HWND hwnd, CommitWindowState* state);
static BOOL register_commit_toggle_button_class(void);
static LRESULT CALLBACK commit_toggle_button_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static LRESULT CALLBACK commit_group_box_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static LRESULT CALLBACK commit_filter_edit_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static BOOL commit_message_consume_suppressed_char(HWND hwnd, WPARAM w_param);
static BOOL commit_text_edit_handle_control_key(HWND hwnd, WPARAM w_param);
static int commit_list_next_selected(CommitWindowState* state, int after);
static void show_commit_list_context_menu(CommitWindowState* state, int x, int y);
static LRESULT CALLBACK log_graph_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static LRESULT CALLBACK log_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static BOOL register_log_graph_view_class(void);
static void load_log_commit_changes(LogWindowState* state, int index);
static void layout_log_window(LogWindowState* state);
static void show_log_changes_loading(LogWindowState* state, int index, const wchar_t* text);
static void finish_log_changes_load(LogWindowState* state);
static void load_visible_history_numstats(CommitWindowState* state, HWND hwnd);
static void load_log_entries(LogWindowState* state);
static void build_log_context_menu(LogWindowState* state, HMENU menu);
static void show_log_context_menu(LogWindowState* state, int x, int y);
static BOOL run_repo_operation_with_output(HWND owner, const wchar_t* repo_path, const wchar_t* title, const wchar_t* arguments);
typedef enum PreferredAppMode {
    APP_MODE_DEFAULT,
    APP_MODE_ALLOW_DARK,
    APP_MODE_FORCE_DARK,
    APP_MODE_FORCE_LIGHT,
    APP_MODE_MAX
} PreferredAppMode;
typedef PreferredAppMode(WINAPI* SetPreferredAppModeFn)(PreferredAppMode app_mode);
typedef BOOL(WINAPI* AllowDarkModeForWindowFn)(HWND hwnd, BOOL allow);
typedef VOID(WINAPI* FlushMenuThemesFn)(VOID);
typedef HRESULT(WINAPI* SetWindowThemeFn)(HWND hwnd, LPCWSTR sub_app_name, LPCWSTR sub_id_list);
static SetPreferredAppModeFn g_set_preferred_app_mode;
static AllowDarkModeForWindowFn g_allow_dark_mode_for_window;
static FlushMenuThemesFn g_flush_menu_themes;
static SetWindowThemeFn g_set_window_theme;
static void refresh_commit_status(CommitWindowState* state);
static void perform_commit(CommitWindowState* state);
static void handle_commit_global_hotkey(HWND target, WPARAM key);
static void handle_clone_global_hotkey(HWND target, WPARAM key);
static void apply_commit_sort(CommitWindowState* state);
static const wchar_t* commit_item_path_param(CommitWindowState* state, int index);
static const wchar_t* commit_item_folder_path_param(CommitWindowState* state, int index);
static BOOL path_is_within_folder(const wchar_t* item_path, const wchar_t* folder_path);
static void ensure_commit_checkbox_imagelist(HWND list_view);
static int commit_list_row_count(CommitWindowState* state);
static CommitListRow* commit_list_row_at(CommitWindowState* state, int index);
static void commit_list_set_check(CommitWindowState* state, int index, BOOL checked);
static BOOL commit_list_get_check(CommitWindowState* state, int index);
static void commit_list_select_only(CommitWindowState* state, int index);
static void commit_list_select_range(CommitWindowState* state, int a, int b);
static void commit_list_toggle_selected(CommitWindowState* state, int index);
static void commit_list_clear_selection(CommitWindowState* state);
static void update_commit_counts(HWND label, int selected, int modified, int unversioned);
static void draw_commit_counts_label(const DRAWITEMSTRUCT* dis);
static BOOL copy_commit_selection_as_text(CommitWindowState* state);
static void update_commit_counts_from_state(CommitWindowState* state);
static void free_commit_changes_back_buffer(CommitWindowState* state);
static void begin_commit_button_push_visual(CommitWindowState* state);
static void end_commit_button_push_visual(CommitWindowState* state);
static void begin_cancel_button_push_visual(CommitWindowState* state);
static void end_cancel_button_push_visual(CommitWindowState* state);
static void queue_commit_execution(CommitWindowState* state);
static void queue_cancel_execution(CommitWindowState* state);
static BOOL is_folder_collapsed(CommitWindowState* state, const wchar_t* folder_path);
static void apply_native_dark_mode(HWND hwnd);
static void append_commit_timing_log(const wchar_t* label);
static int show_commit_window(const wchar_t* path);
static int show_commit_window_owned(const wchar_t* path, HWND owner);
static int show_commit_here_window(void);
static void open_selected_commit_file_diff(CommitWindowState* state, int index);
static void handle_log_global_hotkey(HWND target, WPARAM key);
static void build_repo_window_title(const wchar_t* repo_root, const wchar_t* page, wchar_t* output, size_t output_count);
static COLORREF log_entry_message_color(LogWindowState* state, const CommitEntry* entry);
static void format_log_date_day_month_year(const wchar_t* field_date, wchar_t* out, size_t out_count);
static void format_log_time_ampm(const wchar_t* field_time, wchar_t* out, size_t out_count);
static BOOL apply_creation_window_title(HWND hwnd, LPARAM l_param);
static int parse_commit_stat_cell(const wchar_t* text);
static int __cdecl commit_status_entry_compare_qsort(const void* left_ptr, const void* right_ptr);
static void render_commit_entries(
    CommitWindowState* state,
    CommitStatusEntry* entries,
    size_t entry_count,
    CommitEntryRenderMode mode,
    BOOL force_flat,
    int* item_count,
    int* modified_count,
    int* unversioned_count);

static BOOL build_app_sibling_path(const wchar_t* file_name, wchar_t* output, size_t output_count) {
    wchar_t path[MAX_PATH];

    if (!file_name || !output || output_count == 0) {
        return FALSE;
    }
    if (GetModuleFileNameW(NULL, path, ARRAYSIZE(path)) == 0) {
        return FALSE;
    }
    if (!PathRemoveFileSpecW(path)) {
        return FALSE;
    }
    return SUCCEEDED(StringCchPrintfW(output, output_count, L"%s\\%s", path, file_name));
}

/* src/compare/viewer.c - gitPrime's own compare/diff viewer. */
static int run_window_loop(void);
static BOOL show_diff_files_window(
    HWND owner,
    const wchar_t* left_file, const wchar_t* left_name,
    const wchar_t* right_file, const wchar_t* right_name,
    BOOL delete_left, BOOL delete_right);
static BOOL show_repo_diff_window(HWND owner, const wchar_t* repo_path, const wchar_t* commit_hash);
static int show_diff_command(
    const wchar_t* left_file, const wchar_t* right_file,
    const wchar_t* left_name, const wchar_t* right_name);
static int run_diff_report(const wchar_t* left_file, const wchar_t* right_file, BOOL ignore_ws, BOOL ignore_all_ws);
static BOOL run_diff_engine_tests(void);
