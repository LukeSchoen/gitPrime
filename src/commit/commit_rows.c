static wchar_t* duplicate_commit_path(const wchar_t* path) {
    return duplicate_wide(path);
}

static int commit_list_row_count(CommitWindowState* state) {
    return state ? (int)state->row_count : 0;
}

static CommitListRow* commit_list_row_at(CommitWindowState* state, int index) {
    if (!state || index < 0 || (size_t)index >= state->row_count) {
        return NULL;
    }
    return &state->rows[index];
}

static int commit_list_insert_row(CommitWindowState* state, const wchar_t* path, LPARAM l_param) {
    CommitListRow* row;
    size_t next_capacity;
    if (!state) {
        return -1;
    }
    if (state->row_count == state->row_capacity) {
        next_capacity = state->row_capacity ? state->row_capacity * 2 : 64;
        row = (CommitListRow*)realloc(state->rows, next_capacity * sizeof(CommitListRow));
        if (!row) {
            return -1;
        }
        state->rows = row;
        state->row_capacity = next_capacity;
    }
    row = &state->rows[state->row_count];
    ZeroMemory(row, sizeof(*row));
    if (path) {
        StringCchCopyW(row->text[0], ARRAYSIZE(row->text[0]), path);
    }
    row->l_param = l_param;
    row->checked = TRUE;
    row->tree_depth = 0;
    row->is_folder_row = FALSE;
    ++state->row_count;
    return (int)(state->row_count - 1);
}

static void commit_list_set_text(CommitWindowState* state, int index, int col, const wchar_t* text) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!row || col < 0 || col >= 5) {
        return;
    }
    StringCchCopyW(row->text[col], ARRAYSIZE(row->text[col]), text ? text : L"");
}

static void commit_list_get_text(CommitWindowState* state, int index, int col, wchar_t* out, size_t out_count) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    if (!row || col < 0 || col >= 5) {
        return;
    }
    StringCchCopyW(out, out_count, row->text[col]);
}

static BOOL commit_list_get_check(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    return row ? row->checked : FALSE;
}

static void commit_list_set_check(CommitWindowState* state, int index, BOOL checked) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (row) {
        row->checked = checked;
    }
}

static void commit_list_select_only(CommitWindowState* state, int index) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        state->rows[i].selected = (i == index);
    }
}

static int commit_list_next_selected(CommitWindowState* state, int after) {
    int i;
    if (!state) {
        return -1;
    }
    for (i = after + 1; i < (int)state->row_count; ++i) {
        if (state->rows[i].selected) {
            return i;
        }
    }
    return -1;
}

static const wchar_t* commit_item_path_param(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!row) {
        return NULL;
    }
    if ((row->l_param & 1) != 0) {
        return NULL;
    }
    return (const wchar_t*)row->l_param;
}

static const wchar_t* commit_item_folder_path_param(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!row) {
        return NULL;
    }
    if ((row->l_param & 1) == 0) {
        return NULL;
    }
    return (const wchar_t*)(row->l_param & ~(LPARAM)1);
}

static void clear_commit_file_rows(CommitWindowState* state) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (state->rows[i].l_param) {
            void* row_path = (void*)(state->rows[i].l_param & ~(LPARAM)1);
            free(row_path);
        }
    }
    state->row_count = 0;
    state->selection_anchor = -1;
    state->drag_select_active = FALSE;
    state->drag_select_box_visible = FALSE;
    if (state->file_list && !state->suppress_file_list_invalidate) {
        InvalidateRect(state->file_list, NULL, TRUE);
    }
}

static void free_commit_changes_back_buffer(CommitWindowState* state) {
    if (!state) {
        return;
    }
    if (state->changes_back_bitmap) {
        DeleteObject(state->changes_back_bitmap);
        state->changes_back_bitmap = NULL;
    }
    state->changes_back_width = 0;
    state->changes_back_height = 0;
}

