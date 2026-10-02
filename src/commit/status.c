static const wchar_t* commit_status_caption(const wchar_t* code) {
    if (!code || !code[0]) {
        return L"edit";
    }

    if (code[0] == L'?' || code[1] == L'?') {
        return L"ADD";
    }
    if (code[0] == L'A' || code[1] == L'A') {
        return L"ADD";
    }
    if (code[0] == L'D' || code[1] == L'D') {
        return L"DEL";
    }
    if (code[0] == L'R' || code[1] == L'R') {
        return L"rename";
    }
    if (code[0] == L'C' || code[1] == L'C') {
        return L"copy";
    }
    if (code[0] == L'U' || code[1] == L'U') {
        return L"conflict";
    }
    return L"edit";
}

static const wchar_t* path_extension(const wchar_t* path) {
    const wchar_t* dot;
    const wchar_t* slash;
    const wchar_t* backslash;

    if (!path) {
        return L"";
    }

    dot = wcsrchr(path, L'.');
    slash = wcsrchr(path, L'/');
    backslash = wcsrchr(path, L'\\');
    if (!dot || (slash && dot < slash) || (backslash && dot < backslash)) {
        return L"";
    }
    return dot;
}

static BOOL is_image_file_path(const wchar_t* path) {
    static const wchar_t* const image_extensions[] = {
        L".bmp", L".dib", L".emf", L".gif", L".ico", L".jfif", L".jpe", L".jpeg",
        L".jpg", L".png", L".tif", L".tiff", L".webp", L".wmf"
    };
    const wchar_t* extension;
    size_t i;

    if (!path || !path[0]) {
        return FALSE;
    }

    extension = path_extension(path);
    if (!extension || !extension[0]) {
        return FALSE;
    }

    for (i = 0; i < ARRAYSIZE(image_extensions); ++i) {
        if (_wcsicmp(extension, image_extensions[i]) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static const wchar_t* commit_status_caption_with_stats(const wchar_t* code, int added_lines, int removed_lines) {
    const wchar_t* base = commit_status_caption(code);
    BOOL has_text_line_stats = (added_lines > 0 || removed_lines > 0) ? TRUE : FALSE;
    BOOL is_added = (code && (code[0] == L'?' || code[1] == L'?' || code[0] == L'A' || code[1] == L'A')) ? TRUE : FALSE;
    BOOL is_deleted = (code && (code[0] == L'D' || code[1] == L'D')) ? TRUE : FALSE;
    BOOL is_modified = (code && (code[0] == L'M' || code[1] == L'M')) ? TRUE : FALSE;

    if (!has_text_line_stats) {
        if (is_modified || _wcsicmp(base, L"edit") == 0) {
            return L"EDIT";
        }
        return base;
    }

    if (is_added) {
        return L"ADD";
    }
    if (is_deleted) {
        return L"DEL";
    }

    if (added_lines > 0 && removed_lines == 0) {
        return L"edit";
    }
    if (removed_lines > 0 && added_lines == 0) {
        return L"edit";
    }
    return L"edit";
}

static BOOL get_file_size_from_worktree(const wchar_t* repo_path, const wchar_t* path, ULONGLONG* size_out) {
    wchar_t full_path[4096];
    WIN32_FILE_ATTRIBUTE_DATA attrs;
    wchar_t* cursor;

    if (!repo_path || !repo_path[0] || !path || !path[0] || !size_out) {
        return FALSE;
    }
    if (FAILED(StringCchCopyW(full_path, ARRAYSIZE(full_path), repo_path))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), L"\\"))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), path))) {
        return FALSE;
    }
    cursor = full_path;
    while (*cursor) {
        if (*cursor == L'/') {
            *cursor = L'\\';
        }
        ++cursor;
    }
    if (!GetFileAttributesExW(full_path, GetFileExInfoStandard, &attrs)) {
        return FALSE;
    }
    if (attrs.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        return FALSE;
    }
    *size_out = (((ULONGLONG)attrs.nFileSizeHigh) << 32) | (ULONGLONG)attrs.nFileSizeLow;
    return TRUE;
}

static BOOL get_blob_size_from_git(const wchar_t* repo_path, const wchar_t* revision, const wchar_t* path, ULONGLONG* size_out) {
    wchar_t object_spec[4096];
    wchar_t quoted_object_spec[4096];
    wchar_t args[4608];
    wchar_t* output = NULL;
    wchar_t* line;
    wchar_t* end;
    DWORD exit_code = 0;
    unsigned long long value;

    if (!repo_path || !repo_path[0] || !path || !path[0] || !size_out) {
        return FALSE;
    }
    if (revision && revision[0]) {
        if (FAILED(StringCchPrintfW(object_spec, ARRAYSIZE(object_spec), L"%s:%s", revision, path))) {
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(object_spec, ARRAYSIZE(object_spec), L":%s", path))) {
            return FALSE;
        }
    }
    if (!quote_argument(object_spec, quoted_object_spec, ARRAYSIZE(quoted_object_spec))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"cat-file -s %s", quoted_object_spec))) {
        return FALSE;
    }
    if (!run_git_capture(repo_path, args, &output, &exit_code) || exit_code != 0 || !output || !output[0]) {
        free(output);
        return FALSE;
    }
    line = output;
    while (*line == L'\r' || *line == L'\n' || *line == L' ' || *line == L'\t') {
        ++line;
    }
    value = _wcstoui64(line, &end, 10);
    free(output);
    if (!end || (*end != L'\0' && *end != L'\r' && *end != L'\n')) {
        return FALSE;
    }
    *size_out = (ULONGLONG)value;
    return TRUE;
}

static void format_file_size_preview(ULONGLONG size_bytes, wchar_t* out, size_t out_count) {
    static const wchar_t* units[] = { L"b", L"kb", L"mb", L"gb", L"tb" };
    double value = (double)size_bytes;
    int unit_index = 0;
    wchar_t number_part[16];
    int decimals = 0;

    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    while (value >= 1024.0 && unit_index < 4) {
        value /= 1024.0;
        ++unit_index;
    }
    if (value < 10.0 && unit_index > 0) {
        decimals = 1;
    }
    if (decimals > 0) {
        StringCchPrintfW(number_part, ARRAYSIZE(number_part), L"%.1f", value);
        if (wcslen(number_part) > 3) {
            decimals = 0;
        }
    }
    if (decimals == 0) {
        StringCchPrintfW(number_part, ARRAYSIZE(number_part), L"%.0f", value);
    }
    if (wcslen(number_part) > 3) {
        StringCchCopyW(number_part, ARRAYSIZE(number_part), L"999");
    }
    StringCchPrintfW(out, out_count, L"%s%s", number_part, units[unit_index]);
}

