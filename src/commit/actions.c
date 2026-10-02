static void open_selected_commit_file_diff(CommitWindowState* state, int index) {
    wchar_t path[MAX_PATH];
    wchar_t status_text[64];
    const wchar_t* item_path;

    if (!state || index < 0) {
        return;
    }

    path[0] = L'\0';
    item_path = commit_item_path_param(state, index);
    if (item_path) {
        StringCchCopyW(path, ARRAYSIZE(path), item_path);
    }
    if (!path[0] || wcscmp(path, L"No changes") == 0 || wcscmp(path, L"Unable to load git status.") == 0) {
        return;
    }

    if (state->read_only_history) {
        if (!shell_open_commit_worktree_diff(state->hwnd, state->repo_path, state->history_commit_hash, path)) {
            show_error_message(state->hwnd, L"Compare", L"Unable to compare the selected file with the working tree.");
        }
        return;
    }

    /* Every working-tree change compares the HEAD copy against the file on disk
       in gitPrime's own viewer, including added, deleted and picture entries. */
    (void)status_text;
    if (!shell_open_commit_worktree_diff(state->hwnd, state->repo_path, L"HEAD", path)) {
        show_error_message(state->hwnd, L"Diff", L"Unable to open the file diff.");
    }
}

static BOOL get_commit_list_item_path(CommitWindowState* state, int index, wchar_t* path, size_t path_count) {
    const wchar_t* item_path;
    if (!state || !state->file_list || !path || path_count == 0 || index < 0) {
        return FALSE;
    }

    path[0] = L'\0';
    item_path = commit_item_path_param(state, index);
    if (item_path) {
        StringCchCopyW(path, path_count, item_path);
    }
    if (!path[0] || wcscmp(path, L"No changes") == 0 || wcscmp(path, L"Unable to load git status.") == 0) {
        return FALSE;
    }

    normalize_commit_pathspec(path, path_count);
    return path[0] != L'\0';
}

static BOOL resolve_commit_item_absolute_path(CommitWindowState* state, const wchar_t* relative_path, wchar_t* absolute_path, size_t absolute_path_count) {
    wchar_t path_copy[2048];
    wchar_t* cursor;

    if (!state || !relative_path || !relative_path[0] || !absolute_path || absolute_path_count == 0) {
        return FALSE;
    }

    StringCchCopyW(path_copy, ARRAYSIZE(path_copy), relative_path);
    for (cursor = path_copy; *cursor; ++cursor) {
        if (*cursor == L'/') {
            *cursor = L'\\';
        }
    }

    return PathCombineW(absolute_path, state->repo_path, path_copy) != NULL;
}

static BOOL resolve_existing_commit_folder(CommitWindowState* state, const wchar_t* relative_path, BOOL relative_path_is_folder, wchar_t* folder, size_t folder_count) {
    wchar_t absolute_path[MAX_PATH];

    if (!state || !relative_path || !relative_path[0] || !folder || folder_count == 0) {
        return FALSE;
    }
    if (!resolve_commit_item_absolute_path(state, relative_path, absolute_path, ARRAYSIZE(absolute_path))) {
        return FALSE;
    }

    if (FAILED(StringCchCopyW(folder, folder_count, absolute_path))) {
        return FALSE;
    }
    if (!relative_path_is_folder && !PathIsDirectoryW(folder)) {
        PathRemoveFileSpecW(folder);
    }

    while (folder[0] && !PathIsDirectoryW(folder)) {
        if (_wcsicmp(folder, state->repo_path) == 0 || !PathRemoveFileSpecW(folder)) {
            break;
        }
    }

    if (!folder[0] || !PathIsDirectoryW(folder)) {
        return StringCchCopyW(folder, folder_count, state->repo_path) == S_OK && PathIsDirectoryW(folder);
    }

    return TRUE;
}

