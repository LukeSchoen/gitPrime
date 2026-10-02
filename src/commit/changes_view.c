static int commit_changes_row_height(CommitWindowState* state) {
    if (state && state->view_row_height > 0) {
        return state->view_row_height;
    }
    return COMMIT_CHANGES_DEFAULT_ROW_HEIGHT;
}

static BOOL commit_row_hidden_by_collapse(CommitWindowState* state, int index) {
    const wchar_t* row_path;
    int i;
    if (!state || index < 0 || (size_t)index >= state->row_count) {
        return FALSE;
    }
    row_path = commit_item_path_param(state, index);
    if (!row_path || !row_path[0]) {
        row_path = commit_item_folder_path_param(state, index);
    }
    if (!row_path || !row_path[0]) {
        return FALSE;
    }
    for (i = 0; i < (int)state->collapsed_folder_count; ++i) {
        const wchar_t* collapsed_path = state->collapsed_folders[i].path;
        if (!state->collapsed_folders[i].collapsed || !collapsed_path[0]) {
            continue;
        }
        if (_wcsicmp(row_path, collapsed_path) == 0) {
            continue;
        }
        if (path_is_within_folder(row_path, collapsed_path)) {
            return TRUE;
        }
    }
    return FALSE;
}

static int commit_visible_row_count(CommitWindowState* state) {
    int i;
    int visible = 0;
    if (!state) {
        return 0;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (!commit_row_hidden_by_collapse(state, i)) {
            ++visible;
        }
    }
    return visible;
}

static int commit_visible_to_actual_row(CommitWindowState* state, int visible_row) {
    int i;
    int at = 0;
    if (!state || visible_row < 0) {
        return -1;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        if (at == visible_row) {
            return i;
        }
        ++at;
    }
    return -1;
}

static int commit_actual_to_visible_row(CommitWindowState* state, int actual_row) {
    int i;
    int visible = 0;
    if (!state || actual_row < 0 || actual_row >= (int)state->row_count) {
        return -1;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        if (i == actual_row) {
            return visible;
        }
        ++visible;
    }
    return -1;
}

static int commit_adjacent_visible_row(CommitWindowState* state, int actual_row, int direction) {
    int visible_row;
    if (!state || direction == 0) {
        return -1;
    }
    visible_row = commit_actual_to_visible_row(state, actual_row);
    if (visible_row < 0) {
        return -1;
    }
    return commit_visible_to_actual_row(state, visible_row + (direction < 0 ? -1 : 1));
}

static void commit_changes_view_ensure_row_visible(HWND hwnd, CommitWindowState* state, int actual_row) {
    int visible_row;
    int row_h;
    RECT client;
    int scroll;
    int top;
    int bottom;
    int max_scroll;
    if (!hwnd || !state || actual_row < 0) {
        return;
    }
    visible_row = commit_actual_to_visible_row(state, actual_row);
    if (visible_row < 0) {
        return;
    }
    row_h = commit_changes_row_height(state);
    GetClientRect(hwnd, &client);
    scroll = GetScrollPos(hwnd, SB_VERT);
    top = visible_row * row_h;
    bottom = top + row_h;
    if (top < scroll) {
        scroll = top;
    } else if (bottom > scroll + (client.bottom - client.top)) {
        scroll = bottom - (client.bottom - client.top);
    }
    max_scroll = commit_changes_view_sync_scrollbar(hwnd, state);
    if (scroll < 0) {
        scroll = 0;
    }
    if (scroll > max_scroll) {
        scroll = max_scroll;
    }
    SetScrollPos(hwnd, SB_VERT, scroll, TRUE);
}