static BOOL is_size_preview_text(const wchar_t* text) {
    const wchar_t* p;
    const wchar_t* units[] = { L"b", L"kb", L"mb", L"gb", L"tb" };
    int i;
    size_t len;
    size_t unit_len;

    if (!text || !text[0]) {
        return FALSE;
    }

    p = text;
    while (*p && ((*p >= L'0' && *p <= L'9') || *p == L'.')) {
        ++p;
    }
    if (p == text || *p == L'\0') {
        return FALSE;
    }

    len = wcslen(text);
    for (i = 0; i < 5; ++i) {
        unit_len = wcslen(units[i]);
        if (len >= unit_len && _wcsicmp(text + (len - unit_len), units[i]) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL split_size_preview_text(const wchar_t* text, wchar_t* number_part, size_t number_count, wchar_t* unit_part, size_t unit_count) {
    const wchar_t* p;

    if (!is_size_preview_text(text) || !number_part || number_count == 0 || !unit_part || unit_count == 0) {
        return FALSE;
    }

    p = text;
    while (*p && ((*p >= L'0' && *p <= L'9') || *p == L'.')) {
        ++p;
    }
    if (p == text || *p == L'\0') {
        return FALSE;
    }

    if (FAILED(StringCchCopyNW(number_part, number_count, text, (size_t)(p - text)))) {
        return FALSE;
    }
    if (FAILED(StringCchCopyW(unit_part, unit_count, p))) {
        return FALSE;
    }
    return TRUE;
}

static BOOL count_worktree_text_lines(const wchar_t* repo_path, const wchar_t* path, int* line_count_out) {
    wchar_t full_path[4096];
    HANDLE handle = INVALID_HANDLE_VALUE;
    BYTE buffer[8192];
    DWORD bytes_read = 0;
    BOOL any_bytes = FALSE;
    int lines = 0;
    BOOL last_was_newline = FALSE;
    wchar_t* cursor;

    if (!repo_path || !repo_path[0] || !path || !path[0] || !line_count_out) {
        return FALSE;
    }

    if (FAILED(StringCchCopyW(full_path, ARRAYSIZE(full_path), repo_path))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), L"\\"))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), path))) {
        return FALSE;
    }
    cursor = full_path;
    while (*cursor) {
        if (*cursor == L'/') {
            *cursor = L'\\';
        }
        ++cursor;
    }

    handle = CreateFileW(full_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        return FALSE;
    }

    while (ReadFile(handle, buffer, sizeof(buffer), &bytes_read, NULL) && bytes_read > 0) {
        DWORD i;
        any_bytes = TRUE;
        for (i = 0; i < bytes_read; ++i) {
            if (buffer[i] == 0) {
                CloseHandle(handle);
                return FALSE;
            }
            if (buffer[i] == '\n') {
                ++lines;
                last_was_newline = TRUE;
            } else {
                last_was_newline = FALSE;
            }
        }
    }

    CloseHandle(handle);
    if (any_bytes && !last_was_newline) {
        ++lines;
    }
    *line_count_out = lines;
    return TRUE;
}

static void set_binary_size_cells(
    const wchar_t* repo_path,
    const wchar_t* path,
    const wchar_t* code,
    wchar_t* added,
    size_t added_count,
    wchar_t* removed,
    size_t removed_count) {
    BOOL is_deleted = (code && (code[0] == L'D' || code[1] == L'D')) ? TRUE : FALSE;
    ULONGLONG size_value = 0;

    if (!added || !removed) {
        return;
    }
    StringCchCopyW(added, added_count, L"");
    StringCchCopyW(removed, removed_count, L"");

    if (is_deleted) {
        if (get_blob_size_from_git(repo_path, L"HEAD", path, &size_value) || get_blob_size_from_git(repo_path, L"", path, &size_value)) {
            format_file_size_preview(size_value, removed, removed_count);
        }
    } else {
        if (get_file_size_from_worktree(repo_path, path, &size_value)
            || get_blob_size_from_git(repo_path, L"HEAD", path, &size_value)
            || get_blob_size_from_git(repo_path, L"", path, &size_value)) {
            format_file_size_preview(size_value, added, added_count);
        }
    }
}

/* Reference implementation kept for the benchmark baseline build
   (-DGITPRIME_BASELINE_DIFFSTATS): two git invocations per changed path. The
   shipping build batches this work in collect_commit_diff_stats. */
