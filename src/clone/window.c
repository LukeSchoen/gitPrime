static void layout_clone_window(CloneWindowState* state) {
    RECT client;
    int width;
    int height;
    int column_gap = 12;
    int row_gap = 6;
    int label_width = 92;
    int edit_height = 50;
    int button_height = 36;
    int margin = 10;
    int row_step = edit_height + row_gap;
    int edit_left;
    int edit_width;
    int name_top;
    int submit_top;

    GetClientRect(state->hwnd, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    edit_left = margin + label_width + column_gap;
    edit_width = width - label_width - column_gap - (margin * 2);

    MoveWindow(GetDlgItem(state->hwnd, 2001), margin, margin + 8, label_width, 24, TRUE);
    MoveWindow(state->url_edit, edit_left, margin, edit_width, edit_height, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, 2002), margin, margin + row_step + 8, label_width, 24, TRUE);
    MoveWindow(state->target_edit, edit_left, margin + row_step, edit_width, edit_height, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, 2003), margin, margin + (row_step * 2) + 8, label_width, 24, TRUE);
    name_top = margin + (row_step * 2);
    MoveWindow(state->name_edit, edit_left, name_top, edit_width, edit_height, TRUE);
    submit_top = max(name_top + edit_height + 6, height - button_height - margin);
    MoveWindow(GetDlgItem(state->hwnd, IDC_CLONE_SUBMIT), width - 120 - margin, submit_top, 120, button_height, TRUE);
}

static LRESULT CALLBACK clone_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CloneWindowState* state = (CloneWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE:
        state = (CloneWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        apply_native_dark_mode(hwnd);
        if (!g_commit_background_brush) {
            g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
        }
        if (!g_commit_edit_brush) {
            g_commit_edit_brush = CreateSolidBrush(g_commit_panel_color);
        }
        if (!g_commit_filter_idle_brush) {
            g_commit_filter_idle_brush = CreateSolidBrush(g_commit_filter_idle_color);
        }
        initialize_clone_defaults(state, hwnd);
        CreateWindowExW(0, WC_STATICW, L"URL", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)2001, g_instance, NULL);
        CreateWindowExW(0, WC_STATICW, L"Destination", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)2002, g_instance, NULL);
        CreateWindowExW(0, WC_STATICW, L"Name", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)2003, g_instance, NULL);
        state->url_edit = CreateWindowExW(0, WC_EDITW, state->default_url, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_URL, g_instance, NULL);
        state->target_edit = CreateWindowExW(0, WC_EDITW, state->default_target, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_TARGET, g_instance, NULL);
        state->name_edit = CreateWindowExW(0, WC_EDITW, state->default_name, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_NAME, g_instance, NULL);
        CreateWindowExW(0, WC_BUTTONW, L"Clone", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_SUBMIT, g_instance, NULL);
        apply_ui_font(hwnd);
        apply_dark_theme_to_control(state->url_edit, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->target_edit, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->name_edit, L"DarkMode_Explorer");
        layout_clone_window(state);
        update_clone_submit_enabled(state);
        PostMessageW(hwnd, CLONE_MSG_FOCUS_NAME, 0, 0);
        return 0;
    case WM_SIZE:
        if (state) {
            layout_clone_window(state);
        }
        return 0;
    case WM_GETMINMAXINFO:
        {
            MINMAXINFO* minmax = (MINMAXINFO*)l_param;
            if (minmax) {
                minmax->ptMinTrackSize.x = 520;
                minmax->ptMinTrackSize.y = 258;
            }
        }
        return 0;
    case WM_COMMAND:
        if (state && (LOWORD(w_param) == IDC_CLONE_URL || LOWORD(w_param) == IDC_CLONE_TARGET || LOWORD(w_param) == IDC_CLONE_NAME) && HIWORD(w_param) == EN_CHANGE) {
            update_clone_submit_enabled(state);
        } else if (LOWORD(w_param) == IDC_CLONE_SUBMIT && state && IsWindowEnabled(GetDlgItem(hwnd, IDC_CLONE_SUBMIT))) {
            if (perform_clone(state)) {
                DestroyWindow(hwnd);
            }
        }
        return 0;
    case CLONE_MSG_FOCUS_NAME:
        if (state && state->name_edit) {
            SetFocus(state->name_edit);
            SendMessageW(state->name_edit, EM_SETSEL, 0, -1);
        }
        return 0;
    case WM_DRAWITEM:
        draw_dark_button((const DRAWITEMSTRUCT*)l_param);
        return TRUE;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
        {
            HDC dc = (HDC)w_param;
            SetTextColor(dc, g_commit_text_color);
            if (message == WM_CTLCOLOREDIT && GetFocus() == (HWND)l_param && g_night_input_focus_brush) {
                SetBkColor(dc, NIGHT_HOVER);
                return (LRESULT)g_night_input_focus_brush;
            }
            if (message == WM_CTLCOLOREDIT) {
                SetBkColor(dc, g_commit_panel_color);
                return (LRESULT)(g_commit_edit_brush ? g_commit_edit_brush : g_commit_background_brush);
            }
            SetTextColor(dc, g_commit_label_tone_color);
            SetBkColor(dc, g_commit_background_color);
            return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        }
    case WM_ERASEBKGND:
        {
            RECT rect;
            GetClientRect(hwnd, &rect);
            FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
            return 1;
        }
    case WM_DESTROY:
        KillTimer(hwnd, IDT_COMMIT_FILTER_REFRESH);
        if (state) {
            free(state);
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