static void commit_changes_view_apply_drag_selection(CommitWindowState* state, HWND hwnd) {
    int row_h;
    int scroll;
    int top;
    int bottom;
    int first_visible;
    int last_visible;
    int vr;
    int first_actual = -1;

    if (!state || !hwnd) {
        return;
    }

    row_h = commit_changes_row_height(state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    top = min(state->drag_select_start.y, state->drag_select_end.y);
    bottom = max(state->drag_select_start.y, state->drag_select_end.y);
    first_visible = max(0, (top + scroll) / row_h);
    last_visible = max(0, (bottom + scroll) / row_h);

    if (first_visible > last_visible) {
        int t = first_visible;
        first_visible = last_visible;
        last_visible = t;
    }

    commit_list_clear_selection(state);
    for (vr = first_visible; vr <= last_visible; ++vr) {
        int actual = commit_visible_to_actual_row(state, vr);
        if (actual >= 0 && actual < (int)state->row_count) {
            state->rows[actual].selected = TRUE;
            if (first_actual < 0) {
                first_actual = actual;
            }
        }
    }
    state->selection_anchor = first_actual;
}

static void commit_changes_view_move_selection(HWND hwnd, CommitWindowState* state, int direction, BOOL extend) {
    int selected;
    int first_selected = -1;
    int last_selected = -1;
    int target = -1;

    if (!hwnd || !state || direction == 0 || state->row_count == 0) {
        return;
    }

    selected = commit_list_next_selected(state, -1);
    while (selected >= 0) {
        if (first_selected < 0) {
            first_selected = selected;
        }
        last_selected = selected;
        selected = commit_list_next_selected(state, selected);
    }

    if (extend) {
        int anchor = state->selection_anchor;
        if (anchor < 0) {
            anchor = (direction < 0) ? (last_selected >= 0 ? last_selected : 0) : (first_selected >= 0 ? first_selected : 0);
        }
        if (first_selected < 0) {
            target = anchor;
        } else if (direction < 0) {
            target = commit_adjacent_visible_row(state, first_selected, -1);
            if (target < 0) {
                target = first_selected;
            }
        } else {
            target = commit_adjacent_visible_row(state, last_selected, 1);
            if (target < 0) {
                target = last_selected;
            }
        }
        commit_list_select_range(state, anchor, target);
        state->selection_anchor = anchor;
    } else {
        if (first_selected < 0) {
            target = (direction < 0) ? commit_visible_to_actual_row(state, commit_visible_row_count(state) - 1) : commit_visible_to_actual_row(state, 0);
        } else if (first_selected != last_selected) {
            target = (direction < 0) ? commit_adjacent_visible_row(state, first_selected, -1) : commit_adjacent_visible_row(state, last_selected, 1);
        } else {
            target = commit_adjacent_visible_row(state, first_selected, direction);
        }
        if (target < 0) {
            target = (direction < 0) ? first_selected : last_selected;
        }
        if (target >= 0) {
            commit_list_select_only(state, target);
            state->selection_anchor = target;
        }
    }

    if (target >= 0) {
        commit_changes_view_ensure_row_visible(hwnd, state, target);
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

static int commit_row_checkbox_size(const CommitListRow* row) {
    if (row && row->is_folder_row) {
        return 18;
    }
    return 15;
}

static void draw_commit_checkbox(HDC dc, const RECT* box, BOOL checked) {
    HBRUSH fill_brush;
    HBRUSH border_brush;
    HPEN glyph_pen;
    HGDIOBJ old_pen;
    RECT inner;

    if (!dc || !box) {
        return;
    }

    fill_brush = CreateSolidBrush(g_commit_checkbox_fill_color);
    border_brush = CreateSolidBrush(g_commit_checkbox_border_color);
    FillRect(dc, box, fill_brush ? fill_brush : (HBRUSH)(COLOR_WINDOW + 1));
    FrameRect(dc, box, border_brush ? border_brush : (HBRUSH)(COLOR_WINDOWFRAME + 1));
    if (fill_brush) {
        DeleteObject(fill_brush);
    }
    if (border_brush) {
        DeleteObject(border_brush);
    }

    inner = *box;
    InflateRect(&inner, -3, -3);
    if (inner.right <= inner.left || inner.bottom <= inner.top) {
        return;
    }

    if (checked) {
        glyph_pen = CreatePen(PS_SOLID, 3, g_changes_add_color);
        old_pen = SelectObject(dc, glyph_pen);
        MoveToEx(dc, inner.left, inner.top + ((inner.bottom - inner.top) * 3 / 5), NULL);
        LineTo(dc, inner.left + ((inner.right - inner.left) / 3), inner.bottom);
        LineTo(dc, inner.right, inner.top);
        SelectObject(dc, old_pen);
        DeleteObject(glyph_pen);
    }
}

static int commit_changes_view_hit_row(HWND hwnd, int y) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    int top = 0;
    int scroll = GetScrollPos(hwnd, SB_VERT);
    int visible_row = (y + scroll - top) / commit_changes_row_height(state);
    return commit_visible_to_actual_row(state, visible_row);
}

static void commit_changes_view_invalidate_actual_row(HWND hwnd, CommitWindowState* state, int actual_row) {
    int visible_row;
    int row_h;
    int scroll;
    RECT client;
    RECT row_rect;

    if (!hwnd || !state || actual_row < 0) {
        return;
    }

    visible_row = commit_actual_to_visible_row(state, actual_row);
    if (visible_row < 0) {
        return;
    }

    row_h = commit_changes_row_height(state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    GetClientRect(hwnd, &client);
    row_rect.left = client.left;
    row_rect.right = client.right;
    row_rect.top = (visible_row * row_h) - scroll;
    row_rect.bottom = row_rect.top + row_h;
    InvalidateRect(hwnd, &row_rect, FALSE);
}

static void commit_changes_view_invalidate_selection_change(HWND hwnd, CommitWindowState* state, int old_selected, int new_selected) {
    if (old_selected >= 0) {
        commit_changes_view_invalidate_actual_row(hwnd, state, old_selected);
    }
    if (new_selected >= 0 && new_selected != old_selected) {
        commit_changes_view_invalidate_actual_row(hwnd, state, new_selected);
    }
}

static int commit_changes_view_sync_scrollbar(HWND hwnd, CommitWindowState* state) {
    RECT client;
    int row_h = commit_changes_row_height(state);
    int content_height;
    int content_width;
    int client_height;
    int client_width;
    int max_scroll;
    int max_hscroll;
    int scroll;
    int hscroll;
    SCROLLINFO si;

    if (!hwnd || !state) {
        ShowScrollBar(hwnd, SB_VERT, FALSE);
        ShowScrollBar(hwnd, SB_HORZ, FALSE);
        return 0;
    }

    GetClientRect(hwnd, &client);
    client_height = client.bottom - client.top;
    client_width = client.right - client.left;
    if (client_height < 0) {
        client_height = 0;
    }
    if (client_width < 0) {
        client_width = 0;
    }
    content_height = commit_visible_row_count(state) * row_h;
    content_width = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_TOTAL_WIDTH, 0, 0) : 0;
    max_scroll = max(0, content_height - client_height);
    max_hscroll = max(0, content_width - client_width);
    scroll = GetScrollPos(hwnd, SB_VERT);
    hscroll = GetScrollPos(hwnd, SB_HORZ);
    if (scroll < 0) {
        scroll = 0;
    }
    if (scroll > max_scroll) {
        scroll = max_scroll;
    }
    if (hscroll < 0) {
        hscroll = 0;
    }
    if (hscroll > max_hscroll) {
        hscroll = max_hscroll;
    }

    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_height - 1);
    si.nPage = (UINT)client_height;
    si.nPos = scroll;
    SetScrollInfo(hwnd, SB_VERT, &si, FALSE);
    ShowScrollBar(hwnd, SB_VERT, max_scroll > 0);

    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_width - 1);
    si.nPage = (UINT)client_width;
    si.nPos = hscroll;
    SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
    ShowScrollBar(hwnd, SB_HORZ, max_hscroll > 0);
    state->horizontal_scroll = hscroll;
    if (state->changes_header) {
        SendMessageW(state->changes_header, CHV_MSG_SET_HOFFSET, (WPARAM)hscroll, 0);
    }

    return max_scroll;
}

