static void append_commit_timing_log(const wchar_t* label) {
    wchar_t temp_path[MAX_PATH];
    wchar_t log_path[MAX_PATH];
    wchar_t enabled[8];
    FILE* file;

    if (!label || !label[0]) {
        return;
    }
    if (GetEnvironmentVariableW(L"GITPRIME_TIMING_LOG", enabled, ARRAYSIZE(enabled)) == 0) {
        return;
    }
    if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path)) {
        return;
    }
    if (FAILED(StringCchPrintfW(log_path, ARRAYSIZE(log_path), L"%sgitPrime_commit_timing.log", temp_path))) {
        return;
    }

    file = _wfopen(log_path, L"a, ccs=UTF-8");
    if (!file) {
        return;
    }
    fwprintf(file, L"%lu\t%s\n", (unsigned long)GetTickCount(), label);
    fclose(file);
}

static BOOL create_normal_commit_with_plumbing(CommitWindowState* state, const wchar_t* body_file, wchar_t** output_out) {
    wchar_t quoted_body_file[MAX_PATH * 2];
    wchar_t args[4096];
    wchar_t* tree_output = NULL;
    wchar_t* parent_output = NULL;
    wchar_t* commit_output = NULL;
    wchar_t* update_output = NULL;
    DWORD tree_exit = 1;
    DWORD parent_exit = 1;
    DWORD commit_exit = 1;
    DWORD update_exit = 1;
    BOOL has_parent;

    if (output_out) {
        *output_out = NULL;
    }
    if (!state || !body_file || !body_file[0]) {
        return FALSE;
    }
    if (!quote_argument(body_file, quoted_body_file, ARRAYSIZE(quoted_body_file))) {
        return FALSE;
    }

    append_commit_timing_log(L"write-tree begin");
    if (!run_git_capture(state->repo_path, L"-c core.compression=0 write-tree", &tree_output, &tree_exit) || tree_exit != 0 || !tree_output) {
        if (output_out) {
            *output_out = tree_output;
        } else {
            free(tree_output);
        }
        return FALSE;
    }
    append_commit_timing_log(L"write-tree end");
    trim_git_output_line(tree_output);
    if (!tree_output[0]) {
        free(tree_output);
        return FALSE;
    }

    append_commit_timing_log(L"rev-parse HEAD begin");
    has_parent = run_git_capture(state->repo_path, L"rev-parse --verify HEAD", &parent_output, &parent_exit)
        && parent_exit == 0
        && parent_output;
    append_commit_timing_log(L"rev-parse HEAD end");
    if (has_parent) {
        trim_git_output_line(parent_output);
        has_parent = parent_output[0] != L'\0';
    }

    if (has_parent) {
            if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"-c core.compression=0 commit-tree %s -p %s -F %s", tree_output, parent_output, quoted_body_file))) {
            free(tree_output);
            free(parent_output);
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"-c core.compression=0 commit-tree %s -F %s", tree_output, quoted_body_file))) {
            free(tree_output);
            free(parent_output);
            return FALSE;
        }
    }

    append_commit_timing_log(L"commit-tree begin");
    if (!run_git_capture(state->repo_path, args, &commit_output, &commit_exit) || commit_exit != 0 || !commit_output) {
        if (output_out) {
            *output_out = commit_output;
        } else {
            free(commit_output);
        }
        free(tree_output);
        free(parent_output);
        return FALSE;
    }
    append_commit_timing_log(L"commit-tree end");
    trim_git_output_line(commit_output);
    if (!commit_output[0]) {
        free(tree_output);
        free(parent_output);
        free(commit_output);
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"update-ref HEAD %s", commit_output))) {
        free(tree_output);
        free(parent_output);
        free(commit_output);
        return FALSE;
    }

    append_commit_timing_log(L"update-ref begin");
    if (!run_git_capture(state->repo_path, args, &update_output, &update_exit) || update_exit != 0) {
        if (output_out) {
            *output_out = update_output;
        } else {
            free(update_output);
        }
        free(tree_output);
        free(parent_output);
        free(commit_output);
        return FALSE;
    }
    append_commit_timing_log(L"update-ref end");

    free(tree_output);
    free(parent_output);
    free(commit_output);
    free(update_output);
    return TRUE;
}