static BOOL get_commit_diff_stats(const wchar_t* repo_path, const wchar_t* path, wchar_t* added, size_t added_count, wchar_t* removed, size_t removed_count, BOOL* binary_out) {
    wchar_t quoted_path[4096];
    wchar_t args[1024];
    wchar_t* output;
    wchar_t* mutable_output;
    wchar_t* line;
    wchar_t* context;
    DWORD exit_code;
    long total_added = 0;
    long total_removed = 0;
    BOOL any = FALSE;
    BOOL binary = FALSE;
    int pass;

    if (!path || !path[0]) {
        return FALSE;
    }
    if (binary_out) {
        *binary_out = FALSE;
    }

    if (!quote_argument(path, quoted_path, ARRAYSIZE(quoted_path))) {
        return FALSE;
    }
    StringCchCopyW(added, added_count, L"0");
    StringCchCopyW(removed, removed_count, L"0");

    for (pass = 0; pass < 2; ++pass) {
        if (FAILED(StringCchPrintfW(
            args,
            ARRAYSIZE(args),
            pass == 0 ? L"diff --numstat -- %s" : L"diff --numstat --cached -- %s",
            quoted_path))) {
            return FALSE;
        }

        output = NULL;
        if (!run_git_capture(repo_path, args, &output, &exit_code) || exit_code != 0 || !output || !output[0]) {
            free(output);
            continue;
        }

        mutable_output = output;
        line = wcstok_s(mutable_output, L"\r\n", &context);
        while (line) {
            wchar_t* first_tab = wcschr(line, L'\t');
            wchar_t* second_tab = first_tab ? wcschr(first_tab + 1, L'\t') : NULL;
            if (first_tab && second_tab) {
                wchar_t* added_value;
                wchar_t* removed_value;
                wchar_t* added_end;
                wchar_t* removed_end;
                long parsed_added;
                long parsed_removed;

                *first_tab = L'\0';
                *second_tab = L'\0';
                added_value = line;
                removed_value = first_tab + 1;

                if ((added_value[0] == L'-' && added_value[1] == L'\0') ||
                    (removed_value[0] == L'-' && removed_value[1] == L'\0')) {
                    binary = TRUE;
                    any = TRUE;
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }

                parsed_added = wcstol(added_value, &added_end, 10);
                parsed_removed = wcstol(removed_value, &removed_end, 10);
                if (added_end && *added_end == L'\0' && removed_end && *removed_end == L'\0') {
                    total_added += parsed_added;
                    total_removed += parsed_removed;
                    any = TRUE;
                }
            }
            line = wcstok_s(NULL, L"\r\n", &context);
        }
        free(output);
    }

    if (!any) {
        return FALSE;
    }

    if (binary) {
        if (binary_out) {
            *binary_out = TRUE;
        }
        StringCchCopyW(added, added_count, L"");
        StringCchCopyW(removed, removed_count, L"");
    } else {
        if (total_added > 0) {
            StringCchPrintfW(added, added_count, L"%ld", total_added);
        } else {
            StringCchCopyW(added, added_count, L"");
        }
        if (total_removed > 0) {
            StringCchPrintfW(removed, removed_count, L"%ld", total_removed);
        } else {
            StringCchCopyW(removed, removed_count, L"");
        }
    }

    return TRUE;
}

static void refresh_commit_branch(CommitWindowState* state) {
    wchar_t* output;
    wchar_t* line;
    DWORD exit_code;

    state->branch[0] = L'\0';
    output = NULL;
    if (run_git_capture(state->repo_path, L"branch --show-current", &output, &exit_code) && exit_code == 0 && output) {
        line = output;
        while (*line == L'\r' || *line == L'\n') {
            ++line;
        }
        StringCchCopyW(state->branch, ARRAYSIZE(state->branch), line);
        line = wcspbrk(state->branch, L"\r\n");
        if (line) {
            *line = L'\0';
        }
    }
    free(output);

    if (!state->branch[0]) {
        StringCchCopyW(state->branch, ARRAYSIZE(state->branch), L"(detached HEAD)");
    }
    if (state->branch_value) {
        SetWindowTextW(state->branch_value, state->branch);
    }
    SetWindowTextW(state->branch_edit, state->branch);
}

static void update_branch_input_mode(CommitWindowState* state) {
    BOOL new_branch;

    if (!state || !state->hwnd) {
        return;
    }

    new_branch = (SendMessageW(GetDlgItem(state->hwnd, IDC_COMMIT_NEW_BRANCH_ON), BM_GETCHECK, 0, 0) == BST_CHECKED);
    ShowWindow(state->branch_edit, new_branch ? SW_SHOW : SW_HIDE);
    ShowWindow(state->branch_value, new_branch ? SW_HIDE : SW_SHOW);
    if (new_branch) {
        SetFocus(state->branch_edit);
        SendMessageW(state->branch_edit, EM_SETSEL, 0, -1);
    } else if (state->branch_edit) {
        SetWindowTextW(state->branch_edit, state->branch);
    }
}

static void set_commit_list_checkboxes(CommitWindowState* state, BOOL enabled) {
    (void)state;
    (void)enabled;
}

static void draw_commit_path_cell(CommitWindowState* state, LPNMLVCUSTOMDRAW lv_draw) {
    (void)state;
    (void)lv_draw;
}

static void update_commit_counts(HWND label, int selected, int modified, int unversioned) {
    wchar_t counts[160];
    wchar_t part[64];
    BOOL has_any;

    counts[0] = L'\0';
    has_any = FALSE;

    if (selected > 0) {
        StringCchPrintfW(part, ARRAYSIZE(part), L"%d selected", selected);
        StringCchCopyW(counts, ARRAYSIZE(counts), part);
        has_any = TRUE;
    }
    if (modified > 0) {
        StringCchPrintfW(part, ARRAYSIZE(part), has_any ? L", %d edit" : L"%d edit", modified);
        StringCchCatW(counts, ARRAYSIZE(counts), part);
        has_any = TRUE;
    }
    if (unversioned > 0) {
        StringCchPrintfW(part, ARRAYSIZE(part), has_any ? L", %d new" : L"%d new", unversioned);
        StringCchCatW(counts, ARRAYSIZE(counts), part);
        has_any = TRUE;
    }
    if (!has_any) {
        counts[0] = L'\0';
    }

    SetWindowTextW(label, counts);
}

static void draw_commit_counts_label(const DRAWITEMSTRUCT* dis) {
    wchar_t text[160];
    int len;
    int i = 0;
    RECT bounds;
    HBRUSH bg;
    HFONT old_font;

    if (!dis || dis->CtlID != IDC_COMMIT_COUNTS) {
        return;
    }

    GetWindowTextW(dis->hwndItem, text, ARRAYSIZE(text));
    bounds = dis->rcItem;
    bg = CreateSolidBrush(g_commit_background_color);
    FillRect(dis->hDC, &bounds, bg ? bg : (HBRUSH)(COLOR_WINDOW + 1));
    if (bg) {
        DeleteObject(bg);
    }

    SetBkMode(dis->hDC, TRANSPARENT);
    len = (int)wcslen(text);
    old_font = SelectObject(dis->hDC, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));

    while (i < len) {
        SIZE part_size = { 0, 0 };
        int start = i;
        BOOL is_number;
        while (i < len && text[i] == L' ') {
            ++i;
        }
        start = i;
        is_number = (i < len && text[i] >= L'0' && text[i] <= L'9');
        while (i < len) {
            BOOL digit = (text[i] >= L'0' && text[i] <= L'9');
            if (digit != is_number) {
                break;
            }
            ++i;
        }
        if (start < i) {
            RECT draw_rc = bounds;
            COLORREF token_color = is_number ? g_commit_text_color : g_commit_counts_secondary_text_color;
            SelectObject(dis->hDC, (is_number && g_ui_bold_font) ? g_ui_bold_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)));
            SetTextColor(dis->hDC, token_color);
            DrawTextW(dis->hDC, text + start, i - start, &draw_rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            GetTextExtentPoint32W(dis->hDC, text + start, i - start, &part_size);
            bounds.left += part_size.cx;
        }
        if (i < len && text[i] == L' ') {
            SIZE space_size = { 0, 0 };
            GetTextExtentPoint32W(dis->hDC, L" ", 1, &space_size);
            bounds.left += space_size.cx;
            ++i;
        }
    }
    SelectObject(dis->hDC, old_font);
}

