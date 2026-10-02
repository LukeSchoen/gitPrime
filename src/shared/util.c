static BOOL commit_list_has_changes(CommitWindowState* state) {
    int row_count;
    int i;

    if (!state) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        const wchar_t* path = commit_item_path_param(state, i);
        const wchar_t* folder = commit_item_folder_path_param(state, i);
        if ((path && path[0]) || (folder && folder[0])) {
            return TRUE;
        }
    }

    return FALSE;
}

static BOOL commit_window_is_amend_checked(CommitWindowState* state) {
    HWND amend;
    if (!state || !state->hwnd) {
        return FALSE;
    }
    amend = GetDlgItem(state->hwnd, IDC_COMMIT_AMEND_ON);
    return amend && (SendMessageW(amend, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

static BOOL contains_case_insensitive(const wchar_t* haystack, const wchar_t* needle) {
    size_t hay_len;
    size_t needle_len;
    size_t i;
    size_t j;

    if (!needle || !needle[0]) {
        return TRUE;
    }
    if (!haystack || !haystack[0]) {
        return FALSE;
    }

    hay_len = wcslen(haystack);
    needle_len = wcslen(needle);
    if (needle_len > hay_len) {
        return FALSE;
    }

    for (i = 0; i + needle_len <= hay_len; ++i) {
        BOOL matches = TRUE;
        for (j = 0; j < needle_len; ++j) {
            if (towlower(haystack[i + j]) != towlower(needle[j])) {
                matches = FALSE;
                break;
            }
        }
        if (matches) {
            return TRUE;
        }
    }

    return FALSE;
}

static void update_commit_submit_enabled(CommitWindowState* state) {
    HWND submit;
    if (!state || !state->hwnd) {
        return;
    }
    submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
    if (!submit) {
        return;
    }
    EnableWindow(submit, commit_list_has_changes(state) || commit_window_is_amend_checked(state));
}

static void normalize_commit_pathspec(wchar_t* path, size_t path_count);
static const wchar_t* path_extension(const wchar_t* path);
static BOOL is_image_file_path(const wchar_t* path);
static BOOL run_git_redirect_files(const wchar_t* repo_path, const wchar_t* arguments, const wchar_t* stdin_file, const wchar_t* stdout_file, DWORD* exit_code);
static BOOL get_file_size_from_worktree(const wchar_t* repo_path, const wchar_t* path, ULONGLONG* size_out);
static BOOL get_blob_size_from_git(const wchar_t* repo_path, const wchar_t* revision, const wchar_t* path, ULONGLONG* size_out);
static void format_file_size_preview(ULONGLONG size_bytes, wchar_t* out, size_t out_count);
static BOOL is_size_preview_text(const wchar_t* text);
static BOOL split_size_preview_text(const wchar_t* text, wchar_t* number_part, size_t number_count, wchar_t* unit_part, size_t unit_count);
static BOOL count_worktree_text_lines(const wchar_t* repo_path, const wchar_t* path, int* line_count_out);
static BOOL unquote_git_status_path(const wchar_t* input, wchar_t* output, size_t output_count);
static void set_binary_size_cells(
    const wchar_t* repo_path,
    const wchar_t* path,
    const wchar_t* code,
    wchar_t* added,
    size_t added_count,
    wchar_t* removed,
    size_t removed_count);

static wchar_t* duplicate_wide(const wchar_t* text) {
    size_t length;
    wchar_t* copy;

    if (!text) {
        return NULL;
    }

    length = wcslen(text);
    copy = (wchar_t*)calloc(length + 1, sizeof(wchar_t));
    if (!copy) {
        return NULL;
    }

    wcscpy(copy, text);
    return copy;
}

static void show_error_message(HWND owner, const wchar_t* title, const wchar_t* message) {
    MessageBoxW(owner, message, title, MB_OK | MB_ICONERROR);
}

static void ensure_ui_font(void) {
    HDC screen_dc;
    int dpi;
    int height;
    int small_height;

    if (g_ui_font && g_ui_bold_font && g_ui_small_font) {
        return;
    }

    screen_dc = GetDC(NULL);
    dpi = screen_dc ? GetDeviceCaps(screen_dc, LOGPIXELSY) : 96;
    if (screen_dc) {
        ReleaseDC(NULL, screen_dc);
    }

    /* 13pt is about 17px at 96 DPI: compact without sacrificing scanability. */
    height = -MulDiv(13, dpi, 72);
    small_height = -MulDiv(12, dpi, 72);
    if (!g_ui_font) {
        g_ui_font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
    if (!g_ui_bold_font) {
        g_ui_bold_font = CreateFontW(height, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
    if (!g_ui_small_font) {
        g_ui_small_font = CreateFontW(small_height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
}

static void draw_commit_filter_edit_border(HWND hwnd);

/* Shared interaction treatment for native buttons, toggles and text inputs. */
