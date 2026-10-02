static BOOL log_ref_matches_current_branch(const wchar_t* ref, const wchar_t* current_branch) {
    wchar_t expected[256];
    const wchar_t* normalized_ref;
    if (!ref || !current_branch || !current_branch[0]) {
        return FALSE;
    }
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    if (wcsncmp(normalized_ref, L"HEAD -> ", 8) == 0) {
        normalized_ref += 8;
    }
    if (_wcsicmp(normalized_ref, current_branch) == 0) {
        return TRUE;
    }
    StringCchPrintfW(expected, ARRAYSIZE(expected), L"HEAD -> %s", current_branch);
    if (_wcsicmp(normalized_ref, expected) == 0) {
        return TRUE;
    }
    StringCchPrintfW(expected, ARRAYSIZE(expected), L"refs/heads/%s", current_branch);
    return _wcsicmp(normalized_ref, expected) == 0;
}

static BOOL log_ref_is_local_branch(const wchar_t* ref) {
    const wchar_t* normalized_ref;

    if (!ref || !ref[0]) {
        return FALSE;
    }
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    if (wcsncmp(normalized_ref, L"HEAD -> ", 8) == 0) {
        return TRUE;
    }
    return wcsncmp(normalized_ref, L"refs/heads/", 11) == 0;
}

static BOOL log_ref_is_remote_branch(const wchar_t* ref) {
    const wchar_t* normalized_ref;

    if (!ref || !ref[0]) {
        return FALSE;
    }
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    return wcsncmp(normalized_ref, L"refs/remotes/", 13) == 0;
}

static BOOL log_ref_local_branch_name(const wchar_t* ref, wchar_t* branch, size_t branch_count) {
    const wchar_t* normalized_ref;

    if (!ref || !branch || branch_count == 0) {
        return FALSE;
    }
    branch[0] = L'\0';
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    if (wcsncmp(normalized_ref, L"HEAD -> ", 8) == 0) {
        normalized_ref += 8;
        while (*normalized_ref == L' ') {
            ++normalized_ref;
        }
    } else if (wcsncmp(normalized_ref, L"refs/heads/", 11) != 0) {
        return FALSE;
    }
    if (wcsncmp(normalized_ref, L"refs/heads/", 11) == 0) {
        normalized_ref += 11;
    }
    if (!normalized_ref[0]) {
        return FALSE;
    }
    StringCchCopyW(branch, branch_count, normalized_ref);
    return TRUE;
}

static BOOL log_commit_has_local_branch(const CommitEntry* entry) {
    wchar_t refs_copy[512];
    wchar_t* context;
    wchar_t* token;

    if (!entry || !entry->refs[0]) {
        return FALSE;
    }

    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), entry->refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token) {
        if (log_ref_is_local_branch(token)) {
            return TRUE;
        }
        token = wcstok_s(NULL, L",", &context);
    }
    return FALSE;
}

static BOOL log_commit_local_branch_name(LogWindowState* state, const CommitEntry* entry, wchar_t* branch, size_t branch_count) {
    wchar_t refs_copy[512];
    wchar_t first_branch[256];
    wchar_t* context;
    wchar_t* token;

    if (!entry || !branch || branch_count == 0 || !entry->refs[0]) {
        return FALSE;
    }
    branch[0] = L'\0';
    first_branch[0] = L'\0';

    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), entry->refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token) {
        wchar_t candidate[256];
        if (log_ref_local_branch_name(token, candidate, ARRAYSIZE(candidate))) {
            if (!first_branch[0]) {
                StringCchCopyW(first_branch, ARRAYSIZE(first_branch), candidate);
            }
            if (state && state->current_branch[0] && _wcsicmp(candidate, state->current_branch) == 0) {
                StringCchCopyW(branch, branch_count, candidate);
                return TRUE;
            }
        }
        token = wcstok_s(NULL, L",", &context);
    }

    if (!first_branch[0]) {
        return FALSE;
    }
    StringCchCopyW(branch, branch_count, first_branch);
    return TRUE;
}