static const wchar_t* amend_code_caption(wchar_t status_code) {
    switch (status_code) {
    case L'A':
        return L"ADD";
    case L'M':
        return L"EDIT";
    case L'D':
        return L"DEL";
    case L'R':
        return L"rename";
    case L'C':
        return L"copy";
    case L'T':
        return L"type";
    default:
        return L"EDIT";
    }
}

static BOOL commit_list_has_path(CommitWindowState* state, const wchar_t* path) {
    int i;
    int row_count;
    const wchar_t* existing;

    if (!state || !path || !path[0]) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        existing = commit_item_path_param(state, i);
        if (existing && _wcsicmp(existing, path) == 0) {
            return TRUE;
        }
    }

    return FALSE;
}

static int parse_commit_stat_cell(const wchar_t* text) {
    wchar_t* end;
    long value;
    unsigned long long uvalue;
    wchar_t unit[3];
    size_t unit_len;

    if (!text || !text[0]) {
        return 0;
    }

    uvalue = _wcstoui64(text, &end, 10);
    if (end && *end) {
        unit_len = 0;
        while (end[unit_len] && unit_len < 2) {
            unit[unit_len] = (wchar_t)towlower(end[unit_len]);
            ++unit_len;
        }
        unit[unit_len] = L'\0';
        if ((unit_len == 1 && unit[0] == L'b') || (unit_len == 2 && unit[0] == L'k' && unit[1] == L'b')
            || (unit_len == 2 && unit[0] == L'm' && unit[1] == L'b')
            || (unit_len == 2 && unit[0] == L'g' && unit[1] == L'b')
            || (unit_len == 2 && unit[0] == L't' && unit[1] == L'b')) {
            if (unit[0] == L'k') {
                uvalue *= 1024ULL;
            } else if (unit[0] == L'm') {
                uvalue *= 1024ULL * 1024ULL;
            } else if (unit[0] == L'g') {
                uvalue *= 1024ULL * 1024ULL * 1024ULL;
            } else if (unit[0] == L't') {
                uvalue *= 1024ULL * 1024ULL * 1024ULL * 1024ULL;
            }
            return (uvalue > 2147483647ULL) ? 2147483647 : (int)uvalue;
        }
    }

    value = wcstol(text, &end, 10);
    if (!end || *end != L'\0') {
        return 0;
    }
    return (int)value;
}

static BOOL commit_entry_is_unversioned(const CommitStatusEntry* entry) {
    return entry && (entry->code[0] == L'?' || entry->code[1] == L'?');
}

static const wchar_t* commit_entry_status_caption(const CommitStatusEntry* entry, CommitEntryRenderMode mode) {
    if (!entry) {
        return L"";
    }
    if (mode == COMMIT_ENTRY_RENDER_HISTORY) {
        return history_change_status_text(entry->code);
    }
    return commit_status_caption_with_stats(entry->code, entry->added_lines, entry->removed_lines);
}

static void render_commit_entry_stat_cells(
    CommitWindowState* state,
    const CommitStatusEntry* entry,
    CommitEntryRenderMode mode,
    BOOL history_lazy_stats,
    wchar_t* added,
    size_t added_count,
    wchar_t* removed,
    size_t removed_count) {
    const wchar_t* status_caption;

    StringCchCopyW(added, added_count, L"");
    StringCchCopyW(removed, removed_count, L"");
    if (!entry) {
        return;
    }

    if (mode == COMMIT_ENTRY_RENDER_HISTORY) {
        if (history_lazy_stats) {
            StringCchCopyW(added, added_count, L"...");
            StringCchCopyW(removed, removed_count, L"...");
        } else {
            StringCchCopyW(added, added_count, entry->added_text);
            StringCchCopyW(removed, removed_count, entry->removed_text);
        }
        return;
    }

    status_caption = commit_entry_status_caption(entry, mode);
    if (entry->binary) {
        set_binary_size_cells(
            state->repo_path,
            entry->path,
            entry->code,
            added,
            added_count,
            removed,
            removed_count);
    } else if (wcscmp(status_caption, L"EDIT") == 0) {
        StringCchCopyW(added, added_count, L"-");
        StringCchCopyW(removed, removed_count, L"-");
    } else {
        if (entry->added_lines > 0) {
            StringCchPrintfW(added, added_count, L"%d", entry->added_lines);
        }
        if (entry->removed_lines > 0) {
            StringCchPrintfW(removed, removed_count, L"%d", entry->removed_lines);
        }
    }
}

static void render_commit_entry_row(
    CommitWindowState* state,
    const CommitStatusEntry* entry,
    CommitEntryRenderMode mode,
    BOOL history_lazy_stats,
    const wchar_t* display_path,
    int tree_depth,
    int* item_count,
    int* modified_count,
    int* unversioned_count) {
    int row;
    wchar_t added[32];
    wchar_t removed[32];

    if (!state || !entry || !entry->path[0]) {
        return;
    }

    row = commit_list_insert_row(state, display_path && display_path[0] ? display_path : entry->path, (LPARAM)duplicate_commit_path(entry->path));
    if (row < 0) {
        return;
    }

    state->rows[row].tree_depth = tree_depth;
    commit_list_set_text(state, row, 1, (wchar_t*)path_extension(entry->path));
    commit_list_set_text(state, row, 2, commit_entry_status_caption(entry, mode));
    render_commit_entry_stat_cells(state, entry, mode, history_lazy_stats, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed));
    commit_list_set_text(state, row, 3, added);
    commit_list_set_text(state, row, 4, removed);
    commit_list_set_check(state, row, TRUE);
    if (mode == COMMIT_ENTRY_RENDER_HISTORY) {
        state->rows[row].history_stats_loaded = !history_lazy_stats;
    }

    if (commit_entry_is_unversioned(entry)) {
        if (unversioned_count) {
            ++*unversioned_count;
        }
    } else if (modified_count) {
        ++*modified_count;
    }
    if (item_count) {
        ++*item_count;
    }
}