static void open_commit_item_folder(CommitWindowState* state, int index) {
    wchar_t path[2048];
    wchar_t folder[MAX_PATH];
    const wchar_t* folder_path;

    if (!state || index < 0) {
        return;
    }

    folder_path = commit_item_folder_path_param(state, index);
    if (folder_path && folder_path[0]) {
        if (!resolve_existing_commit_folder(state, folder_path, TRUE, folder, ARRAYSIZE(folder))) {
            show_error_message(state->hwnd, APP_TITLE, L"Unable to resolve folder location.");
            return;
        }
    } else {
        if (!get_commit_list_item_path(state, index, path, ARRAYSIZE(path))) {
            return;
        }
        if (!resolve_existing_commit_folder(state, path, FALSE, folder, ARRAYSIZE(folder))) {
            show_error_message(state->hwnd, APP_TITLE, L"Unable to resolve file location.");
            return;
        }
    }

    if ((INT_PTR)ShellExecuteW(state->hwnd, L"open", folder, NULL, NULL, SW_SHOWNORMAL) <= 32) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to open file folder.");
    }
}

typedef struct {
    wchar_t** paths;
    size_t count;
    size_t capacity;
} RevertNewPathList;

static void revert_new_path_list_free(RevertNewPathList* list) {
    size_t i;

    if (!list) {
        return;
    }
    for (i = 0; i < list->count; ++i) {
        free(list->paths[i]);
    }
    free(list->paths);
    list->paths = NULL;
    list->count = 0;
    list->capacity = 0;
}

static BOOL revert_new_path_list_append(RevertNewPathList* list, const wchar_t* path) {
    wchar_t** grown;
    wchar_t* copy;
    size_t new_capacity;

    if (!list || !path || !path[0]) {
        return FALSE;
    }

    if (list->count == list->capacity) {
        new_capacity = list->capacity ? list->capacity * 2 : 16;
        grown = (wchar_t**)realloc(list->paths, new_capacity * sizeof(wchar_t*));
        if (!grown) {
            return FALSE;
        }
        list->paths = grown;
        list->capacity = new_capacity;
    }

    copy = duplicate_commit_path(path);
    if (!copy) {
        return FALSE;
    }

    list->paths[list->count++] = copy;
    return TRUE;
}

static BOOL delete_worktree_path(const wchar_t* path) {
    WIN32_FIND_DATAW find_data;
    DWORD attributes;
    HANDLE find;
    wchar_t pattern[4096];

    if (!path || !path[0]) {
        return TRUE;
    }

    attributes = GetFileAttributesW(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        return TRUE;
    }

    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        if ((attributes & FILE_ATTRIBUTE_READONLY) != 0) {
            SetFileAttributesW(path, attributes & ~(DWORD)FILE_ATTRIBUTE_READONLY);
        }
        if (DeleteFileW(path)) {
            return TRUE;
        }
        return GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES;
    }

    if (FAILED(StringCchPrintfW(pattern, ARRAYSIZE(pattern), L"%s\\*", path))) {
        return FALSE;
    }

    find = FindFirstFileW(pattern, &find_data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            wchar_t child[4096];

            if (wcscmp(find_data.cFileName, L".") == 0 || wcscmp(find_data.cFileName, L"..") == 0) {
                continue;
            }
            if (FAILED(StringCchPrintfW(child, ARRAYSIZE(child), L"%s\\%s", path, find_data.cFileName))
                || !delete_worktree_path(child)) {
                FindClose(find);
                return FALSE;
            }
        } while (FindNextFileW(find, &find_data));
        FindClose(find);
    }

    if (RemoveDirectoryW(path)) {
        return TRUE;
    }
    return GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES;
}

