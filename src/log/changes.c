static const wchar_t* history_change_status_text(const wchar_t* code) {
    if (!code || !code[0]) return L"EDIT";
    if (code[0] == L'A') return L"ADD";
    if (code[0] == L'D') return L"DEL";
    if (code[0] == L'R') return L"EDIT";
    if (code[0] == L'C') return L"ADD";
    return L"EDIT";
}

static int __cdecl history_numstat_entry_compare_qsort(const void* left_ptr, const void* right_ptr) {
    const HistoryNumstatEntry* left = (const HistoryNumstatEntry*)left_ptr;
    const HistoryNumstatEntry* right = (const HistoryNumstatEntry*)right_ptr;
    return _wcsicmp(left->path, right->path);
}

static BOOL parse_history_numstat_entries(wchar_t* numstat_output, HistoryNumstatEntry** entries_out, size_t* count_out) {
    HistoryNumstatEntry* entries = NULL;
    size_t count = 0;
    size_t capacity = 0;
    wchar_t* line;
    wchar_t* context;

    if (entries_out) {
        *entries_out = NULL;
    }
    if (count_out) {
        *count_out = 0;
    }
    if (!numstat_output || !entries_out || !count_out) {
        return FALSE;
    }

    line = wcstok_s(numstat_output, L"\r\n", &context);
    while (line) {
        wchar_t* first_tab = wcschr(line, L'\t');
        wchar_t* second_tab = first_tab ? wcschr(first_tab + 1, L'\t') : NULL;
        if (first_tab && second_tab) {
            HistoryNumstatEntry* next;
            if (count == capacity) {
                size_t next_capacity = capacity ? capacity * 2 : 128;
                next = (HistoryNumstatEntry*)realloc(entries, next_capacity * sizeof(HistoryNumstatEntry));
                if (!next) {
                    free(entries);
                    return FALSE;
                }
                entries = next;
                capacity = next_capacity;
            }
            *first_tab = L'\0';
            *second_tab = L'\0';
            StringCchCopyW(entries[count].added, ARRAYSIZE(entries[count].added), line);
            StringCchCopyW(entries[count].removed, ARRAYSIZE(entries[count].removed), first_tab + 1);
            StringCchCopyW(entries[count].path, ARRAYSIZE(entries[count].path), second_tab + 1);
            ++count;
        }
        line = wcstok_s(NULL, L"\r\n", &context);
    }

    if (count > 1) {
        qsort(entries, count, sizeof(HistoryNumstatEntry), history_numstat_entry_compare_qsort);
    }
    *entries_out = entries;
    *count_out = count;
    return TRUE;
}