static void render_commit_entries(
    CommitWindowState* state,
    CommitStatusEntry* entries,
    size_t entry_count,
    CommitEntryRenderMode mode,
    BOOL force_flat,
    int* item_count,
    int* modified_count,
    int* unversioned_count) {
    typedef struct {
        wchar_t path[2048];
        wchar_t parent[2048];
        wchar_t name[260];
        wchar_t display_name[1024];
        wchar_t display_path[2048];
        int file_count;
        int direct_file_count;
        int shown_child_count;
        int total_added;
        int total_removed;
        int row_index;
        BOOL show;
        BOOL rendered;
        BOOL hidden_by_merge;
        int representative_index;
    } FolderInfo;

    FolderInfo* folders = NULL;
    size_t folder_count = 0;
    size_t folder_capacity = 0;
    size_t entry_index;
    size_t folder_index;

    if (!state || !entries) {
        return;
    }

    state->has_synthetic_headers = FALSE;
    if (force_flat || entry_count > 1000) {
        for (entry_index = 0; entry_index < entry_count; ++entry_index) {
            render_commit_entry_row(
                state,
                &entries[entry_index],
                mode,
                mode == COMMIT_ENTRY_RENDER_HISTORY,
                entries[entry_index].path,
                0,
                item_count,
                modified_count,
                unversioned_count);
        }
        return;
    }

    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        wchar_t path_copy[2048];
        wchar_t* component_context;
        wchar_t* component;
        wchar_t folder_path[2048];
        wchar_t parent_path[2048];

        StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
        folder_path[0] = L'\0';
        parent_path[0] = L'\0';
        component_context = NULL;
        component = wcstok_s(path_copy, L"/\\", &component_context);
        while (component) {
            wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
            size_t i;
            int folder_at = -1;
            if (!peek) {
                for (i = 0; i < folder_count; ++i) {
                    if (_wcsicmp(folders[i].path, parent_path) == 0) {
                        ++folders[i].direct_file_count;
                        break;
                    }
                }
                break;
            }
            if (folder_path[0]) {
                StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
            }
            StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);
            for (i = 0; i < folder_count; ++i) {
                if (_wcsicmp(folders[i].path, folder_path) == 0) {
                    folder_at = (int)i;
                    break;
                }
            }
            if (folder_at < 0) {
                if (folder_count == folder_capacity) {
                    size_t next_capacity = folder_capacity ? folder_capacity * 2 : 32;
                    FolderInfo* next_folders = (FolderInfo*)realloc(folders, next_capacity * sizeof(FolderInfo));
                    if (!next_folders) {
                        break;
                    }
                    folders = next_folders;
                    folder_capacity = next_capacity;
                }
                folder_at = (int)folder_count;
                ZeroMemory(&folders[folder_count], sizeof(folders[folder_count]));
                StringCchCopyW(folders[folder_count].path, ARRAYSIZE(folders[folder_count].path), folder_path);
                StringCchCopyW(folders[folder_count].parent, ARRAYSIZE(folders[folder_count].parent), parent_path);
                StringCchCopyW(folders[folder_count].name, ARRAYSIZE(folders[folder_count].name), component);
                StringCchCopyW(folders[folder_count].display_name, ARRAYSIZE(folders[folder_count].display_name), component);
                StringCchCopyW(folders[folder_count].display_path, ARRAYSIZE(folders[folder_count].display_path), folder_path);
                folders[folder_count].row_index = -1;
                folders[folder_count].representative_index = (int)folder_count;
                ++folder_count;
            }
            if (folder_at >= 0) {
                ++folders[folder_at].file_count;
            }
            StringCchCopyW(parent_path, ARRAYSIZE(parent_path), folder_path);
            component = peek;
        }
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        int name_len = (int)wcslen(folders[folder_index].name);
        int hidden_cost = folders[folder_index].file_count * (name_len + 1);
        int shown_cost = (name_len + 1) + 1;
        folders[folder_index].show = (hidden_cost > shown_cost);
        folders[folder_index].shown_child_count = 0;
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        if (folders[folder_index].show && folders[folder_index].parent[0]) {
            size_t i;
            for (i = 0; i < folder_count; ++i) {
                if (_wcsicmp(folders[i].path, folders[folder_index].parent) == 0) {
                    ++folders[i].shown_child_count;
                    break;
                }
            }
        }
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        size_t current = folder_index;
        if (!folders[current].show || folders[current].hidden_by_merge) {
            continue;
        }
        while (folders[current].show && folders[current].shown_child_count == 1 && folders[current].direct_file_count == 0) {
            size_t i;
            int child = -1;
            for (i = 0; i < folder_count; ++i) {
                if (folders[i].show && _wcsicmp(folders[i].parent, folders[current].path) == 0) {
                    child = (int)i;
                    break;
                }
            }
            if (child < 0) {
                break;
            }
            folders[child].hidden_by_merge = TRUE;
            folders[child].representative_index = (int)folder_index;
            StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), L"/");
            StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), folders[child].name);
            StringCchCopyW(folders[folder_index].display_path, ARRAYSIZE(folders[folder_index].display_path), folders[child].path);
            current = (size_t)child;
        }
    }

    {
        int pass;
        for (pass = 0; pass < 2; ++pass) {
            for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                wchar_t path_copy[2048];
                wchar_t* component_context;
                wchar_t* component;
                wchar_t folder_path[2048];
                wchar_t pending_prefix[2048];
                int visible_depth = 0;
                BOOL ancestor_collapsed = FALSE;
                const wchar_t* file_name = NULL;
                BOOL has_folder = (wcschr(entries[entry_index].path, L'/') || wcschr(entries[entry_index].path, L'\\')) ? TRUE : FALSE;

                if ((pass == 0 && has_folder) || (pass == 1 && !has_folder)) {
                    continue;
                }

                StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
                folder_path[0] = L'\0';
                pending_prefix[0] = L'\0';
                component_context = NULL;
                component = wcstok_s(path_copy, L"/\\", &component_context);
                while (component) {
                    wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
                    if (!peek) {
                        file_name = component;
                        break;
                    }

                    if (folder_path[0]) {
                        StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
                    }
                    StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);

                    {
                        int at = -1;
                        size_t i;
                        for (i = 0; i < folder_count; ++i) {
                            if (_wcsicmp(folders[i].path, folder_path) == 0) {
                                at = (int)i;
                                break;
                            }
                        }
                        if (at >= 0 && folders[at].show) {
                            if (folders[at].hidden_by_merge) {
                                component = peek;
                                continue;
                            }
                            folders[at].total_added += entries[entry_index].added_lines;
                            folders[at].total_removed += entries[entry_index].removed_lines;
                            if (!folders[at].rendered && !ancestor_collapsed) {
                                BOOL collapsed = is_folder_collapsed(state, folders[at].display_path);
                                wchar_t folder_label[2100];
                                int row;
                                if (collapsed) {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [+] (%dfiles)",
                                        pending_prefix,
                                        folders[at].display_name,
                                        folders[at].file_count);
                                } else {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [-]",
                                        pending_prefix,
                                        folders[at].display_name);
                                }
                                row = commit_list_insert_row(state, folder_label, ((LPARAM)duplicate_commit_path(folders[at].display_path)) | 1);
                                if (row >= 0) {
                                    commit_list_set_text(state, row, 2, L"");
                                    commit_list_set_check(state, row, TRUE);
                                    state->rows[row].tree_depth = visible_depth;
                                    state->rows[row].is_folder_row = TRUE;
                                    state->rows[row].history_stats_loaded = TRUE;
                                    folders[at].row_index = row;
                                    state->has_synthetic_headers = TRUE;
                                }
                            }
                            folders[at].rendered = TRUE;
                            if (is_folder_collapsed(state, folders[at].display_path)) {
                                ancestor_collapsed = TRUE;
                            }
                            ++visible_depth;
                            pending_prefix[0] = L'\0';
                        } else {
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), component);
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), L"/");
                        }
                    }

                    component = peek;
                }

                if (!ancestor_collapsed && file_name && file_name[0]) {
                    wchar_t display_path[2100];
                    StringCchPrintfW(display_path, ARRAYSIZE(display_path), L"%s%s", pending_prefix, file_name);
                    render_commit_entry_row(
                        state,
                        &entries[entry_index],
                        mode,
                        mode == COMMIT_ENTRY_RENDER_HISTORY,
                        display_path,
                        visible_depth,
                        item_count,
                        modified_count,
                        unversioned_count);
                }
            }
        }
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        if (folders[folder_index].row_index >= 0 && is_folder_collapsed(state, folders[folder_index].display_path)) {
            wchar_t added[32];
            wchar_t removed[32];
            if (folders[folder_index].total_added > 0) {
                StringCchPrintfW(added, ARRAYSIZE(added), L"%d", folders[folder_index].total_added);
            } else {
                StringCchCopyW(added, ARRAYSIZE(added), L"");
            }
            if (folders[folder_index].total_removed > 0) {
                StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", folders[folder_index].total_removed);
            } else {
                StringCchCopyW(removed, ARRAYSIZE(removed), L"");
            }
            commit_list_set_text(state, folders[folder_index].row_index, 3, added);
            commit_list_set_text(state, folders[folder_index].row_index, 4, removed);
        }
    }

    free(folders);
}

