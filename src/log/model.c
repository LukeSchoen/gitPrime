static void free_log_state(LogWindowState* state) {
    if (state && state->changes_state) {
        clear_commit_file_rows(state->changes_state);
        free_commit_changes_back_buffer(state->changes_state);
        free(state->changes_state->rows);
        free(state->changes_state->collapsed_folders);
        free(state->changes_state);
        state->changes_state = NULL;
    }
    if (state && state->back_bitmap) {
        DeleteObject(state->back_bitmap);
        state->back_bitmap = NULL;
        state->back_width = 0;
        state->back_height = 0;
    }
    free(state->commits);
    state->commits = NULL;
    state->commit_count = 0;
    if (state && state->back_bitmap) {
        DeleteObject(state->back_bitmap);
        state->back_bitmap = NULL;
        state->back_width = 0;
        state->back_height = 0;
    }
}

static void format_log_time_ampm(const wchar_t* field_time, wchar_t* out, size_t out_count) {
    int hour;
    int minute;
    int display_hour;
    const wchar_t* time_part;
    const wchar_t* suffix;

    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    if (!field_time || !field_time[0]) {
        return;
    }

    time_part = field_time;
    if (wcslen(field_time) >= 16 && (field_time[10] == L'T' || field_time[10] == L' ')) {
        time_part = field_time + 11;
    }

    if (swscanf(time_part, L"%2d:%2d", &hour, &minute) != 2 || hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        StringCchCopyW(out, out_count, field_time);
        return;
    }

    suffix = hour >= 12 ? L"PM" : L"AM";
    display_hour = hour % 12;
    if (display_hour == 0) {
        display_hour = 12;
    }
    StringCchPrintfW(out, out_count, L"%d:%02d %s", display_hour, minute, suffix);
}

static void format_log_date_day_month_year(const wchar_t* field_date, wchar_t* out, size_t out_count) {
    int year;
    int month;
    int day;

    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    if (!field_date || !field_date[0]) {
        return;
    }

    if (swscanf(field_date, L"%4d-%2d-%2d", &year, &month, &day) == 3
        && year >= 0 && month >= 1 && month <= 12 && day >= 1 && day <= 31) {
        StringCchPrintfW(out, out_count, L"%02d-%02d-%04d", day, month, year);
        return;
    }

    StringCchCopyW(out, out_count, field_date);
}

static BOOL parse_log_output(LogWindowState* state, wchar_t* output) {
    wchar_t* line;
    wchar_t* context;
    CommitEntry* commits;
    size_t count;
    size_t capacity;

    commits = NULL;
    count = 0;
    capacity = 0;

    line = wcstok_s(output, L"\r\n", &context);
    while (line) {
        wchar_t* field_context;
        wchar_t* field_hash;
        wchar_t* field_parents;
        wchar_t* field_author;
        wchar_t* field_date;
        wchar_t* field_time;
        wchar_t* field_refs;
        wchar_t* field_subject;

        field_hash = wcstok_s(line, L"\x1f", &field_context);
        field_parents = wcstok_s(NULL, L"\x1f", &field_context);
        field_author = wcstok_s(NULL, L"\x1f", &field_context);
        field_date = wcstok_s(NULL, L"\x1f", &field_context);
        field_time = wcstok_s(NULL, L"\x1f", &field_context);
        field_refs = wcstok_s(NULL, L"\x1f", &field_context);
        field_subject = wcstok_s(NULL, L"\x1f", &field_context);

        if (field_hash && field_parents && field_author && field_date && field_time && field_refs && field_subject) {
            if (wcsncmp(field_parents, L"p:", 2) == 0) {
                field_parents += 2;
            }
            if (wcsncmp(field_refs, L"r:", 2) == 0) {
                field_refs += 2;
            }
            if (count == capacity) {
                size_t next_capacity = capacity == 0 ? 64 : capacity * 2;
                CommitEntry* next = (CommitEntry*)realloc(commits, next_capacity * sizeof(CommitEntry));
                if (!next) {
                    free(commits);
                    return FALSE;
                }

                commits = next;
                capacity = next_capacity;
            }

            ZeroMemory(&commits[count], sizeof(commits[count]));
            StringCchCopyW(commits[count].hash, ARRAYSIZE(commits[count].hash), field_hash);
            {
                wchar_t parents_copy[320];
                wchar_t* parent_context;
                wchar_t* parent;
                StringCchCopyW(parents_copy, ARRAYSIZE(parents_copy), field_parents);
                parent = wcstok_s(parents_copy, L" ", &parent_context);
                while (parent && commits[count].parent_count < 4) {
                    StringCchCopyW(commits[count].parents[commits[count].parent_count], ARRAYSIZE(commits[count].parents[0]), parent);
                    ++commits[count].parent_count;
                    parent = wcstok_s(NULL, L" ", &parent_context);
                }
            }
            StringCchCopyW(commits[count].author, ARRAYSIZE(commits[count].author), field_author);
            format_log_date_day_month_year(field_date, commits[count].date, ARRAYSIZE(commits[count].date));
            format_log_time_ampm(field_time, commits[count].time, ARRAYSIZE(commits[count].time));
            StringCchCopyW(commits[count].refs, ARRAYSIZE(commits[count].refs), field_refs);
            StringCchCopyW(commits[count].subject, ARRAYSIZE(commits[count].subject), field_subject);
            ++count;
        }

        line = wcstok_s(NULL, L"\r\n", &context);
    }

    free(state->commits);
    state->commits = commits;
    state->commit_count = count;
    return TRUE;
}