static BOOL find_history_numstat_entry(const HistoryNumstatEntry* entries, size_t count, const wchar_t* path, wchar_t* added, size_t added_count, wchar_t* removed, size_t removed_count) {
    size_t lo = 0;
    size_t hi = count;
    size_t i;

    StringCchCopyW(added, added_count, L"");
    StringCchCopyW(removed, removed_count, L"");
    if (!entries || !path || !path[0]) {
        return FALSE;
    }

    while (lo < hi) {
        size_t mid = lo + ((hi - lo) / 2);
        int cmp = _wcsicmp(entries[mid].path, path);
        if (cmp == 0) {
            StringCchCopyW(added, added_count, entries[mid].added);
            StringCchCopyW(removed, removed_count, wcscmp(entries[mid].removed, L"0") == 0 ? L"" : entries[mid].removed);
            return TRUE;
        }
        if (cmp < 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    for (i = 0; i < count; ++i) {
        if (wcsstr(entries[i].path, path) != NULL) {
            StringCchCopyW(added, added_count, entries[i].added);
            StringCchCopyW(removed, removed_count, wcscmp(entries[i].removed, L"0") == 0 ? L"" : entries[i].removed);
            return TRUE;
        }
    }
    return FALSE;
}

static void load_visible_history_numstats(CommitWindowState* state, HWND hwnd) {
    RECT client;
    int row_h;
    int scroll;
    int y;
    int i;
    int row_indices[96];
    int row_count = 0;
    wchar_t args[8192];
    wchar_t quoted_path[4096];
    wchar_t* output = NULL;
    HistoryNumstatEntry* entries = NULL;
    size_t entry_count = 0;
    DWORD exit_code = 0;

    if (!state || !hwnd || !state->read_only_history || !state->history_commit_hash[0]) {
        return;
    }

    GetClientRect(hwnd, &client);
    row_h = commit_changes_row_height(state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    y = -scroll;

    for (i = 0; i < (int)state->row_count && row_count < (int)ARRAYSIZE(row_indices); ++i) {
        CommitListRow* row = &state->rows[i];
        RECT rr;
        const wchar_t* path;
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        rr.left = 0;
        rr.top = y;
        rr.right = client.right;
        rr.bottom = y + row_h;
        if (rr.bottom >= -row_h && rr.top <= client.bottom + row_h
            && !row->history_stats_loaded
            && !row->is_folder_row
            && (path = commit_item_path_param(state, i)) != NULL
            && path[0]) {
            row_indices[row_count++] = i;
        }
        y += row_h;
    }

    if (row_count == 0) {
        return;
    }

    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show --pretty=format: --numstat --find-renames %s --", state->history_commit_hash))) {
        return;
    }

    for (i = 0; i < row_count; ++i) {
        const wchar_t* path = commit_item_path_param(state, row_indices[i]);
        size_t current_len;
        size_t quoted_len;
        if (!path || !quote_argument(path, quoted_path, ARRAYSIZE(quoted_path))) {
            continue;
        }
        current_len = wcslen(args);
        quoted_len = wcslen(quoted_path);
        if (current_len + quoted_len + 2 >= ARRAYSIZE(args)) {
            row_count = i;
            break;
        }
        StringCchCatW(args, ARRAYSIZE(args), L" ");
        StringCchCatW(args, ARRAYSIZE(args), quoted_path);
    }

    if (row_count == 0) {
        return;
    }

    if (run_git_capture(state->repo_path, args, &output, &exit_code) && exit_code == 0 && output) {
        parse_history_numstat_entries(output, &entries, &entry_count);
    }

    for (i = 0; i < row_count; ++i) {
        int row_index = row_indices[i];
        CommitListRow* row = commit_list_row_at(state, row_index);
        const wchar_t* path = commit_item_path_param(state, row_index);
        wchar_t added[32];
        wchar_t removed[32];
        if (!row || !path) {
            continue;
        }
        if (find_history_numstat_entry(entries, entry_count, path, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed))) {
            commit_list_set_text(state, row_index, 3, added);
            commit_list_set_text(state, row_index, 4, removed);
        } else {
            commit_list_set_text(state, row_index, 3, L"");
            commit_list_set_text(state, row_index, 4, L"");
        }
        row->history_stats_loaded = TRUE;
        commit_changes_view_invalidate_actual_row(hwnd, state, row_index);
    }

    free(entries);
    free(output);
    UpdateWindow(hwnd);
}

/* Collects the file list and per-file stats for one commit exactly the way the
   Show Log changes pane does, so the benchmark harness measures the real path. */
static BOOL collect_commit_history_entries(
    const wchar_t* repo_path,
    const wchar_t* commit_hash,
    BOOL include_numstats,
    CommitStatusEntry** entries_out,
    size_t* entry_count_out) {
    wchar_t args[512];
    wchar_t* status_output = NULL;
    wchar_t* line;
    wchar_t* context;
    DWORD exit_code;
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;
    size_t entry_capacity = 0;
    size_t entry_index;

    if (entries_out) {
        *entries_out = NULL;
    }
    if (entry_count_out) {
        *entry_count_out = 0;
    }
    if (!repo_path || !commit_hash || !commit_hash[0] || !entries_out || !entry_count_out) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show --pretty=format: --name-status --find-renames %s", commit_hash))) {
        return FALSE;
    }
    if (!run_git_capture(repo_path, args, &status_output, &exit_code) || exit_code != 0 || !status_output) {
        free(status_output);
        return FALSE;
    }

    line = wcstok_s(status_output, L"\r\n", &context);
    while (line) {
        wchar_t* first_tab = wcschr(line, L'\t');
        if (first_tab) {
            wchar_t code[16];
            wchar_t* path;
            wchar_t normalized_path[2048];
            *first_tab = L'\0';
            StringCchCopyW(code, ARRAYSIZE(code), line);
            path = first_tab + 1;
            if (code[0] == L'R' || code[0] == L'C') {
                wchar_t* second_tab = wcschr(path, L'\t');
                if (second_tab) {
                    path = second_tab + 1;
                }
            }
            if (!unquote_git_status_path(path, normalized_path, ARRAYSIZE(normalized_path))) {
                line = wcstok_s(NULL, L"\r\n", &context);
                continue;
            }
            normalize_commit_pathspec(normalized_path, ARRAYSIZE(normalized_path));
            if (normalized_path[0]) {
                if (entry_count == entry_capacity) {
                    size_t next_capacity = entry_capacity ? entry_capacity * 2 : 128;
                    CommitStatusEntry* next_entries = (CommitStatusEntry*)realloc(entries, next_capacity * sizeof(CommitStatusEntry));
                    if (!next_entries) {
                        break;
                    }
                    entries = next_entries;
                    entry_capacity = next_capacity;
                }
                ZeroMemory(&entries[entry_count], sizeof(entries[entry_count]));
                entries[entry_count].code[0] = code[0];
                entries[entry_count].code[1] = L'\0';
                StringCchCopyW(entries[entry_count].path, ARRAYSIZE(entries[entry_count].path), normalized_path);
                ++entry_count;
            }
        }
        line = wcstok_s(NULL, L"\r\n", &context);
    }
    free(status_output);

    if (entry_count > 1) {
        qsort(entries, entry_count, sizeof(CommitStatusEntry), commit_status_entry_compare_qsort);
    }

    if (include_numstats && entry_count > 0 && entry_count <= 1000) {
        wchar_t numstat_args[512];
        wchar_t* numstat_output = NULL;
        HistoryNumstatEntry* stat_entries = NULL;
        size_t stat_count = 0;
        DWORD numstat_exit_code = 0;
        if (SUCCEEDED(StringCchPrintfW(numstat_args, ARRAYSIZE(numstat_args), L"show --pretty=format: --numstat --find-renames %s", commit_hash))
            && run_git_capture(repo_path, numstat_args, &numstat_output, &numstat_exit_code)
            && numstat_exit_code == 0
            && numstat_output) {
            parse_history_numstat_entries(numstat_output, &stat_entries, &stat_count);
        }
        for (entry_index = 0; entry_index < entry_count; ++entry_index) {
            wchar_t added[32];
            wchar_t removed[32];
            if (find_history_numstat_entry(stat_entries, stat_count, entries[entry_index].path, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed))) {
                if (wcscmp(added, L"0") == 0) {
                    StringCchCopyW(added, ARRAYSIZE(added), L"");
                }
                if (wcscmp(removed, L"0") == 0) {
                    StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                }
                StringCchCopyW(entries[entry_index].added_text, ARRAYSIZE(entries[entry_index].added_text), added);
                StringCchCopyW(entries[entry_index].removed_text, ARRAYSIZE(entries[entry_index].removed_text), removed);
                entries[entry_index].added_lines = parse_commit_stat_cell(added);
                entries[entry_index].removed_lines = parse_commit_stat_cell(removed);
                entries[entry_index].binary = (wcscmp(added, L"-") == 0 || wcscmp(removed, L"-") == 0);
            }
        }
        free(stat_entries);
        free(numstat_output);
    }

    *entries_out = entries;
    *entry_count_out = entry_count;
    return TRUE;
}