static int find_collapsed_folder_index(CommitWindowState* state, const wchar_t* folder_path) {
    size_t i;
    if (!state || !folder_path || !folder_path[0]) {
        return -1;
    }
    for (i = 0; i < state->collapsed_folder_count; ++i) {
        if (_wcsicmp(state->collapsed_folders[i].path, folder_path) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static BOOL is_folder_collapsed(CommitWindowState* state, const wchar_t* folder_path) {
    int i = find_collapsed_folder_index(state, folder_path);
    return (i >= 0) ? state->collapsed_folders[i].collapsed : FALSE;
}

static void toggle_folder_collapsed(CommitWindowState* state, const wchar_t* folder_path) {
    int i;
    CollapsedFolderState* next;
    size_t next_capacity;
    if (!state || !folder_path || !folder_path[0]) {
        return;
    }
    i = find_collapsed_folder_index(state, folder_path);
    if (i >= 0) {
        state->collapsed_folders[i].collapsed = !state->collapsed_folders[i].collapsed;
        return;
    }
    if (state->collapsed_folder_count == state->collapsed_folder_capacity) {
        next_capacity = state->collapsed_folder_capacity ? state->collapsed_folder_capacity * 2 : 16;
        next = (CollapsedFolderState*)realloc(state->collapsed_folders, next_capacity * sizeof(CollapsedFolderState));
        if (!next) {
            return;
        }
        state->collapsed_folders = next;
        state->collapsed_folder_capacity = next_capacity;
    }
    ZeroMemory(&state->collapsed_folders[state->collapsed_folder_count], sizeof(state->collapsed_folders[state->collapsed_folder_count]));
    StringCchCopyW(state->collapsed_folders[state->collapsed_folder_count].path, ARRAYSIZE(state->collapsed_folders[state->collapsed_folder_count].path), folder_path);
    state->collapsed_folders[state->collapsed_folder_count].collapsed = TRUE;
    ++state->collapsed_folder_count;
}

static void update_folder_row_marker(CommitWindowState* state, const wchar_t* folder_path) {
    int i;
    if (!state || !folder_path || !folder_path[0]) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        const wchar_t* row_folder = commit_item_folder_path_param(state, i);
        wchar_t* marker;
        if (!row_folder || _wcsicmp(row_folder, folder_path) != 0) {
            continue;
        }
        marker = wcsrchr(state->rows[i].text[0], L'[');
        if (marker) {
            if (is_folder_collapsed(state, folder_path)) {
                int file_count = 0;
                int row_index;
                for (row_index = 0; row_index < (int)state->row_count; ++row_index) {
                    const wchar_t* item_path;
                    if (state->rows[row_index].is_folder_row) {
                        continue;
                    }
                    item_path = commit_item_path_param(state, row_index);
                    if (path_is_within_folder(item_path, folder_path)) {
                        ++file_count;
                    }
                }
                StringCchPrintfW(marker,
                    ARRAYSIZE(state->rows[i].text[0]) - (size_t)(marker - state->rows[i].text[0]),
                    L"[+] (%dfiles)",
                    file_count);
            } else {
                StringCchCopyW(marker, ARRAYSIZE(state->rows[i].text[0]) - (size_t)(marker - state->rows[i].text[0]), L"[-]");
            }
        }
    }
}

static BOOL get_synthetic_header_folder_path(CommitWindowState* state, int row, wchar_t* folder_path, size_t folder_path_count) {
    const wchar_t* row_path;
    if (!state || !state->file_list || row < 0 || !folder_path || folder_path_count == 0) {
        return FALSE;
    }
    row_path = commit_item_folder_path_param(state, row);
    if (!row_path || !row_path[0]) {
        return FALSE;
    }
    StringCchCopyW(folder_path, folder_path_count, row_path);
    return folder_path[0] != L'\0';
}

static BOOL path_is_within_folder(const wchar_t* item_path, const wchar_t* folder_path) {
    size_t folder_len;
    if (!item_path || !item_path[0] || !folder_path || !folder_path[0]) {
        return FALSE;
    }
    folder_len = wcslen(folder_path);
    if (_wcsnicmp(item_path, folder_path, folder_len) != 0) {
        return FALSE;
    }
    return item_path[folder_len] == L'\0' || item_path[folder_len] == L'/' || item_path[folder_len] == L'\\';
}

static void set_folder_children_check_state(CommitWindowState* state, const wchar_t* folder_path, BOOL checked) {
    int row_count;
    int i;
    if (!state || !folder_path || !folder_path[0]) {
        return;
    }
    row_count = commit_list_row_count(state);
    state->suppress_check_events = TRUE;
    for (i = 0; i < row_count; ++i) {
        const wchar_t* file_path = commit_item_path_param(state, i);
        const wchar_t* header_path = commit_item_folder_path_param(state, i);
        const wchar_t* row_path = file_path ? file_path : header_path;
        if (row_path && path_is_within_folder(row_path, folder_path)) {
            commit_list_set_check(state, i, checked);
        }
    }
    state->suppress_check_events = FALSE;
}

static const wchar_t* commit_display_name(const wchar_t* full_path, BOOL shorten_parent_prefix) {
    const wchar_t* slash;
    const wchar_t* backslash;
    const wchar_t* cut;
    if (!full_path) {
        return L"";
    }
    if (!shorten_parent_prefix) {
        return full_path;
    }
    slash = wcsrchr(full_path, L'/');
    backslash = wcsrchr(full_path, L'\\');
    cut = slash;
    if (backslash && (!cut || backslash > cut)) {
        cut = backslash;
    }
    return cut ? (cut + 1) : full_path;
}

static void commit_parent_path(const wchar_t* full_path, wchar_t* parent, size_t parent_count) {
    const wchar_t* name = commit_display_name(full_path, TRUE);
    size_t prefix_len;
    if (!parent || parent_count == 0) {
        return;
    }
    parent[0] = L'\0';
    if (!full_path || !name || name <= full_path) {
        return;
    }
    prefix_len = (size_t)(name - full_path - 1);
    if (prefix_len > 0) {
        StringCchCopyNW(parent, parent_count, full_path, prefix_len);
    }
}