static void assign_log_graph_lanes(LogWindowState* state) {
    wchar_t active[16][65];
    int active_count = 0;
    size_t i;

    if (!state) {
        return;
    }
    state->max_lane = 0;
    ZeroMemory(active, sizeof(active));
    for (i = 0; i < state->commit_count; ++i) {
        int lane = -1;
        int j;
        for (j = 0; j < active_count; ++j) {
            if (_wcsicmp(active[j], state->commits[i].hash) == 0) {
                lane = j;
                break;
            }
        }
        if (lane < 0) {
            lane = active_count < 16 ? active_count++ : 15;
        }
        state->commits[i].graph_lane = lane;
        state->commits[i].active_lanes = 0;
        state->commits[i].merge_lanes = 0;
        for (j = 0; j < active_count && j < 16; ++j) {
            state->commits[i].active_lanes |= (1u << j);
            if (j != lane && _wcsicmp(active[j], state->commits[i].hash) == 0) {
                state->commits[i].merge_lanes |= (1u << j);
            }
        }
        if (lane > state->max_lane) {
            state->max_lane = lane;
        }
        if (lane < 16) {
            if (state->commits[i].parent_count > 0) {
                StringCchCopyW(active[lane], ARRAYSIZE(active[lane]), state->commits[i].parents[0]);
            } else {
                int k;
                for (k = lane; k < active_count - 1; ++k) {
                    StringCchCopyW(active[k], ARRAYSIZE(active[k]), active[k + 1]);
                }
                if (active_count > 0) {
                    --active_count;
                }
            }
            for (j = 1; j < state->commits[i].parent_count && active_count < 16; ++j) {
                StringCchCopyW(active[active_count], ARRAYSIZE(active[active_count]), state->commits[i].parents[j]);
                if (active_count > state->max_lane) {
                    state->max_lane = active_count;
                }
                ++active_count;
            }
            for (j = active_count - 1; j >= 0; --j) {
                if (j != lane && _wcsicmp(active[j], state->commits[i].hash) == 0) {
                    int k;
                    for (k = j; k < active_count - 1; ++k) {
                        StringCchCopyW(active[k], ARRAYSIZE(active[k]), active[k + 1]);
                    }
                    --active_count;
                }
            }
        }
    }
}

static void refresh_log_current_branch(LogWindowState* state) {
    wchar_t* output = NULL;
    DWORD exit_code;

    if (!state) {
        return;
    }
    state->current_branch[0] = L'\0';
    if (run_git_capture(state->repo_path, L"branch --show-current", &output, &exit_code) && exit_code == 0 && output) {
        trim_git_output_line(output);
        StringCchCopyW(state->current_branch, ARRAYSIZE(state->current_branch), output);
    }
    free(output);
}

static void refresh_log_working_tree_state(LogWindowState* state) {
    DWORD exit_code;
    BOOL has_output;

    if (!state) {
        return;
    }
    state->has_working_tree_changes = FALSE;
    has_output = FALSE;
    if (run_git_has_output(state->repo_path, L"status --short -uno", &has_output, &exit_code) && has_output) {
        state->has_working_tree_changes = TRUE;
        return;
    }
    has_output = FALSE;
    if (run_git_has_output(state->repo_path, L"ls-files --others --exclude-standard --directory --no-empty-directory", &has_output, &exit_code) && has_output) {
        state->has_working_tree_changes = TRUE;
    }
}