static BOOL log_commit_is_current_branch_tip(LogWindowState* state, const CommitEntry* entry) {
    wchar_t refs_copy[512];
    wchar_t* context;
    wchar_t* token;

    if (!state || !entry || !state->current_branch[0] || !entry->refs[0]) {
        return FALSE;
    }

    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), entry->refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token) {
        if (log_ref_matches_current_branch(token, state->current_branch)) {
            return TRUE;
        }
        token = wcstok_s(NULL, L",", &context);
    }
    return FALSE;
}

/* Show Log subjects: the current-branch tip keeps its bright tone, every other message steps down. */
static COLORREF log_entry_message_color(LogWindowState* state, const CommitEntry* entry) {
    return log_commit_is_current_branch_tip(state, entry) ? g_commit_tip_subject_color : g_log_message_text_color;
}

static BOOL normalize_log_ref_label(const wchar_t* ref, wchar_t* label, size_t label_count) {
    const wchar_t* normalized;

    if (!ref || !label || label_count == 0) {
        return FALSE;
    }

    normalized = ref;
    while (*normalized == L' ') {
        ++normalized;
    }
    if (wcsncmp(normalized, L"HEAD -> ", 8) == 0) {
        normalized += 8;
        while (*normalized == L' ') {
            ++normalized;
        }
    } else if (_wcsicmp(normalized, L"HEAD") == 0) {
        return FALSE;
    }

    if (wcsncmp(normalized, L"refs/heads/", 11) == 0) {
        normalized += 11;
    } else if (wcsncmp(normalized, L"refs/remotes/", 13) == 0) {
        normalized += 13;
    }

    StringCchCopyW(label, label_count, normalized);
    return label[0] != L'\0';
}

static void draw_log_ref_pills(LogWindowState* state, HDC dc, const wchar_t* refs, RECT* rect) {
    wchar_t refs_copy[512];
    wchar_t* context;
    wchar_t* token;
    HGDIOBJ old_font;

    if (!refs || !refs[0] || !rect) {
        return;
    }

    old_font = SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token && rect->left < rect->right - 20) {
        wchar_t label[256];
        SIZE size = { 0, 0 };
        RECT pill;
        HBRUSH brush;
        HPEN pen;
        HGDIOBJ old_pen;
        HGDIOBJ old_brush;
        COLORREF fill;
        COLORREF text_color;
        int pill_right;
        BOOL is_current_branch;
        if (!normalize_log_ref_label(token, label, ARRAYSIZE(label))) {
            token = wcstok_s(NULL, L",", &context);
            continue;
        }
        is_current_branch = log_ref_matches_current_branch(label, state->current_branch);
        SelectObject(dc, is_current_branch && g_ui_bold_font ? g_ui_bold_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)));
        GetTextExtentPoint32W(dc, label, (int)wcslen(label), &size);
        pill.left = rect->left;
        pill.top = rect->top + 3;
        pill.right = min(rect->right, pill.left + size.cx + 16);
        pill.bottom = rect->bottom - 3;
        if (is_current_branch) {
            fill = NIGHT_BRANCH_FILL;
            text_color = NIGHT_BRANCH_TEXT;
        } else {
            fill = NIGHT_REF_FILL;
            text_color = NIGHT_REF_TEXT;
        }
        brush = CreateSolidBrush(fill);
        pen = CreatePen(PS_SOLID, 1, blend_color(text_color, fill, 6));
        if (pen) {
            old_pen = SelectObject(dc, pen);
            old_brush = SelectObject(dc, brush ? brush : GetStockObject(NULL_BRUSH));
            RoundRect(dc, pill.left, pill.top, pill.right, pill.bottom, 10, 10);
            if (old_brush) SelectObject(dc, old_brush);
            if (old_pen) SelectObject(dc, old_pen);
            DeleteObject(pen);
        }
        if (brush) DeleteObject(brush);
        pill_right = pill.right;
        InflateRect(&pill, -8, 0);
        SetTextColor(dc, text_color);
        DrawTextW(dc, label, -1, &pill, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        rect->left = pill_right + 6;
        token = wcstok_s(NULL, L",", &context);
    }
    if (old_font) {
        SelectObject(dc, old_font);
    }
}