static void load_log_commit_changes(LogWindowState* state, int index) {
    CommitWindowState* changes;
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;

    if (!state || !state->changes_state || index < 0 || (size_t)index >= state->commit_count) {
        return;
    }
    changes = state->changes_state;
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    log_changes_view_reset_scroll(state);
    changes->has_synthetic_headers = FALSE;
    StringCchCopyW(changes->history_commit_hash, ARRAYSIZE(changes->history_commit_hash), state->commits[index].hash);

    if (!collect_commit_history_entries(state->repo_path, state->commits[index].hash, FALSE, &entries, &entry_count)) {
        int row = commit_list_insert_row(changes, L"Unable to load commit changes.", 0);
        if (row >= 0) {
            commit_list_set_text(changes, row, 2, L"");
        }
        changes->suppress_file_list_invalidate = FALSE;
        finish_log_changes_load(state);
        return;
    }

    render_commit_entries(changes, entries, entry_count, COMMIT_ENTRY_RENDER_HISTORY, FALSE, NULL, NULL, NULL);

    if (entry_count == 0) {
        int row = commit_list_insert_row(changes, L"No file changes.", 0);
        if (row >= 0) {
            commit_list_set_text(changes, row, 2, L"");
        }
    }
    free(entries);
    changes->suppress_file_list_invalidate = FALSE;
    finish_log_changes_load(state);
    if (entry_count > 0) {
        PostMessageW(changes->file_list, CHV_MSG_LOAD_VISIBLE_STATS, 0, 0);
    }
}