static BOOL unquote_git_status_path(const wchar_t* input, wchar_t* output, size_t output_count) {
    char bytes[4096];
    size_t byte_index;
    const wchar_t* p;
    int required;

    if (!input || !output || output_count == 0) {
        return FALSE;
    }

    output[0] = L'\0';
    if (input[0] != L'"') {
        return SUCCEEDED(StringCchCopyW(output, output_count, input));
    }

    byte_index = 0;
    p = input + 1;
    while (*p && *p != L'"') {
        wchar_t ch = *p++;
        if (ch == L'\\' && *p) {
            ch = *p++;
            switch (ch) {
            case L'a': ch = L'\a'; break;
            case L'b': ch = L'\b'; break;
            case L'f': ch = L'\f'; break;
            case L'n': ch = L'\n'; break;
            case L'r': ch = L'\r'; break;
            case L't': ch = L'\t'; break;
            case L'v': ch = L'\v'; break;
            default:
                if (ch >= L'0' && ch <= L'7') {
                    int value = (int)(ch - L'0');
                    int digits = 1;
                    while (digits < 3 && *p >= L'0' && *p <= L'7') {
                        value = (value * 8) + (int)(*p - L'0');
                        ++p;
                        ++digits;
                    }
                    /* Git emits \NNN for raw path bytes, so keep the byte as-is
                       instead of re-encoding it as UTF-8 below. */
                    if (byte_index + 1 >= ARRAYSIZE(bytes)) {
                        output[0] = L'\0';
                        return FALSE;
                    }
                    bytes[byte_index++] = (char)(unsigned char)(value & 0xFF);
                    continue;
                }
                break;
            }
        }
        if (ch > 127) {
            char utf8_char[8];
            int utf8_len = WideCharToMultiByte(CP_UTF8, 0, &ch, 1, utf8_char, (int)sizeof(utf8_char), NULL, NULL);
            if (utf8_len <= 0 || byte_index + (size_t)utf8_len >= ARRAYSIZE(bytes)) {
                output[0] = L'\0';
                return FALSE;
            }
            memcpy(bytes + byte_index, utf8_char, (size_t)utf8_len);
            byte_index += (size_t)utf8_len;
            continue;
        }
        if (byte_index + 1 >= ARRAYSIZE(bytes)) {
            output[0] = L'\0';
            return FALSE;
        }
        bytes[byte_index++] = (char)(unsigned char)ch;
    }

    if (*p != L'"') {
        output[0] = L'\0';
        return FALSE;
    }

    bytes[byte_index] = '\0';
    required = MultiByteToWideChar(CP_UTF8, 0, bytes, (int)byte_index, output, (int)output_count - 1);
    if (required <= 0) {
        required = MultiByteToWideChar(CP_ACP, 0, bytes, (int)byte_index, output, (int)output_count - 1);
    }
    if (required <= 0) {
        output[0] = L'\0';
        return FALSE;
    }

    output[required] = L'\0';
    return TRUE;
}