/* The log history is a long, mostly single-line list, so its rows are tighter than the
   commit window's 30px rows: same font, less vertical padding. */
#define LOG_ROW_HEIGHT 24

static int log_row_height(void) {
    return LOG_ROW_HEIGHT;
}

static int log_working_tree_row_height(void) {
    return log_row_height();
}

static int log_header_height(void) {
    return 28;
}

static void get_log_filter_text(LogWindowState* state, wchar_t* text, size_t text_count) {
    if (!text || text_count == 0) {
        return;
    }
    text[0] = L'\0';
    if (state && state->filters) {
        GetWindowTextW(state->filters, text, (int)text_count);
    }
}

static BOOL wide_contains_case_insensitive(const wchar_t* text, const wchar_t* needle) {
    size_t needle_len;
    const wchar_t* p;
    if (!text || !needle) {
        return FALSE;
    }
    needle_len = wcslen(needle);
    if (needle_len == 0) {
        return TRUE;
    }
    for (p = text; *p; ++p) {
        size_t i;
        for (i = 0; i < needle_len; ++i) {
            if (!p[i] || towlower(p[i]) != towlower(needle[i])) {
                break;
            }
        }
        if (i == needle_len) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL log_commit_matches_filter(LogWindowState* state, const CommitEntry* entry) {
    wchar_t filter[256];
    wchar_t haystack[1400];

    if (!entry) {
        return FALSE;
    }
    get_log_filter_text(state, filter, ARRAYSIZE(filter));
    if (!filter[0]) {
        return TRUE;
    }
    StringCchPrintfW(haystack, ARRAYSIZE(haystack), L"%s %s %s %s %s %s", entry->author, entry->date, entry->time, entry->refs, entry->subject, entry->hash);
    return wide_contains_case_insensitive(haystack, filter);
}

static BOOL log_working_tree_row_matches_filter(LogWindowState* state) {
    wchar_t filter[256];
    get_log_filter_text(state, filter, ARRAYSIZE(filter));
    if (!filter[0]) {
        return TRUE;
    }
    return wide_contains_case_insensitive(L"Working Tree Changes", filter);
}

static BOOL log_working_tree_row_visible(LogWindowState* state) {
    return state && log_working_tree_row_matches_filter(state);
}

static int log_visible_commit_count(LogWindowState* state) {
    int count = 0;
    size_t i;
    if (!state) {
        return 0;
    }
    if (log_working_tree_row_visible(state)) {
        ++count;
    }
    for (i = 0; i < state->commit_count; ++i) {
        if (log_commit_matches_filter(state, &state->commits[i])) {
            ++count;
        }
    }
    return count;
}

static int log_visible_to_commit_index(LogWindowState* state, int visible_index) {
    int seen = 0;
    size_t i;
    if (!state || visible_index < 0) {
        return -1;
    }
    if (state->has_working_tree_changes && log_working_tree_row_matches_filter(state)) {
        if (visible_index == 0) {
            return -2;
        }
        seen = 1;
    }
    for (i = 0; i < state->commit_count; ++i) {
        if (!log_commit_matches_filter(state, &state->commits[i])) {
            continue;
        }
        if (seen == visible_index) {
            return (int)i;
        }
        ++seen;
    }
    return -1;
}

static int log_commit_to_visible_index(LogWindowState* state, int commit_index) {
    int seen = 0;
    int i;
    if (!state) {
        return -1;
    }
    if (state->has_working_tree_changes && log_working_tree_row_matches_filter(state)) {
        if (commit_index == -2) {
            return 0;
        }
        seen = 1;
    }
    if (commit_index < 0 || (size_t)commit_index >= state->commit_count) {
        return -1;
    }
    for (i = 0; i <= commit_index; ++i) {
        if (!log_commit_matches_filter(state, &state->commits[i])) {
            continue;
        }
        if (i == commit_index) {
            return seen;
        }
        ++seen;
    }
    return -1;
}

static int log_visible_content_height(LogWindowState* state) {
    int height = log_visible_commit_count(state) * log_row_height();
    if (log_working_tree_row_visible(state)) {
        height += log_working_tree_row_height() - log_row_height();
    }
    return height;
}

static int log_visible_bottom_padding(int viewport_height) {
    return max(0, viewport_height - log_row_height());
}

static int log_total_column_width(LogWindowState* state);

static int log_sync_scrollbar(HWND hwnd, LogWindowState* state) {
    RECT client;
    SCROLLINFO si;
    int content_height;
    int viewport_height;
    int content_width;
    int viewport_width;
    int max_scroll;
    int max_hscroll;
    int hscroll;

    GetClientRect(hwnd, &client);
    viewport_height = max(0, (client.bottom - client.top) - log_header_height());
    viewport_width = max(0, client.right - client.left);
    content_height = log_visible_content_height(state) + log_visible_bottom_padding(viewport_height);
    content_width = state ? log_total_column_width(state) : 0;
    max_scroll = max(0, content_height - viewport_height);
    max_hscroll = max(0, content_width - viewport_width);
    if (state && state->log_scroll > max_scroll) {
        state->log_scroll = max_scroll;
    }
    hscroll = state ? state->horizontal_scroll : 0;
    if (hscroll < 0) {
        hscroll = 0;
    }
    if (hscroll > max_hscroll) {
        hscroll = max_hscroll;
    }
    if (state) {
        state->horizontal_scroll = hscroll;
    }
    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_height - 1);
    si.nPage = (UINT)viewport_height;
    si.nPos = state ? state->log_scroll : 0;
    SetScrollInfo(hwnd, SB_VERT, &si, FALSE);

    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_width - 1);
    si.nPage = (UINT)viewport_width;
    si.nPos = hscroll;
    SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
    ShowScrollBar(hwnd, SB_HORZ, max_hscroll > 0);
    return max_scroll;
}

