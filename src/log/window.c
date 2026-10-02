static LRESULT CALLBACK log_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    LogWindowState* state = (LogWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE: {
        ChangesHeaderColumn columns[CHV_MAX_COLUMNS] = {
            { 360, L"Path" },
            { 63, L"Ext" },
            { 77, L"Type" },
            { 113, L"Added" },
            { 109, L"Deleted" }
        };

        state = (LogWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        state->selected_index = -1;
        state->pending_log_changes_index = -1;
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
        register_commit_toggle_button_class();
        register_log_graph_view_class();
        state->resizing_column = -1;
        ensure_log_column_widths(state);

        state->path_label = CreateWindowExW(0, WC_STATICW, state->repo_path, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_PATH, g_instance, NULL);
        state->filter_icon = CreateWindowExW(0, WC_STATICW, L"\x2315", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_FILTER_ICON, g_instance, NULL);
        state->filters = CreateWindowExW(0, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_FILTERS, g_instance, NULL);
        state->list = CreateWindowExW(0, L"gitPrimeLogGraphView", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_LIST, g_instance, state);
        state->changes_group = CreateWindowExW(0, WC_STATICW, L"Changes", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_CHANGES_GROUP, g_instance, NULL);
        state->changes_header = CreateWindowExW(0, L"gitPrimeCommitChangesHeader", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_CHANGES_HEADER, g_instance, NULL);
        state->changes_state = (CommitWindowState*)calloc(1, sizeof(CommitWindowState));
        if (state->changes_state) {
            StringCchCopyW(state->changes_state->repo_path, ARRAYSIZE(state->changes_state->repo_path), state->repo_path);
            state->changes_state->hwnd = hwnd;
            state->changes_state->read_only_history = TRUE;
            state->changes_state->selection_anchor = -1;
            state->changes_state->view_row_height = log_row_height();
            state->changes_state->changes_header = state->changes_header;
            state->changes_state->file_list = CreateWindowExW(0, L"gitPrimeCommitChangesView", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_CHANGES_VIEW, g_instance, state->changes_state);
        }
        CreateWindowExW(0, WC_BUTTONW, L"Refresh", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_REFRESH, g_instance, NULL);

        SendMessageW(state->changes_header, CHV_MSG_SET_COLUMNS, CHV_MAX_COLUMNS, (LPARAM)columns);

        apply_ui_font(hwnd);
        SendMessageW(state->path_label, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->filter_icon, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->filters, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->changes_group, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(GetDlgItem(hwnd, IDC_LOG_REFRESH), WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        g_commit_filter_edit_prev_proc = (WNDPROC)SetWindowLongPtrW(state->filters, GWLP_WNDPROC, (LONG_PTR)commit_filter_edit_proc);
        apply_dark_theme_to_control(state->filters, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->list, L"DarkMode_Explorer");
        if (state->changes_state) {
            apply_dark_theme_to_control(state->changes_state->file_list, L"DarkMode_Explorer");
        }
        layout_log_window(state);
        PostMessageW(hwnd, LOG_MSG_LOAD_ENTRIES, 0, 0);
        return 0;
    }
    case LOG_MSG_LOAD_ENTRIES:
        if (state) {
            load_log_entries(state);
        }
        return 0;
    case LOG_MSG_LOAD_CHANGES:
        if (state && (int)w_param == state->selected_index && (int)w_param == state->pending_log_changes_index) {
            int index = (int)w_param;
            state->pending_log_changes_index = -1;
            if (index == -2) {
                if (state->changes_state) {
                    refresh_commit_status(state->changes_state);
                    finish_log_changes_load(state);
                }
            } else {
                load_log_commit_changes(state, index);
            }
        }
        return 0;
    case WM_SIZE:
        if (state) {
            layout_log_window(state);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->splitter_drag_active || log_splitter_hit_test(state, pt.y)) {
                SetCursor(LoadCursorW(NULL, IDC_SIZENS));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state && log_splitter_hit_test(state, GET_Y_LPARAM(l_param))) {
            SetFocus(hwnd);
            state->splitter_drag_active = TRUE;
            state->splitter_origin_y = GET_Y_LPARAM(l_param);
            state->splitter_origin_value = state->changes_height;
            SetCapture(hwnd);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->splitter_drag_active && GetCapture() == hwnd) {
            RECT client;
            int dy = GET_Y_LPARAM(l_param) - state->splitter_origin_y;
            GetClientRect(hwnd, &client);
            state->changes_height = clamp_log_changes_height_for_window(state->splitter_origin_value - dy, client.bottom - client.top);
            layout_log_window(state);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && state->splitter_drag_active) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            state->splitter_drag_active = FALSE;
            write_layout_int(GITPRIME_LOG_CHANGES_HEIGHT_VALUE, state->changes_height);
            return 0;
        }
        break;
    case WM_CANCELMODE:
        if (state && state->splitter_drag_active) {
            state->splitter_drag_active = FALSE;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
        }
        break;
    case WM_COMMAND:
        if (LOWORD(w_param) == IDC_LOG_REFRESH && state) {
            load_log_entries(state);
        } else if (LOWORD(w_param) == IDC_LOG_FILTERS && HIWORD(w_param) == EN_CHANGE && state) {
            int visible = log_commit_to_visible_index(state, state->selected_index);
            state->log_scroll = 0;
            if (visible < 0 && log_visible_commit_count(state) > 0) {
                set_log_selected_index(state, log_visible_to_commit_index(state, 0));
            } else if (visible < 0) {
                if (state->changes_state) {
                    clear_commit_file_rows(state->changes_state);
                }
                if (state->list) {
                    log_sync_scrollbar(state->list, state);
                    InvalidateRect(state->list, NULL, FALSE);
                }
            } else if (state->list) {
                log_sync_scrollbar(state->list, state);
                InvalidateRect(state->list, NULL, FALSE);
            }
        }
        return 0;
    case CHV_MSG_ROW_DBLCLICK:
        if (state && state->changes_state) {
            const wchar_t* folder = commit_item_folder_path_param(state->changes_state, (int)w_param);
            if (folder && folder[0]) {
                wchar_t folder_path[2048];
                StringCchCopyW(folder_path, ARRAYSIZE(folder_path), folder);
                toggle_folder_collapsed(state->changes_state, folder_path);
                update_folder_row_marker(state->changes_state, folder_path);
                if (state->changes_state->file_list) {
                    commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
                    InvalidateRect(state->changes_state->file_list, NULL, TRUE);
                    UpdateWindow(state->changes_state->file_list);
                }
            } else {
                open_selected_commit_file_diff(state->changes_state, (int)w_param);
            }
        }
        return 0;
    case CHV_MSG_ENTER_ACTIVATE:
        if (state && state->changes_state) {
            int selected = commit_list_next_selected(state->changes_state, -1);
            if (selected >= 0) {
                open_selected_commit_file_diff(state->changes_state, selected);
            }
        }
        return 0;
    case CHV_MSG_ROW_CLICKED:
        if (state && state->changes_state && (int)l_param == 2) {
            wchar_t folder_path[2048];
            int row = (int)w_param;
            if (row >= 0 && get_synthetic_header_folder_path(state->changes_state, row, folder_path, ARRAYSIZE(folder_path))) {
                toggle_folder_collapsed(state->changes_state, folder_path);
                update_folder_row_marker(state->changes_state, folder_path);
                if (state->changes_state->file_list) {
                    commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
                    InvalidateRect(state->changes_state->file_list, NULL, TRUE);
                    UpdateWindow(state->changes_state->file_list);
                }
            }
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
            HWND ctrl = (HWND)l_param;
            SetTextColor(dc, g_commit_text_color);
            if (message == WM_CTLCOLOREDIT && GetFocus() == (HWND)l_param && g_night_input_focus_brush) {
                SetBkColor(dc, NIGHT_HOVER);
                return (LRESULT)g_night_input_focus_brush;
            }
            if (message == WM_CTLCOLOREDIT || (state && ctrl == state->filters)) {
                SetBkColor(dc, g_commit_filter_idle_color);
                return (LRESULT)(g_commit_filter_idle_brush ? g_commit_filter_idle_brush : g_commit_background_brush);
            }
            if (state && ctrl == state->filter_icon) {
                SetTextColor(dc, g_commit_muted_text_color);
            }
            if (state && ctrl == state->path_label) {
                SetTextColor(dc, g_commit_muted_text_color);
            }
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
        if (state) {
            if (state->splitter_drag_active && GetCapture() == hwnd) {
                ReleaseCapture();
            }
            free_log_state(state);
            free(state);
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