static void load_log_entries(LogWindowState* state) {
    wchar_t* output;
    DWORD exit_code;
    BOOL has_log_output;

    if (!state) {
        return;
    }

    SetWindowTextW(state->path_label, L"Loading...");
    if (state->changes_state) {
        clear_commit_file_rows(state->changes_state);
    }

    output = NULL;
    exit_code = 0;
    has_log_output = FALSE;
    refresh_log_current_branch(state);
    refresh_log_working_tree_state(state);
    if (!run_git_capture(state->repo_path, L"log --all --date=short --decorate=full --parents --pretty=format:%H%x1fp:%P%x1f%an%x1f%ad%x1f%aI%x1fr:%D%x1f%s -n 300", &output, &exit_code)) {
        SetWindowTextW(state->path_label, L"Unable to run git log.");
        return;
    }

    if (exit_code != 0 && !state->has_working_tree_changes) {
        SetWindowTextW(state->path_label, output ? output : L"git log failed.");
        free(output);
        return;
    }

    if (exit_code == 0 && output && output[0]) {
        if (!parse_log_output(state, output)) {
            free(output);
            SetWindowTextW(state->path_label, L"Unable to parse log output.");
            return;
        }
        has_log_output = TRUE;
    }

    free(output);
    if (has_log_output) {
        assign_log_graph_lanes(state);
    }
    SetWindowTextW(state->path_label, state->repo_path);

    if (state->has_working_tree_changes) {
        set_log_selected_index(state, -2);
    } else if (state->commit_count > 0) {
        set_log_selected_index(state, 0);
    } else {
        SetWindowTextW(state->path_label, L"No commits found.");
    }
    log_sync_scrollbar(state->list, state);
    InvalidateRect(state->list, NULL, TRUE);
}

#define GITPRIME_LAYOUT_REG_KEY L"Software\\gitPrime\\Layout"
#define GITPRIME_COMMIT_MESSAGE_HEIGHT_VALUE L"CommitMessageHeight"
#define GITPRIME_LOG_CHANGES_HEIGHT_VALUE L"ShowLogChangesHeight"

static int clamp_commit_message_height_for_window(int requested, int window_height) {
    int minimum = 120;
    int maximum;

    if (window_height < 550) {
        window_height = 550;
    }
    maximum = window_height - 300;
    if (maximum < minimum) {
        maximum = minimum;
    }
    if (requested < minimum) {
        return minimum;
    }
    if (requested > maximum) {
        return maximum;
    }
    return requested;
}

static int clamp_log_changes_height_for_window(int requested, int window_height) {
    int minimum = 180;
    int maximum = window_height - 220;

    if (maximum < minimum) {
        maximum = minimum;
    }
    if (requested < minimum) {
        return minimum;
    }
    if (requested > maximum) {
        return maximum;
    }
    return requested;
}

static int read_layout_int(const wchar_t* name, int fallback, int minimum, int maximum) {
    DWORD value;
    int result;

    if (!read_registry_dword(HKEY_CURRENT_USER, GITPRIME_LAYOUT_REG_KEY, name, &value)) {
        result = fallback;
    } else if (value > (DWORD)INT_MAX) {
        result = fallback;
    } else {
        result = (int)value;
    }
    if (result < minimum) {
        return minimum;
    }
    if (result > maximum) {
        return maximum;
    }
    return result;
}