static int __cdecl commit_status_entry_compare_qsort(const void* left_ptr, const void* right_ptr) {
    const CommitStatusEntry* left = (const CommitStatusEntry*)left_ptr;
    const CommitStatusEntry* right = (const CommitStatusEntry*)right_ptr;
    return _wcsicmp(left->path, right->path);
}

static CommitWindowState* g_commit_sort_state;

static int __cdecl commit_row_compare_qsort(const void* left_ptr, const void* right_ptr) {
    CommitWindowState* state = g_commit_sort_state;
    const CommitListRow* left_row = (const CommitListRow*)left_ptr;
    const CommitListRow* right_row = (const CommitListRow*)right_ptr;
    wchar_t left_text[2048];
    wchar_t right_text[2048];
    int result;

    if (!state) {
        return 0;
    }

    StringCchCopyW(left_text, ARRAYSIZE(left_text), left_row->text[state->sort_column]);
    StringCchCopyW(right_text, ARRAYSIZE(right_text), right_row->text[state->sort_column]);

    if (state->sort_column == 3 || state->sort_column == 4) {
        int left_value = parse_commit_stat_cell(left_text);
        int right_value = parse_commit_stat_cell(right_text);
        if (left_value < right_value) {
            result = -1;
        } else if (left_value > right_value) {
            result = 1;
        } else {
            result = 0;
        }
    } else {
        result = _wcsicmp(left_text, right_text);
    }

    if (!state->sort_ascending) {
        result = -result;
    }
    return result;
}

static void apply_commit_sort(CommitWindowState* state) {
    if (!state || state->sort_column < 0 || state->has_synthetic_headers) {
        return;
    }
    if (state->sort_column == 0 && state->sort_ascending) {
        if (state->file_list && !state->suppress_file_list_invalidate) {
            InvalidateRect(state->file_list, NULL, TRUE);
        }
        return;
    }
    g_commit_sort_state = state;
    qsort(state->rows, state->row_count, sizeof(CommitListRow), commit_row_compare_qsort);
    g_commit_sort_state = NULL;
    if (state->file_list && !state->suppress_file_list_invalidate) {
        InvalidateRect(state->file_list, NULL, TRUE);
    }
}

typedef struct {
    wchar_t path[2048];
    long added;
    long removed;
    BOOL binary;
} CommitDiffStat;

#ifdef GITPRIME_BASELINE_DIFFSTATS
/* Pre-optimization reference path: two git diff --numstat calls per changed
   path. Only compiled into the harness baseline binary so the benchmark can
   compare the batched implementation against the original behaviour. */
static void collect_commit_diff_stats_per_file(const wchar_t* repo_path, CommitStatusEntry* entries, size_t entry_count) {
    size_t entry_index;

    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        wchar_t added[32];
        wchar_t removed[32];
        BOOL is_binary = FALSE;

        if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
            continue;
        }
        if (get_commit_diff_stats(repo_path, entries[entry_index].path, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed), &is_binary)) {
            entries[entry_index].added_lines = parse_commit_stat_cell(added);
            entries[entry_index].removed_lines = parse_commit_stat_cell(removed);
            entries[entry_index].binary = is_binary;
        }
    }
}
#endif

static int __cdecl commit_diff_stat_compare_qsort(const void* left_ptr, const void* right_ptr) {
    const CommitDiffStat* left = (const CommitDiffStat*)left_ptr;
    const CommitDiffStat* right = (const CommitDiffStat*)right_ptr;
    return _wcsicmp(left->path, right->path);
}