/* Rows the changes view shows while the file list is still on its way in. The Show Log
   changes pane has to hold the height the user gave it for these, so they must never be
   mistaken for the empty state that collapses the pane. */
static BOOL commit_row_is_loading_message(const CommitListRow* row) {
    if (!row || row->l_param || row->is_folder_row) {
        return FALSE;
    }
    return wcscmp(row->text[0], L"Loading...") == 0
        || wcscmp(row->text[0], L"Loading working tree...") == 0
        || wcscmp(row->text[0], L"Loading changes...") == 0;
}

/* The one case that shrinks the Show Log changes pane to its compact strip: a list that
   really has nothing to show. Loading rows and error rows keep the pane at its size. */
static BOOL commit_row_is_empty_changes_state(const CommitListRow* row) {
    if (!row || row->l_param || row->is_folder_row) {
        return FALSE;
    }
    return wcscmp(row->text[0], L"No changes") == 0
        || wcscmp(row->text[0], L"No changes match the current search.") == 0
        || wcscmp(row->text[0], L"No file changes.") == 0;
}

static BOOL commit_row_is_placeholder(const CommitListRow* row) {
    if (!row || row->l_param || row->is_folder_row) {
        return FALSE;
    }
    return commit_row_is_loading_message(row)
        || commit_row_is_empty_changes_state(row)
        || wcscmp(row->text[0], L"Unable to load commit changes.") == 0
        || wcscmp(row->text[0], L"Unable to load git status.") == 0;
}