static void draw_log_date_text(HDC dc, const wchar_t* date, const RECT* rect, BOOL selected_row) {
    const wchar_t* rest;
    int day_length;
    SIZE day_size = { 0, 0 };
    RECT day_rect;
    RECT rest_rect;

    if (!dc || !date || !rect) {
        return;
    }

    rest = wcschr(date, L'-');
    if (!rest || rest == date) {
        rest_rect = *rect;
        SetTextColor(dc, log_metadata_text_color(g_commit_tertiary_text_color, selected_row));
        DrawTextW(dc, date, -1, &rest_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        return;
    }

    day_length = (int)(rest - date);
    day_rect = *rect;
    SetTextColor(dc, log_metadata_highlight_color(selected_row));
    DrawTextW(dc, date, day_length, &day_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GetTextExtentPoint32W(dc, date, day_length, &day_size);

    rest_rect = *rect;
    rest_rect.left += day_size.cx;
    SetTextColor(dc, log_metadata_text_color(g_commit_tertiary_text_color, selected_row));
    DrawTextW(dc, rest, -1, &rest_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

/* Mirrors the date column: the hour and the AM/PM suffix carry the accent tone while the
   minutes stay in the dim metadata tone. */
static void draw_log_time_text(HDC dc, const wchar_t* time, const RECT* rect, BOOL selected_row) {
    const wchar_t* colon;
    const wchar_t* suffix;
    int hour_length;
    int minute_length;
    SIZE segment_size = { 0, 0 };
    RECT segment;
    COLORREF highlight = log_metadata_highlight_color(selected_row);
    COLORREF dim = log_metadata_text_color(g_commit_tertiary_text_color, selected_row);

    if (!dc || !time || !rect) {
        return;
    }

    colon = wcschr(time, L':');
    if (!colon || colon == time) {
        segment = *rect;
        SetTextColor(dc, dim);
        DrawTextW(dc, time, -1, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        return;
    }

    hour_length = (int)(colon - time);
    segment = *rect;
    SetTextColor(dc, highlight);
    DrawTextW(dc, time, hour_length, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GetTextExtentPoint32W(dc, time, hour_length, &segment_size);
    segment.left += segment_size.cx;

    suffix = wcschr(colon, L' ');
    minute_length = suffix ? (int)(suffix - colon) : -1;
    SetTextColor(dc, dim);
    DrawTextW(dc, colon, minute_length, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (suffix) {
        GetTextExtentPoint32W(dc, colon, (int)(suffix - colon), &segment_size);
        segment.left += segment_size.cx;
        ++suffix;
        SetTextColor(dc, highlight);
        DrawTextW(dc, suffix, -1, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
}

static int log_next_visible_commit_index(LogWindowState* state, int start_index) {
    int i;

    if (!state) {
        return -1;
    }
    for (i = start_index + 1; i < (int)state->commit_count; ++i) {
        if (log_commit_matches_filter(state, &state->commits[i])) {
            return i;
        }
    }
    return -1;
}

static void paint_log_graph_view(HWND hwnd, LogWindowState* state, HDC dc) {
    RECT client;
    int row_h = log_row_height();
    int header_h = log_header_height();
    int graph_width;
    int y;
    int content_y;
    int i;
    int visible_index = 0;
    int previous_visible_commit = -1;
    int total_width;
    int hscroll;
    int content_left;
    HBRUSH divider = CreateSolidBrush(g_commit_header_divider_color);
    HBRUSH header_brush = CreateSolidBrush(g_commit_header_bg_color);

    GetClientRect(hwnd, &client);
    FillRect(dc, &client, g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1));
    if (!state) {
        if (divider) DeleteObject(divider);
        return;
    }
    log_sync_scrollbar(hwnd, state);
    ensure_log_column_widths(state);
    if (state->graph_width < 52 + (max(state->max_lane, 0) + 1) * 18) {
        state->graph_width = 52 + (max(state->max_lane, 0) + 1) * 18;
    }
    graph_width = state->graph_width;
    total_width = log_total_column_width(state);
    hscroll = state->horizontal_scroll;
    content_left = -hscroll;
    y = header_h - state->log_scroll;
    content_y = y;
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));

    {
        RECT header = { 0, 0, client.right, header_h };
        RECT graph_header = { content_left + 8, 0, content_left + state->graph_width - 8, header_h };
        RECT message_header = { content_left + state->graph_width + 8, 0, content_left + state->graph_width + state->message_width - 8, header_h };
        RECT time_header = { content_left + state->graph_width + state->message_width + 8, 0, content_left + state->graph_width + state->message_width + state->time_width - 8, header_h };
        RECT date_header = { content_left + state->graph_width + state->message_width + state->time_width + 8, 0, content_left + state->graph_width + state->message_width + state->time_width + state->date_width - 8, header_h };
        RECT author_header = { content_left + state->graph_width + state->message_width + state->time_width + state->date_width + 8, 0, min(client.right - 8, content_left + total_width - 8), header_h };
        FillRect(dc, &header, header_brush ? header_brush : (g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1)));
        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(dc, g_commit_header_text_color);
        DrawTextW(dc, L"Graph", -1, &graph_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        DrawTextW(dc, L"Message", -1, &message_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DrawTextW(dc, L"Author", -1, &author_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DrawTextW(dc, L"Date", -1, &date_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DrawTextW(dc, L"Time", -1, &time_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (divider) {
            RECT line = { 0, header_h - 1, client.right, header_h };
            FillRect(dc, &line, divider);
        }
        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    }

    if (log_working_tree_row_visible(state)) {
        RECT rr;
        rr.left = 0;
        rr.top = content_y;
        rr.right = client.right;
        rr.bottom = rr.top + log_working_tree_row_height();
        if (rr.bottom >= 0 && rr.top <= client.bottom) {
            HBRUSH row_brush = CreateSolidBrush(state->selected_index == -2 ? g_commit_row_selected_color : g_commit_panel_color);
            RECT message_rect = { content_left + state->graph_width + 8, rr.top, content_left + state->graph_width + state->message_width - 8, rr.bottom };
            FillRect(dc, &rr, row_brush ? row_brush : (HBRUSH)(COLOR_WINDOW + 1));
            if (row_brush) {
                DeleteObject(row_brush);
            }
            SetTextColor(dc, g_commit_text_color);
            SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
            DrawTextW(dc, L"Working Tree Changes", -1, &message_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
            SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
            if (divider) {
                RECT line = { 0, rr.bottom - 1, client.right, rr.bottom };
                FillRect(dc, &line, divider);
            }
        }
        content_y += log_working_tree_row_height();
        ++visible_index;
    }

    for (i = 0; i < (int)state->commit_count; ++i) {
        CommitEntry* entry = &state->commits[i];
        RECT rr;
        int lane;

        if (!log_commit_matches_filter(state, entry)) {
            continue;
        }

        rr.left = 0;
        rr.top = content_y;
        rr.right = client.right;
        rr.bottom = rr.top + row_h;
        y = rr.top;

        if (rr.bottom >= 0 && rr.top <= client.bottom) {
            BOOL row_selected = (i == state->selected_index);
            COLORREF row_surface = row_selected ? g_commit_row_selected_color : g_commit_panel_color;
            HBRUSH row_brush = CreateSolidBrush(row_surface);
            FillRect(dc, &rr, row_brush);
            DeleteObject(row_brush);

            for (lane = 0; lane <= state->max_lane && lane < 16; ++lane) {
                int x = content_left + 18 + lane * 18;
                int mid_y = rr.top + (row_h / 2);
                int next_visible_commit = log_next_visible_commit_index(state, i);
                BOOL lane_active = ((entry->active_lanes & (1u << lane)) != 0 || lane == entry->graph_lane);
                BOOL connects_from_previous = previous_visible_commit >= 0 && ((state->commits[previous_visible_commit].active_lanes & (1u << lane)) != 0);
                BOOL connects_to_next = next_visible_commit >= 0 && ((state->commits[next_visible_commit].active_lanes & (1u << lane)) != 0);
                HPEN pen = CreatePen(PS_SOLID, 2, log_lane_color(lane));
                HGDIOBJ old_pen = pen ? SelectObject(dc, pen) : NULL;
                if (lane_active) {
                    if ((entry->merge_lanes & (1u << lane)) != 0) {
                        int graph_x = content_left + 18 + entry->graph_lane * 18;
                        if (connects_from_previous) {
                            MoveToEx(dc, x, rr.top, NULL);
                            LineTo(dc, x, mid_y);
                        }
                        MoveToEx(dc, x, mid_y, NULL);
                        LineTo(dc, graph_x, mid_y);
                    } else {
                        if (connects_from_previous) {
                            MoveToEx(dc, x, rr.top, NULL);
                            LineTo(dc, x, mid_y);
                        }
                        if (connects_to_next) {
                            MoveToEx(dc, x, mid_y, NULL);
                            LineTo(dc, x, rr.bottom);
                        }
                    }
                }
                if (old_pen) SelectObject(dc, old_pen);
                if (pen) DeleteObject(pen);
            }
            {
                int x = content_left + 18 + entry->graph_lane * 18;
                int node_y = rr.top + (row_h / 2);
                HBRUSH circle = CreateSolidBrush(log_lane_color(entry->graph_lane));
                HPEN circle_pen = CreatePen(PS_SOLID, 1, log_lane_color(entry->graph_lane));
                HGDIOBJ old_brush = circle ? SelectObject(dc, circle) : NULL;
                HGDIOBJ old_circle_pen = circle_pen ? SelectObject(dc, circle_pen) : NULL;
                Ellipse(dc, x - 4, node_y - 4, x + 5, node_y + 5);
                if (old_circle_pen) SelectObject(dc, old_circle_pen);
                if (old_brush) SelectObject(dc, old_brush);
                if (circle_pen) DeleteObject(circle_pen);
                if (circle) DeleteObject(circle);
            }

            {
                RECT message_rect = { content_left + state->graph_width + 8, rr.top, content_left + state->graph_width + state->message_width - 8, rr.bottom };
                RECT time_rect = { content_left + state->graph_width + state->message_width + 8, rr.top, content_left + state->graph_width + state->message_width + state->time_width - 8, rr.bottom };
                RECT date_rect = { content_left + state->graph_width + state->message_width + state->time_width + 8, rr.top, content_left + state->graph_width + state->message_width + state->time_width + state->date_width - 8, rr.bottom };
                RECT author_rect = { content_left + state->graph_width + state->message_width + state->time_width + state->date_width + 8, rr.top, min(client.right - 8, content_left + total_width - 8), rr.bottom };
                SetTextColor(dc, g_commit_muted_text_color);
                draw_log_ref_pills(state, dc, entry->refs, &message_rect);
                SetTextColor(dc, log_entry_message_color(state, entry));
                SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                DrawTextW(dc, entry->subject, -1, &message_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                SetTextColor(dc, g_commit_muted_text_color);
                SelectObject(dc, g_ui_small_font ? g_ui_small_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)));
                SetTextColor(dc, row_selected
                                     ? log_metadata_text_color(g_commit_tertiary_text_color, TRUE)
                                     : blend_color(g_commit_tertiary_text_color, row_surface, 60));
                DrawTextW(dc, entry->author, -1, &author_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                draw_log_date_text(dc, entry->date, &date_rect, row_selected);
                draw_log_time_text(dc, entry->time, &time_rect, row_selected);
            }

            if (divider) {
                RECT line = { 0, rr.bottom - 1, client.right, rr.bottom };
                FillRect(dc, &line, divider);
            }
        }
        previous_visible_commit = i;
        content_y += row_h;
        ++visible_index;
    }
    if (divider) {
        DeleteObject(divider);
    }
    if (header_brush) {
        DeleteObject(header_brush);
    }
}

/* Every commit brings its own file list, so the changes view starts at the top instead of
   inheriting the scroll offset left behind by the commit that was selected before. */
static void log_changes_view_reset_scroll(LogWindowState* state) {
    HWND list;

    if (!state || !state->changes_state) {
        return;
    }
    list = state->changes_state->file_list;
    if (!list) {
        return;
    }
    SetScrollPos(list, SB_VERT, 0, TRUE);
    SetScrollPos(list, SB_HORZ, 0, TRUE);
    state->changes_state->horizontal_scroll = 0;
}

/* Once the file rows are in place the changes pane can settle back to the height the user
   chose. This runs for every finished load, including a commit with nothing to show, so the
   pane never keeps whatever size the loading step happened to leave behind. */
static void finish_log_changes_load(LogWindowState* state) {
    if (!state) {
        return;
    }
    layout_log_window(state);
    if (state->changes_state && state->changes_state->file_list) {
        commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
        InvalidateRect(state->changes_state->file_list, NULL, TRUE);
    }
}

static void show_log_changes_loading(LogWindowState* state, int index, const wchar_t* text) {
    CommitWindowState* changes;
    int row;

    if (!state || !state->changes_state) {
        return;
    }

    changes = state->changes_state;
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    log_changes_view_reset_scroll(state);
    changes->has_synthetic_headers = FALSE;
    if (index >= 0 && state->commits && (size_t)index < state->commit_count) {
        StringCchCopyW(changes->history_commit_hash, ARRAYSIZE(changes->history_commit_hash), state->commits[index].hash);
    } else {
        changes->history_commit_hash[0] = L'\0';
    }

    row = commit_list_insert_row(changes, text ? text : L"Loading...", 0);
    if (row >= 0) {
        commit_list_set_text(changes, row, 2, L"");
    }
    changes->suppress_file_list_invalidate = FALSE;
    if (changes->file_list) {
        commit_changes_view_sync_scrollbar(changes->file_list, changes);
        InvalidateRect(changes->file_list, NULL, TRUE);
    }
}

static void set_log_selected_index(LogWindowState* state, int index) {
    if (!state || (index != -2 && (index < 0 || (size_t)index >= state->commit_count))) {
        return;
    }
    state->selected_index = index;
    state->pending_log_changes_index = index;
    if (index == -2) {
        if (state->changes_state) {
            state->changes_state->read_only_history = FALSE;
            state->changes_state->history_commit_hash[0] = L'\0';
        }
    } else {
        if (state->changes_state) {
            state->changes_state->read_only_history = TRUE;
        }
    }
    show_log_changes_loading(state, index, index == -2 ? L"Loading working tree..." : L"Loading...");
    layout_log_window(state);
    if (state->list) {
        InvalidateRect(state->list, NULL, FALSE);
        UpdateWindow(state->list);
    }
    if (state->changes_state && state->changes_state->file_list) {
        UpdateWindow(state->changes_state->file_list);
    }
    PostMessageW(state->hwnd, LOG_MSG_LOAD_CHANGES, (WPARAM)index, 0);
}

static void set_log_selected_index_lightweight(LogWindowState* state, int index) {
    if (!state || (index != -2 && (index < 0 || (size_t)index >= state->commit_count))) {
        return;
    }
    if (state->selected_index == index) {
        return;
    }
    if (index == -2) {
        state->selected_index = index;
        if (state->changes_state) {
            state->changes_state->read_only_history = FALSE;
            state->changes_state->history_commit_hash[0] = L'\0';
        }
    } else {
        state->selected_index = index;
        if (state->changes_state) {
            state->changes_state->read_only_history = TRUE;
            if (index >= 0 && (size_t)index < state->commit_count) {
                StringCchCopyW(state->changes_state->history_commit_hash, ARRAYSIZE(state->changes_state->history_commit_hash), state->commits[index].hash);
            }
        }
    }
    if (state->list) {
        InvalidateRect(state->list, NULL, FALSE);
    }
}

static int log_hit_test(HWND hwnd, LogWindowState* state, int x, int y) {
    int content_y;
    (void)hwnd;
    if (!state) {
        return -1;
    }
    if (y < log_header_height()) {
        return -1;
    }
    x += state->horizontal_scroll;
    content_y = y - log_header_height() + state->log_scroll;
    if (log_working_tree_row_visible(state)) {
        if (content_y < log_working_tree_row_height()) {
            return -2;
        }
        content_y -= log_working_tree_row_height();
    }

    {
        size_t i;
        int row_top = 0;
        int row_h = log_row_height();
        BOOL graph_hit = (x >= 0 && x < state->graph_width);
        int best_index = -1;
        int best_distance = 0x7fffffff;

        for (i = 0; i < state->commit_count; ++i) {
            int distance;
            if (!log_commit_matches_filter(state, &state->commits[i])) {
                continue;
            }
            if (!graph_hit && content_y >= row_top && content_y < row_top + row_h) {
                return (int)i;
            }
            if (graph_hit) {
                int center_y = row_top + (row_h / 2);
                distance = abs(content_y - center_y);
                if (distance < best_distance) {
                    best_distance = distance;
                    best_index = (int)i;
                }
            }
            row_top += row_h;
        }

        if (graph_hit && best_index >= 0 && best_distance <= row_h / 2) {
            return best_index;
        }
    }

    return -1;
}

static LRESULT CALLBACK log_graph_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    LogWindowState* state = (LogWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            RECT client;
            HDC mem_dc;
            HGDIOBJ old_bitmap;
            int width;
            int height;
            GetClientRect(hwnd, &client);
            width = max(1, client.right - client.left);
            height = max(1, client.bottom - client.top);
            mem_dc = CreateCompatibleDC(dc);
            if (state && (!state->back_bitmap || state->back_width != width || state->back_height != height)) {
                if (state->back_bitmap) {
                    DeleteObject(state->back_bitmap);
                    state->back_bitmap = NULL;
                }
                state->back_bitmap = CreateCompatibleBitmap(dc, width, height);
                state->back_width = state->back_bitmap ? width : 0;
                state->back_height = state->back_bitmap ? height : 0;
            }
            if (mem_dc && state && state->back_bitmap) {
                old_bitmap = SelectObject(mem_dc, state->back_bitmap);
                paint_log_graph_view(hwnd, state, mem_dc);
                BitBlt(dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
                if (old_bitmap) {
                    SelectObject(mem_dc, old_bitmap);
                }
            } else {
                paint_log_graph_view(hwnd, state, dc);
            }
            if (mem_dc) {
                DeleteDC(mem_dc);
            }
            EndPaint(hwnd, &ps);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->resizing_column >= 0 || log_header_hit_divider(state, pt.x, pt.y) >= 0) {
                SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state) {
            int divider = log_header_hit_divider(state, GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param));
            int row;
            SetFocus(hwnd);
            if (divider >= 0) {
                ensure_log_column_widths(state);
                state->resizing_column = divider;
                state->resize_origin_x = GET_X_LPARAM(l_param);
                if (divider == 0) state->resize_origin_width = state->graph_width;
                else if (divider == 1) state->resize_origin_width = state->message_width;
                else if (divider == 2) state->resize_origin_width = state->time_width;
                else if (divider == 3) state->resize_origin_width = state->date_width;
                else state->resize_origin_width = state->author_width;
                SetCapture(hwnd);
                return 0;
            }
            row = log_hit_test(hwnd, state, GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param));
            if (row == -2 || row >= 0) {
                set_log_selected_index(state, row);
            }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (state && state->resizing_column >= 0 && GetCapture() == hwnd) {
            int dx = GET_X_LPARAM(l_param) - state->resize_origin_x;
            int width = state->resize_origin_width + dx;
            if (width < 60) {
                width = 60;
            }
            if (state->resizing_column == 1 && width < 160) {
                width = 160;
            }
            if (state->resizing_column == 3 && width < 96) {
                width = 96;
            }
            if (state->resizing_column == 2 && width < 56) {
                width = 56;
            }
            if (state->resizing_column == 0) {
                state->graph_width = width;
            } else if (state->resizing_column == 1) {
                state->message_width = width;
            } else if (state->resizing_column == 2) {
                state->time_width = width;
            } else if (state->resizing_column == 3) {
                state->date_width = width;
            } else {
                state->author_width = width;
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (state && log_header_hit_divider(state, GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param)) >= 0) {
            SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
        }
        return 0;
    case WM_LBUTTONUP:
        if (state && state->resizing_column >= 0) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            state->resizing_column = -1;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        break;
    case WM_CONTEXTMENU:
        if (state) {
            POINT pt;
            pt.x = GET_X_LPARAM(l_param);
            pt.y = GET_Y_LPARAM(l_param);
            if (pt.x == -1 && pt.y == -1) {
                RECT rect;
                GetWindowRect(hwnd, &rect);
                pt.x = rect.left + 24;
                pt.y = rect.top + 24;
            } else {
                int row;
                ScreenToClient(hwnd, &pt);
                row = log_hit_test(hwnd, state, pt.x, pt.y);
                if (row == -2 || row >= 0) {
                    set_log_selected_index_lightweight(state, row);
                }
                ClientToScreen(hwnd, &pt);
            }
            show_log_context_menu(state, pt.x, pt.y);
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (state) {
            int max_scroll = log_sync_scrollbar(hwnd, state);
            state->log_scroll -= (GET_WHEEL_DELTA_WPARAM(w_param) / 120) * log_row_height() * 3;
            if (state->log_scroll < 0) state->log_scroll = 0;
            if (state->log_scroll > max_scroll) state->log_scroll = max_scroll;
            SetScrollPos(hwnd, SB_VERT, state->log_scroll, FALSE);
            RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_NOERASE | RDW_UPDATENOW);
        }
        return 0;
    case WM_VSCROLL:
        if (state) {
            SCROLLINFO si;
            int max_scroll = log_sync_scrollbar(hwnd, state);
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_VERT, &si);
            switch (LOWORD(w_param)) {
            case SB_LINEUP: state->log_scroll -= log_row_height(); break;
            case SB_LINEDOWN: state->log_scroll += log_row_height(); break;
            case SB_PAGEUP: state->log_scroll -= (int)si.nPage; break;
            case SB_PAGEDOWN: state->log_scroll += (int)si.nPage; break;
            case SB_THUMBTRACK: state->log_scroll = si.nTrackPos; break;
            case SB_TOP: state->log_scroll = 0; break;
            case SB_BOTTOM: state->log_scroll = max_scroll; break;
            }
            if (state->log_scroll < 0) state->log_scroll = 0;
            if (state->log_scroll > max_scroll) state->log_scroll = max_scroll;
            SetScrollPos(hwnd, SB_VERT, state->log_scroll, FALSE);
            RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_NOERASE | RDW_UPDATENOW);
        }
        return 0;
    case WM_HSCROLL:
        if (state) {
            SCROLLINFO si;
            RECT client;
            int total_width;
            int max_hscroll;
            int scroll;
            int line = 24;
            int page;
            log_sync_scrollbar(hwnd, state);
            GetClientRect(hwnd, &client);
            total_width = log_total_column_width(state);
            max_hscroll = max(0, total_width - (client.right - client.left));
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_HORZ, &si);
            scroll = si.nPos;
            page = (si.nPage > 0) ? (int)si.nPage : 120;
            switch (LOWORD(w_param)) {
            case SB_LEFT: scroll = 0; break;
            case SB_RIGHT: scroll = max_hscroll; break;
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
            if (scroll > max_hscroll) scroll = max_hscroll;
            state->horizontal_scroll = scroll;
            SetScrollPos(hwnd, SB_HORZ, scroll, TRUE);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (state && w_param == VK_ESCAPE) {
            DestroyWindow(state->hwnd);
            return 0;
        }
        if (state && w_param == VK_F5) {
            load_log_entries(state);
            return 0;
        }
        if (state && log_visible_commit_count(state) > 0) {
            int visible = log_commit_to_visible_index(state, state->selected_index);
            int visible_count = log_visible_commit_count(state);
            int next_visible;
            if (visible < 0) {
                visible = 0;
            }
            next_visible = visible;
            if (w_param == VK_UP) --next_visible;
            else if (w_param == VK_DOWN) ++next_visible;
            else if (w_param == VK_HOME) next_visible = 0;
            else if (w_param == VK_END) next_visible = visible_count - 1;
            else return 0;
            if (next_visible < 0) next_visible = 0;
            if (next_visible >= visible_count) next_visible = visible_count - 1;
            set_log_selected_index(state, log_visible_to_commit_index(state, next_visible));
        }
        return 0;
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL register_log_graph_view_class(void) {
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = log_graph_view_proc;
    wc.style = CS_OWNDC;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeLogGraphView";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    if (RegisterClassW(&wc)) {
        return TRUE;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

