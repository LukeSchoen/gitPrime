static void layout_commit_window(CommitWindowState* state) {
    RECT client;
    int width;
    int height;
    int margin = 12;
    int gap = 8;
    int row_height = 34;
    int button_height = 40;
    int button_width = 120;
    int setting_toggle_width = 124;
    int setting_toggle_height = 30;
    int top_toggle_gap = 12;
    int top_y;
    int message_group_height;
    int changes_y;
    int changes_height;
    int bottom_row_height;
    int bottom_row_y;
    int bottom_row_center;
    int counts_top;
    int actions_y;
    int actions_left;
    int actions_width;
    int counts_width;
    int list_y;
    int list_height;
    int list_width;
    int header_height;
    int filter_height = 34;
    int filter_icon_width = 18;
    int filter_gap = 6;
    int filter_width;
    int filter_left;
    int filter_top;

    GetClientRect(state->hwnd, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;

    if (width < 570) {
        width = 570;
    }
    if (height < 550) {
        height = 550;
    }

    top_y = margin;
    if (state->message_height <= 0) {
        int maximum = max(120, height - 300);
        state->message_height = read_layout_int(GITPRIME_COMMIT_MESSAGE_HEIGHT_VALUE, 220, 120, maximum);
    }
    state->message_height = clamp_commit_message_height_for_window(state->message_height, height);
    message_group_height = state->message_height;
    bottom_row_height = max(row_height, button_height);
    bottom_row_y = height - margin - bottom_row_height;
    bottom_row_center = bottom_row_y + (bottom_row_height / 2);
    counts_top = bottom_row_center - (row_height / 2);
    actions_y = bottom_row_center - (button_height / 2);
    changes_y = top_y + row_height + gap + message_group_height + 24;
    changes_height = bottom_row_y - changes_y - gap;
    if (changes_height < 120) {
        changes_height = 120;
    }

    MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_BRANCH_LABEL), margin, top_y + 4, 104, row_height, TRUE);
    {
        int amend_group_width = setting_toggle_width;
        int new_branch_group_width = setting_toggle_width;
        int amend_x = width - margin - amend_group_width;
        int new_branch_x = amend_x - top_toggle_gap - new_branch_group_width;
        int branch_x = margin + 112;
        int branch_text_right = new_branch_x - 24;
        int branch_text_width = branch_text_right - branch_x;
        if (branch_text_width < 120) {
            branch_text_width = 120;
        }
        MoveWindow(state->branch_value, branch_x, top_y + 4, branch_text_width, row_height, TRUE);
        MoveWindow(state->branch_edit, branch_x, top_y + 2, branch_text_width - 12, row_height - 4, TRUE);
        MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_NEW_BRANCH_ON), new_branch_x, top_y + 3, setting_toggle_width, setting_toggle_height, TRUE);
        MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_AMEND_ON), amend_x, top_y + 3, setting_toggle_width, setting_toggle_height, TRUE);
    }

    MoveWindow(state->message_group, margin, top_y + row_height + gap, width - (margin * 2), message_group_height, TRUE);
    MoveWindow(state->edit, margin + 12, top_y + row_height + gap + 40, width - (margin * 2) - 24, message_group_height - 54, TRUE);

    MoveWindow(state->changes_group, margin, changes_y, width - (margin * 2), changes_height, TRUE);
    list_width = width - (margin * 2) - 24;
    list_y = changes_y + 30;
    list_height = changes_y + changes_height - list_y - 10;
    if (list_height < 80) {
        list_height = 80;
    }
    header_height = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_HEIGHT, 0, 0) : 30;
    if (state->changes_header) {
        int x = margin + 12;
        MoveWindow(state->changes_header, x, list_y, list_width, header_height, TRUE);
    }
    MoveWindow(state->file_list, margin + 12, list_y + header_height, list_width, list_height - header_height, TRUE);
    if (state->changes_header) {
        int i;
        for (i = 0; i < CHV_MAX_COLUMNS; ++i) {
            int col_w = (int)SendMessageW(state->changes_header, CHV_MSG_GET_COLUMN_WIDTH, (WPARAM)i, 0);
            (void)col_w;
        }
    }

    actions_width = (button_width * 2) + gap;
    actions_left = width - margin - actions_width;
    counts_width = 260;
    filter_width = min(320, max(180, actions_left - gap - (margin + counts_width + gap)));
    filter_left = margin + counts_width + gap;
    filter_left += max(0, ((actions_left - gap) - filter_left - filter_width) / 2);
    filter_top = counts_top + ((row_height - filter_height) / 2);
    if (counts_width < 260) {
        counts_width = 260;
    }
    MoveWindow(state->counts, margin + 2, counts_top, counts_width - 4, row_height, TRUE);
    if (state->filters) {
        MoveWindow(state->filters, filter_left + filter_icon_width + filter_gap, filter_top, filter_width - filter_icon_width - filter_gap, filter_height, TRUE);
        SetWindowPos(state->filters, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    if (state->filter_icon) {
        MoveWindow(state->filter_icon, filter_left, filter_top, filter_icon_width, filter_height, TRUE);
        SetWindowPos(state->filter_icon, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_CANCEL), width - margin - button_width, actions_y, button_width, button_height, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), actions_left, actions_y, button_width, button_height, TRUE);
}