static void prune_empty_commit_folders(const wchar_t* repo_path, const wchar_t* absolute_path) {
    wchar_t folder[4096];
    wchar_t* separator;
    size_t repo_length;

    if (!repo_path || !repo_path[0] || !absolute_path || !absolute_path[0]) {
        return;
    }
    if (FAILED(StringCchCopyW(folder, ARRAYSIZE(folder), absolute_path))) {
        return;
    }

    repo_length = wcslen(repo_path);
    separator = wcsrchr(folder, L'\\');
    if (!separator) {
        return;
    }
    *separator = L'\0';

    while (folder[0]
        && _wcsicmp(folder, repo_path) != 0
        && _wcsnicmp(folder, repo_path, repo_length) == 0
        && folder[repo_length] == L'\\') {
        if (!RemoveDirectoryW(folder)) {
            return;
        }
        separator = wcsrchr(folder, L'\\');
        if (!separator) {
            return;
        }
        *separator = L'\0';
    }
}

/* New files are not part of HEAD, so git restore cannot touch them. Unstage any
   staged copy first, then delete the worktree file the caller approved. */
static BOOL unstage_reverted_new_files(CommitWindowState* state, const RevertNewPathList* list) {
    wchar_t pathspec_file[MAX_PATH];
    wchar_t quoted_pathspec_file[MAX_PATH * 2];
    wchar_t args[4096];
    wchar_t* output = NULL;
    DWORD exit_code = 1;
    FILE* pathspec;
    size_t i;
    BOOL ok;

    if (!state || !list || list->count == 0) {
        return TRUE;
    }
    if (!make_temp_file_path(L"gpr", pathspec_file, ARRAYSIZE(pathspec_file))) {
        return FALSE;
    }

    pathspec = _wfopen(pathspec_file, L"wb");
    if (!pathspec) {
        DeleteFileW(pathspec_file);
        return FALSE;
    }

    for (i = 0; i < list->count; ++i) {
        wchar_t literal[2200];

        if (FAILED(StringCchPrintfW(literal, ARRAYSIZE(literal), L":(literal)%s", list->paths[i]))
            || !write_utf8_pathspec(pathspec, literal)) {
            break;
        }
    }
    fclose(pathspec);

    if (i < list->count
        || !quote_argument(pathspec_file, quoted_pathspec_file, ARRAYSIZE(quoted_pathspec_file))
        || FAILED(StringCchPrintfW(
            args,
            ARRAYSIZE(args),
            L"rm -f -q --ignore-unmatch --cached --pathspec-from-file=%s --pathspec-file-nul",
            quoted_pathspec_file))) {
        DeleteFileW(pathspec_file);
        return FALSE;
    }

    ok = run_git_capture(state->repo_path, args, &output, &exit_code) && exit_code == 0;
    free(output);
    DeleteFileW(pathspec_file);
    return ok;
}

static void delete_reverted_new_files(CommitWindowState* state, const RevertNewPathList* list) {
    size_t i;
    BOOL ok = TRUE;

    if (!state || !list || list->count == 0) {
        return;
    }

    if (!unstage_reverted_new_files(state, list)) {
        ok = FALSE;
    }

    for (i = 0; i < list->count; ++i) {
        wchar_t absolute_path[4096];

        if (!resolve_commit_item_absolute_path(state, list->paths[i], absolute_path, ARRAYSIZE(absolute_path))) {
            ok = FALSE;
            continue;
        }
        if (!delete_worktree_path(absolute_path)) {
            ok = FALSE;
        }
        prune_empty_commit_folders(state->repo_path, absolute_path);
    }

    if (!ok) {
        show_error_message(state->hwnd, L"Revert Failed", L"Unable to delete some of the selected new files.");
    }
}