/* File rows split the name so the stem and its extension can carry different tones.
   Placeholder rows are sentences such as "No file changes." whose trailing dot is
   punctuation, not an extension, so they keep a single tone end to end. The same
   applies to any name whose dot has nothing after it. */
static int commit_row_name_stem_chars(const CommitListRow* row, const wchar_t* file_name) {
    const wchar_t* dot;

    if (!file_name) {
        return 0;
    }
    if (commit_row_is_placeholder(row)) {
        return (int)wcslen(file_name);
    }
    dot = wcsrchr(file_name, L'.');
    if (dot && dot > file_name && dot[1] != L'\0') {
        return (int)(dot - file_name);
    }
    return (int)wcslen(file_name);
}

static void commit_changes_view_paint(HWND hwnd, CommitWindowState* state, HDC dc) {
    RECT client;
    int row_h = commit_changes_row_height(state);
    int i;
    int y;
    int scroll;
    int widths[5] = { 318, 63, 77, 113, 109 };
    HBRUSH divider_brush = CreateSolidBrush(g_commit_header_divider_color);
    GetClientRect(hwnd, &client);
    FillRect(dc, &client, g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1));
    if (!state) {
        return;
    }
    for (i = 0; i < 5 && state->changes_header; ++i) {
        int w = (int)SendMessageW(state->changes_header, CHV_MSG_GET_COLUMN_WIDTH, (WPARAM)i, 0);
        if (w > 0) widths[i] = w;
    }
    commit_changes_view_sync_scrollbar(hwnd, state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    y = -scroll;
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    for (i = 0; i < (int)state->row_count; ++i) {
        CommitListRow* row = &state->rows[i];
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        RECT rr = { 0, y, client.right, y + row_h };
        int x = -state->horizontal_scroll;
        int c;
        if (rr.bottom >= 0 && rr.top <= client.bottom) {
            HBRUSH row_brush = CreateSolidBrush(row->selected ? g_commit_row_selected_color : g_commit_panel_color);
            FillRect(dc, &rr, row_brush);
            DeleteObject(row_brush);
            for (c = 0; c < 5; ++c) {
                if (c == 0) {
                    int left_padding = 6 + (row->tree_depth * 14);
                    int box_size = commit_row_checkbox_size(row);
                    int box_top = y + ((row_h - box_size) / 2);
                    /* Keep the shell icon clear of the row edges when rows are tight. */
                    int icon_size = max(16, min(24, row_h - 6));
                    int icon_left;
                    RECT box = { x + left_padding, box_top, x + left_padding + box_size, box_top + box_size };
                    BOOL show_checkbox = !state->read_only_history && (row->is_folder_row || (commit_item_path_param(state, i) != NULL));
                    BOOL show_icon = !commit_row_is_placeholder(row);
                    RECT tr;
                    if (show_checkbox) {
                        tr.left = box.right + 7;
                        draw_commit_checkbox(dc, &box, row->checked);
                    } else {
                        tr.left = x + left_padding;
                    }
                    tr.top = y;
                    tr.right = x + widths[c] - 6;
                    tr.bottom = y + row_h - 1;
                    icon_left = tr.left;

                    {
                        SHFILEINFO file_info;
                        HICON row_icon = NULL;
                        UINT flags = SHGFI_ICON | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES;
                        DWORD attributes = FILE_ATTRIBUTE_NORMAL;
                        BOOL want_open_icon = FALSE;

                        ZeroMemory(&file_info, sizeof(file_info));
                        if (!show_icon) {
                            row_icon = NULL;
                        } else if (row->is_folder_row) {
                            const wchar_t* folder_path = commit_item_folder_path_param(state, i);
                            attributes = FILE_ATTRIBUTE_DIRECTORY;
                            if (folder_path && folder_path[0] && !is_folder_collapsed(state, folder_path)) {
                                want_open_icon = TRUE;
                            }
                            if (want_open_icon) {
                                flags |= SHGFI_OPENICON;
                            }
                            if (SHGetFileInfoW(L"folder", attributes, &file_info, sizeof(file_info), flags)) {
                                row_icon = file_info.hIcon;
                            }
                        } else {
                            const wchar_t* ext = path_extension(row->text[0]);
                            const wchar_t* icon_key = (ext && ext[0]) ? ext : row->text[0];
                            if (SHGetFileInfoW(icon_key, attributes, &file_info, sizeof(file_info), flags)) {
                                row_icon = file_info.hIcon;
                            }
                        }

                        if (row_icon) {
                            int icon_top = y + ((row_h - icon_size) / 2);
                            DrawIconEx(dc, icon_left, icon_top, row_icon, icon_size, icon_size, 0, NULL, DI_NORMAL);
                            DestroyIcon(row_icon);
                            tr.left += (icon_size + 6);
                        }
                    }

                    SetTextColor(dc, commit_row_is_placeholder(row) ? g_commit_tertiary_text_color : g_changes_path_text_color);
                    if (!row->is_folder_row) {
                        const wchar_t* file_name = row->text[0];
                        const wchar_t* slash = wcsrchr(file_name, L'/');
                        const wchar_t* backslash = wcsrchr(file_name, L'\\');
                        const wchar_t* last_sep = slash;
                        SIZE size = { 0, 0 };
                        int stem_chars;
                        int stem_px = 0;
                        int name_chars;
                        if (backslash && (!last_sep || backslash > last_sep)) {
                            last_sep = backslash;
                        }
                        if (last_sep) {
                            file_name = last_sep + 1;
                        }

                        name_chars = (int)wcslen(file_name);
                        stem_chars = commit_row_name_stem_chars(row, file_name);

                        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                        if (stem_chars > 0) {
                            GetTextExtentPoint32W(dc, file_name, stem_chars, &size);
                            stem_px = size.cx;
                            DrawTextW(dc, file_name, stem_chars, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        }

                        if (stem_chars < name_chars) {
                            RECT ext_rect = tr;
                            ext_rect.left += stem_px;
                            SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                            SetTextColor(dc, g_changes_detail_text_color);
                            DrawTextW(dc, file_name + stem_chars, -1, &ext_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        }
                    } else {
                        SetTextColor(dc, g_changes_detail_text_color);
                        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                        DrawTextW(dc, row->text[c], -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                    }
                } else {
                    RECT tr = { x + 8, y, x + widths[c] - 6, y + row_h - 1 };
                    if (c == 2) {
                        if (wcscmp(row->text[c], L"ADD") == 0) {
                            SetTextColor(dc, g_changes_add_color);
                        } else if (_wcsicmp(row->text[c], L"DEL") == 0) {
                            SetTextColor(dc, g_changes_delete_color);
                        } else if (_wcsicmp(row->text[c], L"rem") == 0) {
                            SetTextColor(dc, g_changes_delete_color);
                        } else if (wcscmp(row->text[c], L"EDIT") == 0) {
                            SetTextColor(dc, g_changes_edit_color);
                        } else if (wcscmp(row->text[c], L"edit") == 0) {
                            SetTextColor(dc, g_changes_edit_soft_color);
                        } else {
                            SetTextColor(dc, g_changes_detail_text_color);
                        }
                    } else {
                        if ((c == 3 || c == 4)
                            && wcscmp(row->text[2], L"EDIT") == 0
                            && row->text[c][0] != L'\0') {
                            SetTextColor(dc, g_changes_edit_color);
                        } else {
                            SetTextColor(dc, c == 3 ? g_changes_add_color : (c == 4 ? g_changes_delete_color : g_changes_detail_text_color));
                        }
                    }
                    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                    if ((c == 3 || c == 4) && is_size_preview_text(row->text[c])) {
                        wchar_t number_part[16];
                        wchar_t unit_part[8];
                        SIZE number_size = { 0, 0 };
                        SIZE unit_size = { 0, 0 };
                        RECT number_rect = tr;
                        RECT unit_rect = tr;
                        if (split_size_preview_text(row->text[c], number_part, ARRAYSIZE(number_part), unit_part, ARRAYSIZE(unit_part))) {
                            GetTextExtentPoint32W(dc, number_part, (int)wcslen(number_part), &number_size);
                            GetTextExtentPoint32W(dc, unit_part, (int)wcslen(unit_part), &unit_size);
                            number_rect.right = tr.right - unit_size.cx - 2;
                            unit_rect.left = tr.right - unit_size.cx;
                            SetTextColor(dc, g_changes_size_text_color);
                            DrawTextW(dc, number_part, -1, &number_rect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                            SetTextColor(dc, g_changes_size_unit_color);
                            DrawTextW(dc, unit_part, -1, &unit_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        } else {
                            DrawTextW(dc, row->text[c], -1, &tr, (c >= 3 ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        }
                    } else {
                        DrawTextW(dc, row->text[c], -1, &tr, (c >= 3 ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                    }
                }
                x += widths[c];
            }
            if (divider_brush) {
                RECT separator = { 0, y + row_h - 1, client.right, y + row_h };
                FillRect(dc, &separator, divider_brush);
            }
        }
        y += row_h;
    }
    if (divider_brush) {
        DeleteObject(divider_brush);
    }
    if (state->drag_select_box_visible) {
        RECT box;
        HPEN pen = CreatePen(PS_DOT, 1, g_commit_drag_box_color);
        HGDIOBJ old_pen = pen ? SelectObject(dc, pen) : NULL;
        HGDIOBJ old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        box.left = min(state->drag_select_start.x, state->drag_select_end.x);
        box.right = max(state->drag_select_start.x, state->drag_select_end.x);
        box.top = min(state->drag_select_start.y, state->drag_select_end.y);
        box.bottom = max(state->drag_select_start.y, state->drag_select_end.y);
        Rectangle(dc, box.left, box.top, box.right, box.bottom);
        if (old_brush) {
            SelectObject(dc, old_brush);
        }
        if (old_pen) {
            SelectObject(dc, old_pen);
        }
        if (pen) {
            DeleteObject(pen);
        }
    }
}

static LRESULT CALLBACK commit_changes_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_LBUTTONDOWN:
        if (state) {
            SetFocus(hwnd);
            int row = commit_changes_view_hit_row(hwnd, GET_Y_LPARAM(l_param));
            if (row >= 0 && row < (int)state->row_count) {
                int x = GET_X_LPARAM(l_param) + state->horizontal_scroll;
                CommitListRow* clicked = commit_list_row_at(state, row);
                int old_selected = commit_list_next_selected(state, -1);
                BOOL full_redraw = FALSE;
                int indent = clicked ? (6 + (clicked->tree_depth * 14)) : 6;
                int box_size = commit_row_checkbox_size(clicked);
                int checkbox_hit = !state->read_only_history && (x >= indent && x <= (indent + box_size + 3));
                int folder_label_hit = 0;
                if (clicked && clicked->is_folder_row && !checkbox_hit) {
                    int path_width = 318;
                    if (state->changes_header) {
                        int header_width = (int)SendMessageW(state->changes_header, CHV_MSG_GET_COLUMN_WIDTH, (WPARAM)0, 0);
                        if (header_width > 0) {
                            path_width = header_width;
                        }
                    }
                    folder_label_hit = (x >= (indent + box_size + 7) && x <= (path_width - 6));
                }
                if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) {
                    int anchor = (state->selection_anchor >= 0) ? state->selection_anchor : row;
                    commit_list_select_range(state, anchor, row);
                    full_redraw = TRUE;
                } else if ((GetKeyState(VK_CONTROL) & 0x8000) != 0) {
                    commit_list_toggle_selected(state, row);
                    state->selection_anchor = row;
                    full_redraw = TRUE;
                } else {
                    commit_list_select_only(state, row);
                    state->selection_anchor = row;
                }
                if (checkbox_hit) {
                    commit_list_set_check(state, row, !commit_list_get_check(state, row));
                    full_redraw = TRUE;
                }
                if (!checkbox_hit && !folder_label_hit) {
                    state->drag_select_active = TRUE;
                    state->drag_select_box_visible = FALSE;
                    state->drag_select_start.x = GET_X_LPARAM(l_param);
                    state->drag_select_start.y = GET_Y_LPARAM(l_param);
                    state->drag_select_end = state->drag_select_start;
                    SetCapture(hwnd);
                }
                if (full_redraw) {
                    InvalidateRect(hwnd, NULL, FALSE);
                } else {
                    commit_changes_view_invalidate_selection_change(hwnd, state, old_selected, row);
                }
                SendMessageW(GetParent(hwnd), CHV_MSG_ROW_CLICKED, (WPARAM)row, (LPARAM)(checkbox_hit ? 1 : (folder_label_hit ? 2 : 0)));
            } else {
                int old_selected = commit_list_next_selected(state, -1);
                commit_list_clear_selection(state);
                state->selection_anchor = -1;
                state->drag_select_active = TRUE;
                state->drag_select_box_visible = FALSE;
                state->drag_select_start.x = GET_X_LPARAM(l_param);
                state->drag_select_start.y = GET_Y_LPARAM(l_param);
                state->drag_select_end = state->drag_select_start;
                SetCapture(hwnd);
                commit_changes_view_invalidate_selection_change(hwnd, state, old_selected, -1);
            }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (state && state->drag_select_active && GetCapture() == hwnd) {
            int dx = abs(GET_X_LPARAM(l_param) - state->drag_select_start.x);
            int dy = abs(GET_Y_LPARAM(l_param) - state->drag_select_start.y);
            state->drag_select_end.x = GET_X_LPARAM(l_param);
            state->drag_select_end.y = GET_Y_LPARAM(l_param);
            if (dx > 3 || dy > 3) {
                state->drag_select_box_visible = TRUE;
                commit_changes_view_apply_drag_selection(state, hwnd);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (state && state->drag_select_active) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            if (state->drag_select_box_visible) {
                commit_changes_view_apply_drag_selection(state, hwnd);
            }
            state->drag_select_active = FALSE;
            state->drag_select_box_visible = FALSE;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_RBUTTONDOWN:
        if (state) {
            int row = commit_changes_view_hit_row(hwnd, GET_Y_LPARAM(l_param));
            if (row >= 0 && row < (int)state->row_count && !state->rows[row].selected) {
                commit_list_select_only(state, row);
                state->selection_anchor = row;
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (row < 0 || row >= (int)state->row_count) {
                commit_list_clear_selection(state);
                state->selection_anchor = -1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            SetFocus(hwnd);
        }
        return 0;
    case WM_CONTEXTMENU:
        if (state) {
            POINT pt;
            int row;
            pt.x = GET_X_LPARAM(l_param);
            pt.y = GET_Y_LPARAM(l_param);
            if (pt.x == -1 && pt.y == -1) {
                RECT rect;
                GetWindowRect(hwnd, &rect);
                pt.x = rect.left + 24;
                pt.y = rect.top + 24;
            } else {
                ScreenToClient(hwnd, &pt);
                row = commit_changes_view_hit_row(hwnd, pt.y);
                if (row >= 0 && row < (int)state->row_count && !state->rows[row].selected) {
                    commit_list_select_only(state, row);
                    state->selection_anchor = row;
                    InvalidateRect(hwnd, NULL, FALSE);
                } else if (row < 0 || row >= (int)state->row_count) {
                    commit_list_clear_selection(state);
                    state->selection_anchor = -1;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                ClientToScreen(hwnd, &pt);
            }
            show_commit_list_context_menu(state, pt.x, pt.y);
            return 0;
        }
        break;
    case WM_LBUTTONDBLCLK:
        if (state) {
            int row = commit_changes_view_hit_row(hwnd, GET_Y_LPARAM(l_param));
            int checkbox_hit = 0;
            if (row >= 0 && row < (int)state->row_count) {
                int x = GET_X_LPARAM(l_param) + state->horizontal_scroll;
                CommitListRow* clicked = commit_list_row_at(state, row);
                int old_selected = commit_list_next_selected(state, -1);
                BOOL full_redraw = FALSE;
                int indent = clicked ? (6 + (clicked->tree_depth * 14)) : 6;
                int box_size = commit_row_checkbox_size(clicked);
                checkbox_hit = !state->read_only_history && (x >= indent && x <= (indent + box_size + 3));
            }
            SendMessageW(GetParent(hwnd), CHV_MSG_ROW_DBLCLICK, (WPARAM)row, (LPARAM)checkbox_hit);
        }
        return 0;
    case WM_KEYDOWN:
        if (w_param == VK_SPACE) SendMessageW(GetParent(hwnd), CHV_MSG_SPACE_TOGGLE, 0, 0);
        if (w_param == VK_RETURN) SendMessageW(GetParent(hwnd), CHV_MSG_ENTER_ACTIVATE, 0, 0);
        if (state && (w_param == VK_UP || w_param == VK_DOWN)) {
            commit_changes_view_move_selection(hwnd, state, w_param == VK_UP ? -1 : 1, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
        }
        return 0;
    case WM_MOUSEWHEEL:
    {
        int scroll = GetScrollPos(hwnd, SB_VERT) - (GET_WHEEL_DELTA_WPARAM(w_param) / 120) * (commit_changes_row_height(state) * 3);
        int max_scroll = commit_changes_view_sync_scrollbar(hwnd, state);
        if (scroll < 0) scroll = 0;
        if (scroll > max_scroll) scroll = max_scroll;
        SetScrollPos(hwnd, SB_VERT, scroll, TRUE);
        InvalidateRect(hwnd, NULL, FALSE);
        PostMessageW(hwnd, CHV_MSG_LOAD_VISIBLE_STATS, 0, 0);
        return 0;
    }
    case WM_VSCROLL:
        if (state) {
            SCROLLINFO si;
            int scroll;
            int line = commit_changes_row_height(state);
            int page;
            int max_scroll = commit_changes_view_sync_scrollbar(hwnd, state);
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_VERT, &si);
            scroll = si.nPos;
            page = (si.nPage > 0) ? (int)si.nPage : line * 3;
            switch (LOWORD(w_param)) {
            case SB_TOP: scroll = 0; break;
            case SB_BOTTOM: scroll = max_scroll; break;
            case SB_LINEUP: scroll -= line; break;
            case SB_LINEDOWN: scroll += line; break;
            case SB_PAGEUP: scroll -= page; break;
            case SB_PAGEDOWN: scroll += page; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                scroll = si.nTrackPos;
                break;
            default:
                return 0;
            }
            if (scroll < 0) scroll = 0;
            if (scroll > max_scroll) scroll = max_scroll;
            SetScrollPos(hwnd, SB_VERT, scroll, TRUE);
            InvalidateRect(hwnd, NULL, FALSE);
            PostMessageW(hwnd, CHV_MSG_LOAD_VISIBLE_STATS, 0, 0);
        }
        return 0;
    case CHV_MSG_LOAD_VISIBLE_STATS:
        if (state) {
            load_visible_history_numstats(state, hwnd);
        }
        return 0;
    case WM_HSCROLL:
        if (state) {
            SCROLLINFO si;
            int scroll;
            int line = 24;
            int page;
            int total_width = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_TOTAL_WIDTH, 0, 0) : 0;
            RECT client;
            int max_scroll;
            GetClientRect(hwnd, &client);
            max_scroll = max(0, total_width - (client.right - client.left));
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_HORZ, &si);
            scroll = si.nPos;
            page = (si.nPage > 0) ? (int)si.nPage : 120;
            switch (LOWORD(w_param)) {
            case SB_LEFT: scroll = 0; break;
            case SB_RIGHT: scroll = max_scroll; break;
            case SB_LINELEFT: scroll -= line; break;
            case SB_LINERIGHT: scroll += line; break;
            case SB_PAGELEFT: scroll -= page; break;
            case SB_PAGERIGHT: scroll += page; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                scroll = si.nTrackPos;
                break;
            default:
                return 0;
            }
            if (scroll < 0) scroll = 0;
            if (scroll > max_scroll) scroll = max_scroll;
            SetScrollPos(hwnd, SB_HORZ, scroll, TRUE);
            state->horizontal_scroll = scroll;
            if (state->changes_header) {
                SendMessageW(state->changes_header, CHV_MSG_SET_HOFFSET, (WPARAM)scroll, 0);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        RECT client;
        HDC dc = BeginPaint(hwnd, &ps);
        HDC mem_dc = CreateCompatibleDC(dc);
        int width;
        int height;
        GetClientRect(hwnd, &client);
        width = max(1, client.right - client.left);
        height = max(1, client.bottom - client.top);
        if (state && (!state->changes_back_bitmap || state->changes_back_width != width || state->changes_back_height != height)) {
            free_commit_changes_back_buffer(state);
            state->changes_back_bitmap = CreateCompatibleBitmap(dc, width, height);
            state->changes_back_width = state->changes_back_bitmap ? width : 0;
            state->changes_back_height = state->changes_back_bitmap ? height : 0;
        }
        if (mem_dc && state && state->changes_back_bitmap) {
            HGDIOBJ old_bmp = SelectObject(mem_dc, state->changes_back_bitmap);
            commit_changes_view_paint(hwnd, state, mem_dc);
            BitBlt(dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
            if (old_bmp) {
                SelectObject(mem_dc, old_bmp);
            }
            DeleteDC(mem_dc);
        } else {
            if (mem_dc) {
                commit_changes_view_paint(hwnd, state, mem_dc);
                BitBlt(dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
                DeleteDC(mem_dc);
            } else {
                commit_changes_view_paint(hwnd, state, dc);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