static LRESULT CALLBACK commit_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE:
    {
        state = (CommitWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        state->sort_column = 0;
        state->sort_ascending = TRUE;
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
        CreateWindowExW(0, WC_STATICW, L"Commit to:", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_BRANCH_LABEL, g_instance, NULL);
        state->branch_value = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_BRANCH_VALUE, g_instance, NULL);
        state->branch_edit = CreateWindowExW(WS_EX_STATICEDGE, WC_EDITW, L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_BRANCH, g_instance, NULL);
        CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"New Branch", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_NEW_BRANCH_ON, g_instance, NULL);
        state->message_group = CreateWindowExW(0, WC_BUTTONW, L"Message", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_MESSAGE_GROUP, g_instance, NULL);
        state->edit = CreateWindowExW(0, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_MESSAGE, g_instance, NULL);
        SetPropW(state->edit, L"gitPrimeCommitState", state);
        g_commit_message_edit_prev_proc = (WNDPROC)SetWindowLongPtrW(state->edit, GWLP_WNDPROC, (LONG_PTR)commit_message_edit_proc);
        CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"Amend Last", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_AMEND_ON, g_instance, NULL);
        state->changes_group = CreateWindowExW(0, WC_BUTTONW, L"Changes", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_CHANGES_GROUP, g_instance, NULL);
        if (state->message_group) {
            WNDPROC prev = (WNDPROC)SetWindowLongPtrW(state->message_group, GWLP_WNDPROC, (LONG_PTR)commit_group_box_proc);
            if (!g_commit_group_box_prev_proc && prev) {
                g_commit_group_box_prev_proc = prev;
            }
        }
        if (state->changes_group) {
            WNDPROC prev = (WNDPROC)SetWindowLongPtrW(state->changes_group, GWLP_WNDPROC, (LONG_PTR)commit_group_box_proc);
            if (!g_commit_group_box_prev_proc && prev) {
                g_commit_group_box_prev_proc = prev;
            }
        }
        state->filter_icon = CreateWindowExW(0, WC_STATICW, L"\x2315", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_FILTER_ICON, g_instance, NULL);
        state->filters = CreateWindowExW(0, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_FILTERS, g_instance, NULL);
        g_commit_filter_edit_prev_proc = (WNDPROC)SetWindowLongPtrW(state->filters, GWLP_WNDPROC, (LONG_PTR)commit_filter_edit_proc);
        state->changes_header = CreateWindowExW(0, L"gitPrimeCommitChangesHeader", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_CHANGES_HEADER, g_instance, NULL);
        state->file_list = CreateWindowExW(0, L"gitPrimeCommitChangesView", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_STATUS, g_instance, state);
        CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"Whole Project", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_SHOW_PROJECT_ON, g_instance, NULL);
        state->counts = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_COUNTS, g_instance, NULL);
        CreateWindowExW(0, WC_BUTTONW, L"Commit", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_SUBMIT, g_instance, NULL);
        CreateWindowExW(0, WC_BUTTONW, L"Cancel", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_CANCEL, g_instance, NULL);

        set_commit_list_checkboxes(state, TRUE);
        if (state->changes_header) {
            ChangesHeaderColumn columns[CHV_MAX_COLUMNS];
            ZeroMemory(columns, sizeof(columns));
            columns[0].width = 318; StringCchCopyW(columns[0].title, ARRAYSIZE(columns[0].title), L"Path");
            columns[1].width = 60; StringCchCopyW(columns[1].title, ARRAYSIZE(columns[1].title), L"Ext");
            columns[2].width = 63; StringCchCopyW(columns[2].title, ARRAYSIZE(columns[2].title), L"Type");
            columns[3].width = 113; StringCchCopyW(columns[3].title, ARRAYSIZE(columns[3].title), L"New lines");
            columns[4].width = 109; StringCchCopyW(columns[4].title, ARRAYSIZE(columns[4].title), L"Removed");
            SendMessageW(state->changes_header, CHV_MSG_SET_COLUMNS, CHV_MAX_COLUMNS, (LPARAM)columns);
            SendMessageW(state->changes_header, CHV_MSG_SET_SORT, MAKEWPARAM(state->sort_column, state->sort_ascending ? 1 : 0), 0);
        }

        ensure_ui_font();
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_BRANCH_LABEL), WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->branch_value, WM_SETFONT, (WPARAM)(g_ui_bold_font ? g_ui_bold_font : g_ui_font), TRUE);
        SendMessageW(state->branch_edit, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->edit, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->message_group, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->changes_group, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->filters, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        SendMessageW(state->filter_icon, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_SUBMIT), WM_SETFONT, (WPARAM)g_ui_font, TRUE);

        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_SHOW_PROJECT_ON), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_NEW_BRANCH_ON), BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_AMEND_ON), BM_SETCHECK, BST_UNCHECKED, 0);
        ShowWindow(GetDlgItem(hwnd, IDC_COMMIT_SHOW_PROJECT_ON), SW_HIDE);
        ShowWindow(state->branch_edit, SW_HIDE);
        apply_ui_font(hwnd);
        apply_dark_theme_to_control(state->file_list, L"DarkMode_Explorer");
        apply_default_commit_message(state);
        layout_commit_window(state);
        append_commit_timing_log(L"commit window create: before branch refresh");
        refresh_commit_branch(state);
        append_commit_timing_log(L"commit window create: after branch refresh");
        update_branch_input_mode(state);
        clear_commit_file_rows(state);
        commit_list_insert_row(state, L"Loading changes...", 0);
        set_commit_list_checkboxes(state, FALSE);
        SetWindowTextW(state->counts, L"Loading changes...");
        EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), FALSE);
        if (state->file_list) {
            commit_changes_view_sync_scrollbar(state->file_list, state);
            InvalidateRect(state->file_list, NULL, TRUE);
        }
        append_commit_timing_log(L"commit window create: end");
        SetTimer(hwnd, IDT_COMMIT_STATUS_REFRESH, 1, NULL);
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT rect;
        GetClientRect(hwnd, &rect);
        FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN: {
        HDC dc = (HDC)w_param;
        HWND ctrl = (HWND)l_param;
        int ctrl_id = ctrl ? GetDlgCtrlID(ctrl) : 0;
        COLORREF label_tone = g_commit_label_tone_color;
        COLORREF accent_coffee_tone = g_commit_branch_accent_color;
        SetTextColor(dc, ctrl_id == IDC_COMMIT_MESSAGE ? g_commit_primary_text_color : g_commit_text_color);
        if (ctrl_id == IDC_COMMIT_BRANCH_LABEL || ctrl_id == IDC_COMMIT_BRANCH_VALUE || ctrl_id == IDC_COMMIT_MESSAGE_GROUP || ctrl_id == IDC_COMMIT_CHANGES_GROUP) {
            SetTextColor(dc, label_tone);
        }
        if (ctrl_id == IDC_COMMIT_BRANCH_VALUE || ctrl_id == IDC_COMMIT_BRANCH) {
            SetTextColor(dc, accent_coffee_tone);
        }
        if (ctrl_id == IDC_COMMIT_FILTER_ICON) {
            HWND filters = GetDlgItem(hwnd, IDC_COMMIT_FILTERS);
            if (filters && GetFocus() != filters) {
                SetTextColor(dc, blend_color(g_commit_text_color, g_commit_background_color, 20));
            }
        }
        if (!IsWindowEnabled(ctrl)) SetTextColor(dc, g_commit_button_text_disabled_color);
        if (message == WM_CTLCOLOREDIT && GetFocus() == ctrl && g_night_input_focus_brush) {
            SetBkColor(dc, NIGHT_HOVER);
            return (LRESULT)g_night_input_focus_brush;
        }
        if (message == WM_CTLCOLOREDIT) {
            if (ctrl_id == IDC_COMMIT_FILTERS && GetWindowTextLengthW(ctrl) == 0 && GetFocus() != ctrl) {
                SetBkColor(dc, g_commit_filter_idle_color);
                return (LRESULT)(g_commit_filter_idle_brush ? g_commit_filter_idle_brush : g_commit_background_brush);
            }
            SetBkColor(dc, g_commit_panel_color);
            return (LRESULT)(g_commit_edit_brush ? g_commit_edit_brush : g_commit_background_brush);
        }
        SetBkColor(dc, g_commit_background_color);
        return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
    }
    case WM_SIZE:
        if (state) {
            layout_commit_window(state);
            InvalidateRect(GetDlgItem(hwnd, IDC_COMMIT_SUBMIT), NULL, TRUE);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->splitter_drag_active || commit_splitter_hit_test(state, pt.y)) {
                SetCursor(LoadCursorW(NULL, IDC_SIZENS));
                return TRUE;
            }
        }
        break;
    case WM_GETMINMAXINFO:
    {
        MINMAXINFO* minmax = (MINMAXINFO*)l_param;
        if (minmax) {
            minmax->ptMinTrackSize.x = 760;
            minmax->ptMinTrackSize.y = 618;
        }
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w_param) == IDC_COMMIT_SUBMIT && state) {
            queue_commit_execution(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_CANCEL) {
            DestroyWindow(hwnd);
        } else if (LOWORD(w_param) == IDC_COMMIT_NEW_BRANCH_ON && HIWORD(w_param) == BN_CLICKED && state) {
            update_branch_input_mode(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_AMEND_ON && HIWORD(w_param) == BN_CLICKED && state) {
            update_commit_submit_enabled(state);
            schedule_commit_status_refresh(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_SHOW_PROJECT_ON && HIWORD(w_param) == BN_CLICKED && state) {
            schedule_commit_status_refresh(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_FILTERS && HIWORD(w_param) == EN_CHANGE && state) {
            SetTimer(hwnd, IDT_COMMIT_FILTER_REFRESH, 250, NULL);
            InvalidateRect(state->filters, NULL, TRUE);
            RedrawWindow(state->filters, NULL, NULL, RDW_INVALIDATE | RDW_FRAME);
        } else if (LOWORD(w_param) == IDC_COMMIT_CHANGES_HEADER && state) {
            layout_commit_window(state);
            if (state->file_list) {
                InvalidateRect(state->file_list, NULL, TRUE);
                UpdateWindow(state->file_list);
            }
        }
        return 0;
    case CHV_MSG_COLUMN_CLICKED:
        if (state && !state->has_synthetic_headers) {
            int clicked_column = (int)w_param;
            if (clicked_column >= 0 && clicked_column < CHV_MAX_COLUMNS) {
                if (state->sort_column == clicked_column) {
                    state->sort_ascending = !state->sort_ascending;
                } else {
                    state->sort_column = clicked_column;
                    state->sort_ascending = TRUE;
                }
                if (state->changes_header) {
                    SendMessageW(state->changes_header, CHV_MSG_SET_SORT, MAKEWPARAM(state->sort_column, state->sort_ascending ? 1 : 0), 0);
                }
                apply_commit_sort(state);
            }
        }
        return 0;
    case CHV_MSG_ROW_CLICKED:
        if (state) {
            int row = (int)w_param;
            BOOL checkbox = (BOOL)l_param;
            wchar_t folder_path[2048];
            if (row >= 0 && get_synthetic_header_folder_path(state, row, folder_path, ARRAYSIZE(folder_path)) && checkbox == 2) {
                toggle_folder_collapsed(state, folder_path);
                update_folder_row_marker(state, folder_path);
                update_commit_counts_from_state(state);
                if (state->file_list) {
                    commit_changes_view_sync_scrollbar(state->file_list, state);
                    InvalidateRect(state->file_list, NULL, TRUE);
                    UpdateWindow(state->file_list);
                }
                return 0;
            }
            if (checkbox) {
                const wchar_t* folder = commit_item_folder_path_param(state, row);
                if (folder && folder[0]) {
                    set_folder_children_check_state(state, folder, commit_list_get_check(state, row));
                }
                update_commit_counts_from_state(state);
                update_commit_submit_enabled(state);
            }
        }
        return 0;
    case CHV_MSG_ROW_DBLCLICK:
        if (state && (int)w_param >= 0 && !l_param) {
            const wchar_t* folder = commit_item_folder_path_param(state, (int)w_param);
            if (folder && folder[0]) {
                wchar_t folder_path[2048];
                StringCchCopyW(folder_path, ARRAYSIZE(folder_path), folder);
                toggle_folder_collapsed(state, folder_path);
                update_folder_row_marker(state, folder_path);
                update_commit_counts_from_state(state);
                if (state->file_list) {
                    commit_changes_view_sync_scrollbar(state->file_list, state);
                    InvalidateRect(state->file_list, NULL, TRUE);
                    UpdateWindow(state->file_list);
                }
            } else {
                open_selected_commit_file_diff(state, (int)w_param);
            }
        }
        return 0;
    case CHV_MSG_SPACE_TOGGLE:
        if (state) {
            toggle_selected_commit_checkboxes(state);
            update_commit_counts_from_state(state);
            if (state->file_list) {
                InvalidateRect(state->file_list, NULL, FALSE);
            }
        }
        return 0;
    case WM_TIMER:
        if (w_param == IDT_COMMIT_FILTER_REFRESH && state) {
            KillTimer(hwnd, IDT_COMMIT_FILTER_REFRESH);
            append_commit_timing_log(L"commit filter refresh begin");
            refresh_commit_status(state);
            append_commit_timing_log(L"commit filter refresh end");
            return 0;
        } else if (w_param == IDT_COMMIT_STATUS_REFRESH && state) {
            KillTimer(hwnd, IDT_COMMIT_STATUS_REFRESH);
            append_commit_timing_log(L"commit status refresh begin");
            refresh_commit_status(state);
            append_commit_timing_log(L"commit status refresh end");
            return 0;
        }
        break;
    case COMMIT_MSG_EXECUTE:
        if (state) {
            perform_commit(state);
            if (IsWindow(hwnd)) {
                end_commit_button_push_visual(state);
            }
        }
        return 0;
    case COMMIT_CANCEL_MSG_EXECUTE:
        if (state) {
            end_cancel_button_push_visual(state);
            if (IsWindow(state->hwnd)) {
                DestroyWindow(state->hwnd);
            }
        }
        return 0;
    case CHV_MSG_ENTER_ACTIVATE:
        if (state) {
            HWND submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
            if (submit && IsWindowEnabled(submit)) {
                queue_commit_execution(state);
            } else {
                queue_cancel_execution(state);
            }
        }
        return 0;
    case WM_KEYDOWN:
        if (state) {
            if (w_param == VK_RETURN) {
                HWND submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
                if (submit && IsWindowEnabled(submit)) {
                    queue_commit_execution(state);
                } else {
                    queue_cancel_execution(state);
                }
                return 0;
            }
            if (w_param == VK_ESCAPE || w_param == VK_F5) {
                handle_commit_global_hotkey(hwnd, w_param);
                return 0;
            }
        }
        break;
    case WM_CONTEXTMENU:
        if (state && (HWND)w_param == state->file_list) {
            int x = GET_X_LPARAM(l_param);
            int y = GET_Y_LPARAM(l_param);
            POINT pt;
            if (x == -1 && y == -1) {
                RECT rect;
                GetWindowRect(state->file_list, &rect);
                x = rect.left + 24;
                y = rect.top + 24;
            }
            pt.x = x;
            pt.y = y;
            show_commit_list_context_menu(state, pt.x, pt.y);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (state && commit_splitter_hit_test(state, GET_Y_LPARAM(l_param))) {
            SetFocus(hwnd);
            state->splitter_drag_active = TRUE;
            state->splitter_origin_y = GET_Y_LPARAM(l_param);
            state->splitter_origin_value = state->message_height;
            SetCapture(hwnd);
            return 0;
        }
        if (state && state->edit && GetFocus() == state->edit) {
            SetFocus(hwnd);
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->splitter_drag_active && GetCapture() == hwnd) {
            RECT client;
            int dy = GET_Y_LPARAM(l_param) - state->splitter_origin_y;
            GetClientRect(hwnd, &client);
            state->message_height = clamp_commit_message_height_for_window(state->splitter_origin_value + dy, client.bottom - client.top);
            layout_commit_window(state);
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
            write_layout_int(GITPRIME_COMMIT_MESSAGE_HEIGHT_VALUE, state->message_height);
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
    case WM_NOTIFY:
        return 0;
    case WM_DRAWITEM:
    {
        const DRAWITEMSTRUCT* dis = (const DRAWITEMSTRUCT*)l_param;
        if (dis && dis->CtlID == IDC_COMMIT_COUNTS) {
            draw_commit_counts_label(dis);
        } else if (dis && dis->CtlID == IDC_COMMIT_SHOW_PROJECT_ON) {
            draw_whole_project_button(dis);
        } else {
            draw_dark_button(dis);
        }
        return TRUE;
    }
    case WM_DESTROY:
        if (state) {
            if (state->splitter_drag_active && GetCapture() == hwnd) {
                ReleaseCapture();
            }
            if (state->edit && g_commit_message_edit_prev_proc) {
                SetWindowLongPtrW(state->edit, GWLP_WNDPROC, (LONG_PTR)g_commit_message_edit_prev_proc);
                g_commit_message_edit_prev_proc = NULL;
            }
            if (state->edit) {
                RemovePropW(state->edit, L"gitPrimeCommitState");
            }
            clear_commit_file_rows(state);
            free_commit_changes_back_buffer(state);
            free(state->collapsed_folders);
            state->collapsed_folders = NULL;
            state->collapsed_folder_count = 0;
            state->collapsed_folder_capacity = 0;
            free(state);
        }
        if (g_commit_checkbox_image_list) {
            ImageList_Destroy(g_commit_checkbox_image_list);
            g_commit_checkbox_image_list = NULL;
            g_commit_checkbox_image_size = 0;
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