static BOOL revert_commit_item(CommitWindowState* state, int index, RevertNewPathList* new_files) {
    wchar_t path[2048];
    wchar_t quoted_path[4096];
    wchar_t args[4608];
    wchar_t status_text[64];
    wchar_t* output;
    DWORD exit_code;

    if (!get_commit_list_item_path(state, index, path, ARRAYSIZE(path))) {
        return TRUE;
    }

    status_text[0] = L'\0';
    commit_list_get_text(state, index, 2, status_text, ARRAYSIZE(status_text));
    if (_wcsicmp(status_text, L"ADD") == 0) {
        if (new_files && !revert_new_path_list_append(new_files, path)) {
            show_error_message(state->hwnd, L"Revert Failed", L"Unable to track the selected new files for deletion.");
            return FALSE;
        }
        return TRUE;
    }

    if (!quote_argument(path, quoted_path, ARRAYSIZE(quoted_path))) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to prepare a file path for revert.");
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"restore --staged --worktree -- %s", quoted_path))) {
        show_error_message(state->hwnd, APP_TITLE, L"Revert command was too long.");
        return FALSE;
    }

    output = NULL;
    if (!run_git_capture(state->repo_path, args, &output, &exit_code) || exit_code != 0) {
        show_error_message(state->hwnd, L"Revert Failed", output ? output : L"Unable to revert selected file.");
        free(output);
        return FALSE;
    }
    free(output);
    return TRUE;
}

static void revert_selected_commit_items(CommitWindowState* state) {
    RevertNewPathList new_files;
    int index;

    if (!state || !state->file_list) {
        return;
    }

    ZeroMemory(&new_files, sizeof(new_files));

    index = commit_list_next_selected(state, -1);
    if (index < 0) {
        return;
    }

    while (index >= 0) {
        if (!revert_commit_item(state, index, &new_files)) {
            revert_new_path_list_free(&new_files);
            return;
        }
        index = commit_list_next_selected(state, index);
    }

    if (new_files.count > 0
        && MessageBoxW(
            state->hwnd,
            L"Are you sure you want to delete these new files?",
            APP_TITLE,
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
        delete_reverted_new_files(state, &new_files);
    }
    revert_new_path_list_free(&new_files);

    refresh_commit_status(state);
}

static void toggle_selected_commit_checkboxes(CommitWindowState* state) {
    int selected;
    BOOL any_checked;
    int index;

    if (!state || !state->file_list) {
        return;
    }

    selected = commit_list_next_selected(state, -1);
    if (selected < 0) {
        return;
    }

    any_checked = FALSE;
    index = selected;
    while (index >= 0) {
        const wchar_t* path = commit_item_path_param(state, index);
        const wchar_t* folder = commit_item_folder_path_param(state, index);
        if ((path || folder) && commit_list_get_check(state, index)) {
            any_checked = TRUE;
            break;
        }
        index = commit_list_next_selected(state, index);
    }

    index = selected;
    while (index >= 0) {
        const wchar_t* path = commit_item_path_param(state, index);
        const wchar_t* folder = commit_item_folder_path_param(state, index);
        if (path || folder) {
            BOOL next_checked = any_checked ? FALSE : TRUE;
            commit_list_set_check(state, index, next_checked);
            if (folder && folder[0]) {
                set_folder_children_check_state(state, folder, next_checked);
            }
        }
        index = commit_list_next_selected(state, index);
    }
    update_commit_submit_enabled(state);
}

static BOOL copy_text_to_clipboard(HWND owner, const wchar_t* text) {
    size_t bytes;
    HGLOBAL handle;
    wchar_t* clipboard_text;

    if (!text) {
        return FALSE;
    }

    bytes = (wcslen(text) + 1) * sizeof(wchar_t);
    handle = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!handle) {
        return FALSE;
    }

    clipboard_text = (wchar_t*)GlobalLock(handle);
    if (!clipboard_text) {
        GlobalFree(handle);
        return FALSE;
    }
    memcpy(clipboard_text, text, bytes);
    GlobalUnlock(handle);

    if (!OpenClipboard(owner)) {
        GlobalFree(handle);
        return FALSE;
    }

    EmptyClipboard();
    if (!SetClipboardData(CF_UNICODETEXT, handle)) {
        CloseClipboard();
        GlobalFree(handle);
        return FALSE;
    }

    CloseClipboard();
    return TRUE;
}