static BOOL append_commit_diff_stats(wchar_t* output, CommitDiffStat** stats, size_t* count, size_t* capacity) {
    CommitDiffStat* current_stats;
    size_t current_count;
    size_t current_capacity;
    wchar_t* context;
    wchar_t* line;

    if (!stats || !count || !capacity) {
        return FALSE;
    }

    current_stats = *stats;
    current_count = *count;
    current_capacity = *capacity;

    if (!output || !output[0]) {
        *stats = current_stats;
        *count = current_count;
        *capacity = current_capacity;
        return TRUE;
    }

    context = NULL;
    line = wcstok_s(output, L"\r\n", &context);
    while (line) {
        wchar_t* first_tab = wcschr(line, L'\t');
        wchar_t* second_tab = first_tab ? wcschr(first_tab + 1, L'\t') : NULL;

        if (first_tab && second_tab) {
            wchar_t* added_value;
            wchar_t* removed_value;
            wchar_t* path_value;
            wchar_t parsed_path[2048];
            wchar_t* end;
            CommitDiffStat stat_entry;

            *first_tab = L'\0';
            *second_tab = L'\0';
            added_value = line;
            removed_value = first_tab + 1;
            path_value = second_tab + 1;

            ZeroMemory(&stat_entry, sizeof(stat_entry));
            if ((added_value[0] == L'-' && added_value[1] == L'\0')
                || (removed_value[0] == L'-' && removed_value[1] == L'\0')) {
                stat_entry.binary = TRUE;
            } else {
                stat_entry.added = wcstol(added_value, &end, 10);
                if (!end || *end != L'\0') {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
                stat_entry.removed = wcstol(removed_value, &end, 10);
                if (!end || *end != L'\0') {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
            }

            if (!unquote_git_status_path(path_value, parsed_path, ARRAYSIZE(parsed_path))) {
                line = wcstok_s(NULL, L"\r\n", &context);
                continue;
            }
            normalize_commit_pathspec(parsed_path, ARRAYSIZE(parsed_path));

            if (parsed_path[0]) {
                if (current_count == current_capacity) {
                    size_t next_capacity = current_capacity ? current_capacity * 2 : 256;
                    CommitDiffStat* next_stats = (CommitDiffStat*)realloc(current_stats, next_capacity * sizeof(CommitDiffStat));
                    if (!next_stats) {
                        *stats = current_stats;
                        *count = current_count;
                        *capacity = current_capacity;
                        return FALSE;
                    }
                    current_stats = next_stats;
                    current_capacity = next_capacity;
                }
                StringCchCopyW(current_stats[current_count].path, ARRAYSIZE(current_stats[current_count].path), parsed_path);
                current_stats[current_count].added = stat_entry.added;
                current_stats[current_count].removed = stat_entry.removed;
                current_stats[current_count].binary = stat_entry.binary;
                ++current_count;
            }
        }

        line = wcstok_s(NULL, L"\r\n", &context);
    }

    *stats = current_stats;
    *count = current_count;
    *capacity = current_capacity;
    return TRUE;
}

static void collect_commit_diff_stats(const wchar_t* repo_path, CommitStatusEntry* entries, size_t entry_count) {
    CommitDiffStat* stats = NULL;
    size_t stat_count = 0;
    size_t stat_capacity = 0;
    wchar_t* output;
    DWORD exit_code;
    size_t stat_index;
    size_t entry_index;
    size_t stats_needed = 0;

    if (!repo_path || !repo_path[0] || !entries || entry_count == 0) {
        return;
    }

    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        if (entries[entry_index].code[0] != L'?' && entries[entry_index].code[1] != L'?') {
            ++stats_needed;
        }
    }
    if (stats_needed == 0) {
        return;
    }

    /* One batched call for worktree-vs-index and one for index-vs-HEAD replaces
       two git invocations per changed path. --no-renames keeps the per-path
       totals identical to the previous pathspec-limited queries. */
    output = NULL;
    if (run_git_capture(repo_path, L"diff --numstat --no-renames", &output, &exit_code) && exit_code == 0 && output) {
        append_commit_diff_stats(output, &stats, &stat_count, &stat_capacity);
    }
    free(output);

    output = NULL;
    if (run_git_capture(repo_path, L"diff --numstat --cached --no-renames", &output, &exit_code) && exit_code == 0 && output) {
        append_commit_diff_stats(output, &stats, &stat_count, &stat_capacity);
    }
    free(output);

    if (stat_count > 1) {
        qsort(stats, stat_count, sizeof(CommitDiffStat), commit_diff_stat_compare_qsort);
    }

    stat_index = 0;
    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        long total_added = 0;
        long total_removed = 0;
        BOOL any = FALSE;
        BOOL binary = FALSE;

        if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
            continue;
        }

        while (stat_index < stat_count && _wcsicmp(stats[stat_index].path, entries[entry_index].path) < 0) {
            ++stat_index;
        }

        {
            size_t scan = stat_index;
            while (scan < stat_count && _wcsicmp(stats[scan].path, entries[entry_index].path) == 0) {
                any = TRUE;
                total_added += stats[scan].added;
                total_removed += stats[scan].removed;
                if (stats[scan].binary) {
                    binary = TRUE;
                }
                ++scan;
            }
        }

        if (!any) {
            continue;
        }

        if (binary) {
            entries[entry_index].binary = TRUE;
            entries[entry_index].added_lines = 0;
            entries[entry_index].removed_lines = 0;
        } else {
            entries[entry_index].binary = FALSE;
            entries[entry_index].added_lines = (int)total_added;
            entries[entry_index].removed_lines = (int)total_removed;
        }
    }

    free(stats);
}

static void collect_commit_status_entries(
    const wchar_t* repo_path,
    wchar_t* status_output,
    BOOL show_whole_project,
    const wchar_t* scope_prefix,
    const wchar_t* search_filter,
    CommitStatusEntry** entries_out,
    size_t* entry_count_out) {
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;
    size_t entry_capacity = 0;
    wchar_t* line;
    wchar_t* context;

    if (entries_out) {
        *entries_out = NULL;
    }
    if (entry_count_out) {
        *entry_count_out = 0;
    }
    if (!entries_out || !entry_count_out || !status_output) {
        return;
    }

    context = NULL;
    line = wcstok_s(status_output, L"\r\n", &context);
    while (line) {
        if (wcslen(line) >= 4) {
            wchar_t code[3];
            wchar_t* path = line + 3;
            while (*path == L' ') {
                ++path;
            }
            if (path[0]) {
                wchar_t full_path[2048];
                wchar_t filter_path[2048];
                wchar_t* slash;

                code[0] = line[0];
                code[1] = line[1];
                code[2] = L'\0';
                if (!unquote_git_status_path(path, full_path, ARRAYSIZE(full_path))) {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
                normalize_commit_pathspec(full_path, ARRAYSIZE(full_path));
                StringCchCopyW(filter_path, ARRAYSIZE(filter_path), full_path);
                slash = filter_path;
                while (*slash) {
                    if (*slash == L'\\') {
                        *slash = L'/';
                    }
                    ++slash;
                }
                if (!show_whole_project && scope_prefix && scope_prefix[0]
                    && _wcsnicmp(filter_path, scope_prefix, wcslen(scope_prefix)) != 0) {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
                if (search_filter && search_filter[0] && !contains_case_insensitive(filter_path, search_filter)) {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }

                if (entry_count == entry_capacity) {
                    size_t next_capacity = entry_capacity ? entry_capacity * 2 : 64;
                    CommitStatusEntry* next_entries = (CommitStatusEntry*)realloc(entries, next_capacity * sizeof(CommitStatusEntry));
                    if (!next_entries) {
                        break;
                    }
                    entries = next_entries;
                    entry_capacity = next_capacity;
                }
                ZeroMemory(&entries[entry_count], sizeof(entries[entry_count]));
                StringCchCopyW(entries[entry_count].code, ARRAYSIZE(entries[entry_count].code), code);
                StringCchCopyW(entries[entry_count].path, ARRAYSIZE(entries[entry_count].path), full_path);
                entries[entry_count].added_lines = 0;
                entries[entry_count].removed_lines = 0;
                entries[entry_count].binary = FALSE;
                ++entry_count;
            }
        }
        line = wcstok_s(NULL, L"\r\n", &context);
    }

    if (entry_count > 1) {
        qsort(entries, entry_count, sizeof(CommitStatusEntry), commit_status_entry_compare_qsort);
    }

#ifdef GITPRIME_BASELINE_DIFFSTATS
    collect_commit_diff_stats_per_file(repo_path, entries, entry_count);
#else
    collect_commit_diff_stats(repo_path, entries, entry_count);
#endif

    *entries_out = entries;
    *entry_count_out = entry_count;
}