static void write_layout_int(const wchar_t* name, int value) {
    if (value < 0) {
        value = 0;
    }
    write_registry_dword(HKEY_CURRENT_USER, GITPRIME_LAYOUT_REG_KEY, name, (DWORD)value);
}

static BOOL map_child_rect_to_parent(HWND parent, HWND child, RECT* rect) {
    if (!parent || !child || !rect || !GetWindowRect(child, rect)) {
        return FALSE;
    }
    MapWindowPoints(NULL, parent, (POINT*)rect, 2);
    return TRUE;
}

static BOOL log_splitter_hit_test(LogWindowState* state, int y) {
    RECT top_rect;
    RECT bottom_rect;

    if (!state || !state->hwnd || !state->list || !state->changes_group) {
        return FALSE;
    }
    if (!map_child_rect_to_parent(state->hwnd, state->list, &top_rect)
        || !map_child_rect_to_parent(state->hwnd, state->changes_group, &bottom_rect)) {
        return FALSE;
    }
    return y >= top_rect.bottom - 4 && y <= bottom_rect.top + 4;
}

static void layout_log_window(LogWindowState* state) {
    RECT client;
    int width;
    int height;
    int header_height = 26;
    int button_width = 76;
    int gap = 8;
    int filter_width;
    int filter_x;
    int changes_height;
    int changes_header_height;

    GetClientRect(state->hwnd, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    if (state->changes_height <= 0) {
        int default_changes_height = max(180, height / 3);
        int max_changes_height = max(180, height - 220);
        state->changes_height = read_layout_int(GITPRIME_LOG_CHANGES_HEIGHT_VALUE, default_changes_height, 180, max_changes_height);
    }
    state->changes_height = clamp_log_changes_height_for_window(state->changes_height, height);
    /* The pane always keeps the height the user gave it. Selecting a log entry (whether it
       loads rows, reports a failure, or has nothing to show) leaves the pane and its header
       exactly where they were, so the window never resizes under the pointer. */
    changes_height = state->changes_height;
    changes_header_height = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_HEIGHT, 0, 0) : 30;

    filter_width = min(300, max(170, width / 4));
    filter_x = width - button_width - filter_width - (gap * 3);
    MoveWindow(state->path_label, gap, gap, max(120, filter_x - (gap * 2)), header_height, TRUE);
    MoveWindow(state->filter_icon, filter_x, gap + 3, 24, header_height - 6, TRUE);
    MoveWindow(state->filters, filter_x + 24, gap + 1, filter_width - 24, header_height - 2, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, IDC_LOG_REFRESH), width - button_width - gap, gap, button_width, header_height, TRUE);
    MoveWindow(state->list, gap, header_height + (gap * 2), width - (gap * 2), height - changes_height - header_height - (gap * 4), TRUE);
    MoveWindow(state->changes_group, gap, height - changes_height - gap, width - (gap * 2), changes_height, TRUE);
    ShowWindow(state->changes_header, SW_SHOWNA);
    MoveWindow(state->changes_header, gap + 10, height - changes_height + 18, width - (gap * 2) - 20, changes_header_height, TRUE);
    if (state->changes_state) {
        int view_y = height - changes_height + 18 + changes_header_height;
        MoveWindow(state->changes_state->file_list, gap + 10, view_y, width - (gap * 2) - 20, height - gap - view_y - 10, TRUE);
        commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
    }
    log_sync_scrollbar(state->list, state);
}

/* These window procs intercept WM_NCCREATE, which is where the default proc stores CREATESTRUCT's
   caption. Without handing the title over, the frame keeps an empty caption. */
static BOOL apply_creation_window_title(HWND hwnd, LPARAM l_param) {
    const CREATESTRUCTW* create = (const CREATESTRUCTW*)l_param;

    if (create && create->lpszName && create->lpszName[0]) {
        SetWindowTextW(hwnd, create->lpszName);
    }
    return TRUE;
}