static BOOL commit_should_show_progress(CommitWindowState* state) {
    const int file_threshold = 1000;
    const ULONGLONG size_threshold = 100ULL * 1024ULL * 1024ULL;
    int row_count;
    int i;
    int checked_files = 0;
    ULONGLONG total_size = 0;

    if (!state) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        const wchar_t* path;
        ULONGLONG size = 0;
        CommitListRow* row = commit_list_row_at(state, i);
        if (!row || !row->checked || row->is_folder_row) {
            continue;
        }
        path = commit_item_path_param(state, i);
        if (!path || !path[0]) {
            continue;
        }
        ++checked_files;
        if (checked_files > file_threshold) {
            return TRUE;
        }
        if (get_file_size_from_worktree(state->repo_path, path, &size)) {
            total_size += size;
            if (total_size > size_threshold) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

static void perform_commit(CommitWindowState* state) {
    HWND message_edit;
    int length;
    int copied;
    wchar_t* message;
    wchar_t subject[512];
    wchar_t body_file[MAX_PATH];
    wchar_t args[4096];
    wchar_t* output;
    DWORD exit_code;
    FILE* temp;
    wchar_t temp_path[MAX_PATH];
    wchar_t* newline;
    int selected_count;
    BOOL amend;
    BOOL whole_project_all_checked;

    if (!commit_list_has_changes(state) && !commit_window_is_amend_checked(state)) {
        return;
    }

    message_edit = state->edit;
    if (!message_edit || !IsWindow(message_edit)) {
        message_edit = GetDlgItem(state->hwnd, IDC_COMMIT_MESSAGE);
    }
    if (!message_edit || !IsWindow(message_edit)) {
        show_error_message(state->hwnd, APP_TITLE, L"Commit message field is unavailable.");
        return;
    }
    state->edit = message_edit;

    length = GetWindowTextLengthW(message_edit);
    if (length < 0) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to read the commit message.");
        return;
    }

    message = (wchar_t*)calloc((size_t)length + 2, sizeof(wchar_t));
    if (!message) {
        show_error_message(state->hwnd, APP_TITLE, L"Out of memory.");
        return;
    }

    copied = GetWindowTextW(message_edit, message, length + 2);
    if (copied <= 0) {
        free(message);
        show_error_message(state->hwnd, L"Commit", L"Enter a commit message first.");
        return;
    }

    newline = wcspbrk(message, L"\r\n");
    if (newline) {
        StringCchCopyNW(subject, ARRAYSIZE(subject), message, newline - message);
    } else {
        StringCchCopyW(subject, ARRAYSIZE(subject), message);
    }

    if (!subject[0]) {
        free(message);
        show_error_message(state->hwnd, L"Commit", L"The first line must contain a commit subject.");
        return;
    }

    amend = commit_window_is_amend_checked(state);
    whole_project_all_checked = commit_whole_project_all_checked(state, NULL);
    state->progress_visible_for_operation = commit_should_show_progress(state);
    set_commit_operation_active(state, TRUE);
    show_commit_progress(state, L"Preparing commit...", 5);
    if (!whole_project_all_checked) {
        update_commit_progress(state, L"Clearing previous staged files...", 12);
        if (!clear_staged_changes(state)) {
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            return;
        }
    }
    selected_count = 0;
    update_commit_progress(state, whole_project_all_checked ? L"Indexing project files..." : L"Indexing selected files...", 55);
    if (!stage_checked_files(state, &selected_count)) {
        close_commit_progress(state);
        set_commit_operation_active(state, FALSE);
        free(message);
        return;
    }

    update_commit_progress(state, L"Writing commit message...", 65);
    GetTempPathW(ARRAYSIZE(temp_path), temp_path);
    GetTempFileNameW(temp_path, L"clg", 0, body_file);

    temp = _wfopen(body_file, L"wb");
    if (!temp) {
        close_commit_progress(state);
        set_commit_operation_active(state, FALSE);
        free(message);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to create a temporary commit message file.");
        return;
    }

    {
        int utf8_length = WideCharToMultiByte(CP_UTF8, 0, message, -1, NULL, 0, NULL, NULL);
        char* utf8_message;

        if (utf8_length <= 0) {
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to encode commit message.");
            return;
        }

        utf8_message = (char*)malloc((size_t)utf8_length);
        if (!utf8_message) {
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Out of memory.");
            return;
        }

        if (WideCharToMultiByte(CP_UTF8, 0, message, -1, utf8_message, utf8_length, NULL, NULL) <= 0) {
            free(utf8_message);
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to encode commit message.");
            return;
        }

        if (fwrite(utf8_message, 1, (size_t)(utf8_length - 1), temp) != (size_t)(utf8_length - 1)) {
            free(utf8_message);
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to write the temporary commit message file.");
            return;
        }

        free(utf8_message);
    }
    fclose(temp);
    free(message);

    output = NULL;
    update_commit_progress(state, L"Creating commit...", 95);
    if (amend) {
        StringCchPrintfW(args, ARRAYSIZE(args), L"commit --quiet --amend -F \"%s\"", body_file);
        if (!run_git_capture(state->repo_path, args, &output, &exit_code)) {
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to launch git commit.");
            return;
        }

        DeleteFileW(body_file);
        if (exit_code != 0) {
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            show_error_message(state->hwnd, L"Commit Failed", output ? output : L"git commit failed.");
            free(output);
            return;
        }
    } else {
        if (!create_normal_commit_with_plumbing(state, body_file, &output)) {
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            show_error_message(state->hwnd, L"Commit Failed", output ? output : L"git commit failed.");
            free(output);
            return;
        }
        DeleteFileW(body_file);
    }

    free(output);
    update_commit_progress(state, L"Done.", 100);
    set_commit_progress_target(state, 100);
    close_commit_progress(state);
    state->progress_visible_for_operation = FALSE;
    DestroyWindow(state->hwnd);
}