static COLORREF log_lane_color(int lane) {
    return lane % (int)(sizeof(g_log_lane_colors) / sizeof(g_log_lane_colors[0])) == 0
        ? g_commit_graph_color
        : g_log_lane_colors[lane % (int)(sizeof(g_log_lane_colors) / sizeof(g_log_lane_colors[0]))];
}

static void ensure_log_column_widths(LogWindowState* state) {
    if (!state) {
        return;
    }
    if (state->graph_width <= 0) state->graph_width = 92;
    if (state->message_width <= 0) state->message_width = 650;
    if (state->author_width <= 0) state->author_width = 150;
    if (state->date_width <= 0) state->date_width = 132;
    if (state->time_width <= 0) state->time_width = 104;
}

static int log_total_column_width(LogWindowState* state) {
    ensure_log_column_widths(state);
    return state ? state->graph_width + state->message_width + state->author_width + state->date_width + state->time_width : 0;
}

static BOOL log_ref_matches_current_branch(const wchar_t* ref, const wchar_t* current_branch);

static int log_header_hit_divider(LogWindowState* state, int x, int y) {
    int edges[5];
    int i;
    if (!state || y < 0 || y > log_header_height()) {
        return -1;
    }
    ensure_log_column_widths(state);
    x += state->horizontal_scroll;
    edges[0] = state->graph_width;
    edges[1] = state->graph_width + state->message_width;
    edges[2] = state->graph_width + state->message_width + state->time_width;
    edges[3] = state->graph_width + state->message_width + state->time_width + state->date_width;
    edges[4] = state->graph_width + state->message_width + state->time_width + state->date_width + state->author_width;
    for (i = 0; i < 5; ++i) {
        if (abs(x - edges[i]) <= 4) {
            return i;
        }
    }
    return -1;
}

static int log_current_branch_lane(LogWindowState* state) {
    size_t i;
    if (!state || !state->current_branch[0]) {
        return 0;
    }
    for (i = 0; i < state->commit_count; ++i) {
        wchar_t refs_copy[512];
        wchar_t* context;
        wchar_t* token;
        StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), state->commits[i].refs);
        token = wcstok_s(refs_copy, L",", &context);
        while (token) {
            while (*token == L' ') {
                ++token;

            }
            if (log_ref_matches_current_branch(token, state->current_branch)) {
                return state->commits[i].graph_lane;
            }
            token = wcstok_s(NULL, L",", &context);
        }
    }
    return 0;
}

