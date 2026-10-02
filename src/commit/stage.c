static void schedule_commit_status_refresh(CommitWindowState* state) {
    if (!state || !state->hwnd) {
        return;
    }
    SetTimer(state->hwnd, IDT_COMMIT_STATUS_REFRESH, 16, NULL);
}

static void normalize_commit_pathspec(wchar_t* path, size_t path_count) {
    wchar_t* rename_marker;
    wchar_t* candidate;

    if (!path || !path[0]) {
        return;
    }

    rename_marker = wcsstr(path, L" -> ");
    if (!rename_marker) {
        return;
    }

    candidate = rename_marker + 4;
    while (*candidate == L' ') {
        ++candidate;
    }

    if (*candidate) {
        StringCchCopyW(path, path_count, candidate);
    }
}

static BOOL write_utf8_pathspec(FILE* file, const wchar_t* path) {
    int utf8_length;
    char* utf8_path;
    BOOL ok;

    if (!file || !path || !path[0]) {
        return FALSE;
    }

    utf8_length = WideCharToMultiByte(CP_UTF8, 0, path, -1, NULL, 0, NULL, NULL);
    if (utf8_length <= 1) {
        return FALSE;
    }

    utf8_path = (char*)malloc((size_t)utf8_length);
    if (!utf8_path) {
        return FALSE;
    }

    ok = WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8_path, utf8_length, NULL, NULL) > 0
        && fwrite(utf8_path, 1, (size_t)utf8_length, file) == (size_t)utf8_length;
    free(utf8_path);
    return ok;
}

static BOOL repo_has_gitattributes(CommitWindowState* state) {
    wchar_t attributes_path[MAX_PATH];

    if (!state || !state->repo_path[0]) {
        return TRUE;
    }
    if (FAILED(StringCchPrintfW(attributes_path, ARRAYSIZE(attributes_path), L"%s\\.gitattributes", state->repo_path))) {
        return TRUE;
    }
    return GetFileAttributesW(attributes_path) != INVALID_FILE_ATTRIBUTES;
}

static void fast_stage_path_list_free(FastStagePathList* list) {
    size_t i;

    if (!list) {
        return;
    }
    for (i = 0; i < list->path_count; ++i) {
        free(list->paths ? list->paths[i] : NULL);
        free(list->hashes ? list->hashes[i] : NULL);
    }
    free(list->paths);
    free(list->hashes);
    ZeroMemory(list, sizeof(*list));
}

static BOOL fast_stage_path_list_append(FastStagePathList* list, const char* path, size_t path_len) {
    char* copy;
    char** next_paths;
    char** next_hashes;
    size_t next_capacity;

    if (!list || !path || path_len == 0) {
        return TRUE;
    }
    if (list->path_count == list->path_capacity) {
        next_capacity = list->path_capacity == 0 ? 1024 : list->path_capacity * 2;
        next_paths = (char**)realloc(list->paths, next_capacity * sizeof(char*));
        if (!next_paths) {
            return FALSE;
        }
        list->paths = next_paths;
        next_hashes = (char**)realloc(list->hashes, next_capacity * sizeof(char*));
        if (!next_hashes) {
            return FALSE;
        }
        list->hashes = next_hashes;
        while (list->path_capacity < next_capacity) {
            list->paths[list->path_capacity] = NULL;
            list->hashes[list->path_capacity] = NULL;
            ++list->path_capacity;
        }
    }

    copy = (char*)malloc(path_len + 1);
    if (!copy) {
        return FALSE;
    }
    memcpy(copy, path, path_len);
    copy[path_len] = '\0';
    list->paths[list->path_count] = copy;
    list->hashes[list->path_count] = NULL;
    ++list->path_count;
    return TRUE;
}

static BOOL read_file_bytes(const wchar_t* path, char** bytes_out, size_t* size_out) {
    HANDLE file;
    LARGE_INTEGER size;
    char* bytes;
    DWORD read_total = 0;
    DWORD read_now;

    if (bytes_out) {
        *bytes_out = NULL;
    }
    if (size_out) {
        *size_out = 0;
    }
    if (!path || !bytes_out || !size_out) {
        return FALSE;
    }

    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 || size.QuadPart > 0x7fffffff) {
        CloseHandle(file);
        return FALSE;
    }

    bytes = (char*)malloc((size_t)size.QuadPart + 1);
    if (!bytes) {
        CloseHandle(file);
        return FALSE;
    }

    while (read_total < (DWORD)size.QuadPart) {
        if (!ReadFile(file, bytes + read_total, (DWORD)size.QuadPart - read_total, &read_now, NULL) || read_now == 0) {
            free(bytes);
            CloseHandle(file);
            return FALSE;
        }
        read_total += read_now;
    }
    CloseHandle(file);
    bytes[read_total] = '\0';
    *bytes_out = bytes;
    *size_out = read_total;
    return TRUE;
}

static BOOL make_temp_file_path(const wchar_t* prefix, wchar_t* path, size_t path_count) {
    wchar_t temp_path[MAX_PATH];

    if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path)) {
        return FALSE;
    }
    return GetTempFileNameW(temp_path, prefix, 0, path) != 0 && path_count > 0;
}

static BOOL run_git_redirect_files(const wchar_t* repo_path, const wchar_t* arguments, const wchar_t* stdin_file, const wchar_t* stdout_file, DWORD* exit_code) {
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    SECURITY_ATTRIBUTES security;
    HANDLE input = NULL;
    HANDLE output = NULL;
    HANDLE error_output = NULL;
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];
    wchar_t* mutable_command;
    BOOL ok;

    if (exit_code) {
        *exit_code = 1;
    }
    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git)) || !quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
        return FALSE;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    input = stdin_file
        ? CreateFileW(stdin_file, GENERIC_READ, FILE_SHARE_READ, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)
        : CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    output = stdout_file
        ? CreateFileW(stdout_file, GENERIC_WRITE, FILE_SHARE_READ, &security, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL)
        : CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    error_output = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (input == INVALID_HANDLE_VALUE || output == INVALID_HANDLE_VALUE || error_output == INVALID_HANDLE_VALUE) {
        if (input && input != INVALID_HANDLE_VALUE) CloseHandle(input);
        if (output && output != INVALID_HANDLE_VALUE) CloseHandle(output);
        if (error_output && error_output != INVALID_HANDLE_VALUE) CloseHandle(error_output);
        return FALSE;
    }

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    startup_info.hStdInput = input;
    startup_info.hStdOutput = output;
    startup_info.hStdError = error_output;

    mutable_command = duplicate_wide(command);
    if (!mutable_command) {
        CloseHandle(input);
        CloseHandle(output);
        CloseHandle(error_output);
        return FALSE;
    }
    ZeroMemory(&process_info, sizeof(process_info));
    ++g_git_process_count;
    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    CloseHandle(input);
    CloseHandle(output);
    CloseHandle(error_output);
    if (!ok) {
        return FALSE;
    }

    while (WaitForSingleObject(process_info.hProcess, 20) == WAIT_TIMEOUT) {
        pump_ui_messages();
    }
    pump_ui_messages();
    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return TRUE;
}

static DWORD WINAPI fast_stage_worker_proc(LPVOID param) {
    FastStageWorker* worker = (FastStageWorker*)param;

    if (!worker) {
        return 1;
    }
    if (!run_git_redirect_files(
        worker->repo_path,
        L"-c core.compression=0 hash-object -w --no-filters --stdin-paths",
        worker->input_file,
        worker->output_file,
        &worker->exit_code)) {
        worker->exit_code = 1;
    }
    return worker->exit_code;
}

static BOOL load_untracked_paths_for_fast_stage(CommitWindowState* state, FastStagePathList* paths) {
    wchar_t list_file[MAX_PATH];
    char* bytes = NULL;
    size_t size = 0;
    size_t start = 0;
    size_t i;
    DWORD exit_code;

    if (!make_temp_file_path(L"gpl", list_file, ARRAYSIZE(list_file))) {
        return FALSE;
    }
    append_commit_timing_log(L"fast stage ls-files begin");
    if (!run_git_redirect_files(state->repo_path, L"ls-files -o -z --exclude-standard", NULL, list_file, &exit_code) || exit_code != 0) {
        DeleteFileW(list_file);
        return FALSE;
    }
    append_commit_timing_log(L"fast stage ls-files end");
    if (!read_file_bytes(list_file, &bytes, &size)) {
        DeleteFileW(list_file);
        return FALSE;
    }
    DeleteFileW(list_file);

    for (i = 0; i <= size; ++i) {
        if (i == size || bytes[i] == '\0') {
            if (!fast_stage_path_list_append(paths, bytes + start, i - start)) {
                free(bytes);
                return FALSE;
            }
            start = i + 1;
        }
    }
    free(bytes);
    return TRUE;
}

static BOOL read_worker_hashes(FastStagePathList* paths, size_t worker_index, size_t worker_count, const wchar_t* output_file) {
    char* bytes = NULL;
    char* line;
    char* next;
    size_t size = 0;
    size_t path_index = worker_index;

    if (!read_file_bytes(output_file, &bytes, &size)) {
        return FALSE;
    }
    line = bytes;
    while (line && *line && path_index < paths->path_count) {
        next = strchr(line, '\n');
        if (next) {
            *next = '\0';
        }
        if (strlen(line) >= 40) {
            paths->hashes[path_index] = _strdup(line);
            if (!paths->hashes[path_index]) {
                free(bytes);
                return FALSE;
            }
        }
        path_index += worker_count;
        line = next ? next + 1 : NULL;
    }
    free(bytes);
    return TRUE;
}

static BOOL write_fast_stage_worker_input(FastStagePathList* paths, size_t worker_index, size_t worker_count, const wchar_t* input_file) {
    HANDLE file;
    size_t i;
    DWORD written;

    file = CreateFileW(input_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    for (i = worker_index; i < paths->path_count; i += worker_count) {
        size_t len = strlen(paths->paths[i]);
        if (!WriteFile(file, paths->paths[i], (DWORD)len, &written, NULL)
            || written != (DWORD)len
            || !WriteFile(file, "\n", 1, &written, NULL)
            || written != 1) {
            CloseHandle(file);
            return FALSE;
        }
    }
    CloseHandle(file);
    return TRUE;
}

static BOOL write_fast_stage_index_info(FastStagePathList* paths, const wchar_t* index_file) {
    HANDLE file;
    size_t i;
    DWORD written;

    file = CreateFileW(index_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    for (i = 0; i < paths->path_count; ++i) {
        char prefix[80];
        int prefix_len;
        size_t path_len;

        if (!paths->hashes[i] || strlen(paths->hashes[i]) < 40) {
            CloseHandle(file);
            return FALSE;
        }
        prefix_len = sprintf(prefix, "100644 %.40s\t", paths->hashes[i]);
        path_len = strlen(paths->paths[i]);
        if (!WriteFile(file, prefix, (DWORD)prefix_len, &written, NULL)
            || written != (DWORD)prefix_len
            || !WriteFile(file, paths->paths[i], (DWORD)path_len, &written, NULL)
            || written != (DWORD)path_len
            || !WriteFile(file, "\n", 1, &written, NULL)
            || written != 1) {
            CloseHandle(file);
            return FALSE;
        }
    }
    CloseHandle(file);
    return TRUE;
}

static BOOL fast_stage_initial_whole_project(CommitWindowState* state, int checked_count) {
    FastStagePathList paths;
    FastStageWorker* workers = NULL;
    HANDLE* threads = NULL;
    SYSTEM_INFO system_info;
    wchar_t index_file[MAX_PATH];
    wchar_t log_line[256];
    DWORD exit_code;
    DWORD worker_count;
    DWORD i;
    BOOL ok = FALSE;

    ZeroMemory(&paths, sizeof(paths));
    if (!load_untracked_paths_for_fast_stage(state, &paths)) {
        goto cleanup;
    }
    if (paths.path_count == 0 || (int)paths.path_count != checked_count) {
        goto cleanup;
    }

    GetSystemInfo(&system_info);
    worker_count = system_info.dwNumberOfProcessors;
    if (worker_count < 2) {
        worker_count = 2;
    }
    if (worker_count > 8) {
        worker_count = 8;
    }
    if (paths.path_count < worker_count) {
        worker_count = (DWORD)paths.path_count;
    }
    if (worker_count == 0) {
        goto cleanup;
    }

    if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"fast stage workers=%lu paths=%lu", (unsigned long)worker_count, (unsigned long)paths.path_count))) {
        goto cleanup;
    }
    append_commit_timing_log(log_line);

    workers = (FastStageWorker*)calloc(worker_count, sizeof(FastStageWorker));
    threads = (HANDLE*)calloc(worker_count, sizeof(HANDLE));
    if (!workers || !threads) {
        goto cleanup;
    }

    append_commit_timing_log(L"fast stage hash begin");
    for (i = 0; i < worker_count; ++i) {
        StringCchCopyW(workers[i].repo_path, ARRAYSIZE(workers[i].repo_path), state->repo_path);
        if (!make_temp_file_path(L"gpi", workers[i].input_file, ARRAYSIZE(workers[i].input_file))
            || !make_temp_file_path(L"gpo", workers[i].output_file, ARRAYSIZE(workers[i].output_file))
            || !write_fast_stage_worker_input(&paths, i, worker_count, workers[i].input_file)) {
            goto cleanup;
        }
        threads[i] = CreateThread(NULL, 0, fast_stage_worker_proc, &workers[i], 0, NULL);
        if (!threads[i]) {
            goto cleanup;
        }
    }

    while (WaitForMultipleObjects(worker_count, threads, TRUE, 20) == WAIT_TIMEOUT) {
        pump_ui_messages();
    }
    pump_ui_messages();
    append_commit_timing_log(L"fast stage hash end");

    for (i = 0; i < worker_count; ++i) {
        if (workers[i].exit_code != 0 || !read_worker_hashes(&paths, i, worker_count, workers[i].output_file)) {
            goto cleanup;
        }
    }

    if (!make_temp_file_path(L"gpx", index_file, ARRAYSIZE(index_file))) {
        goto cleanup;
    }
    append_commit_timing_log(L"fast stage index-info build begin");
    if (!write_fast_stage_index_info(&paths, index_file)) {
        DeleteFileW(index_file);
        goto cleanup;
    }
    append_commit_timing_log(L"fast stage index-info build end");

    append_commit_timing_log(L"fast stage update-index begin");
    if (!run_git_redirect_files(state->repo_path, L"update-index --add --index-info", index_file, NULL, &exit_code) || exit_code != 0) {
        DeleteFileW(index_file);
        goto cleanup;
    }
    append_commit_timing_log(L"fast stage update-index end");
    DeleteFileW(index_file);
    ok = TRUE;

cleanup:
    if (threads) {
        for (i = 0; workers && i < worker_count; ++i) {
            if (threads[i]) {
                CloseHandle(threads[i]);
            }
            if (workers[i].input_file[0]) {
                DeleteFileW(workers[i].input_file);
            }
            if (workers[i].output_file[0]) {
                DeleteFileW(workers[i].output_file);
            }
        }
    }
    free(threads);
    free(workers);
    fast_stage_path_list_free(&paths);
    return ok;
}

static const wchar_t* fast_add_config_prefix(CommitWindowState* state) {
    return repo_has_gitattributes(state)
        ? L"-c core.safecrlf=false "
        : L"-c filter.lfs.required=false -c filter.lfs.clean= -c filter.lfs.smudge= -c filter.lfs.process= -c core.safecrlf=false ";
}

static BOOL repo_has_head_commit(CommitWindowState* state) {
    wchar_t* output = NULL;
    DWORD exit_code = 1;
    BOOL has_head;

    has_head = state
        && run_git_capture(state->repo_path, L"rev-parse --verify HEAD", &output, &exit_code)
        && exit_code == 0
        && output
        && output[0];
    free(output);
    return has_head;
}

static BOOL commit_whole_project_all_checked(CommitWindowState* state, int* checked_count_out) {
    int row_count;
    int i;
    int checked_count = 0;
    int pathable_count = 0;
    BOOL show_whole_project;

    if (checked_count_out) {
        *checked_count_out = 0;
    }
    if (!state || !state->hwnd) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        const wchar_t* item_path = commit_item_path_param(state, i);
        if (!item_path) {
            item_path = commit_item_folder_path_param(state, i);
        }
        if (!item_path || !item_path[0]) {
            continue;
        }
        ++pathable_count;
        if (commit_list_get_check(state, i)) {
            ++checked_count;
        }
    }

    if (checked_count_out) {
        *checked_count_out = checked_count;
    }
    show_whole_project = (SendMessageW(GetDlgItem(state->hwnd, IDC_COMMIT_SHOW_PROJECT_ON), BM_GETCHECK, 0, 0) == BST_CHECKED);
    return show_whole_project && pathable_count > 0 && pathable_count == checked_count;
}

static BOOL stage_checked_files(CommitWindowState* state, int* selected_count) {
    int row_count;
    int i;
    int checked_count;
    wchar_t pathspec_file[MAX_PATH];
    wchar_t temp_path[MAX_PATH];
    wchar_t quoted_pathspec_file[MAX_PATH * 2];
    wchar_t args[MAX_PATH * 2 + 128];
    wchar_t* output;
    DWORD exit_code;
    FILE* pathspec;

    if (selected_count) {
        *selected_count = 0;
    }

    row_count = commit_list_row_count(state);
    commit_whole_project_all_checked(state, &checked_count);
    if (checked_count == 0) {
        if (selected_count) {
            *selected_count = 0;
        }
        return TRUE;
    }

    if (commit_whole_project_all_checked(state, &checked_count)) {
        wchar_t add_args[1024];
        wchar_t log_line[1400];
        BOOL has_gitattributes = repo_has_gitattributes(state);
        output = NULL;
        append_commit_timing_log(L"stage whole project begin");
        if (FAILED(StringCchPrintfW(
            log_line,
            ARRAYSIZE(log_line),
            L"stage whole project has_gitattributes=%d",
            has_gitattributes ? 1 : 0))) {
            return FALSE;
        }
        append_commit_timing_log(log_line);
        if (FAILED(StringCchPrintfW(
            add_args,
            ARRAYSIZE(add_args),
            L"%sadd -A -- .",
            has_gitattributes
                ? L"-c core.safecrlf=false "
                : L"-c filter.lfs.required=false -c filter.lfs.clean= -c filter.lfs.smudge= -c filter.lfs.process= -c core.safecrlf=false "))) {
            return FALSE;
        }
        if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project args=%s", add_args))) {
            return FALSE;
        }
        append_commit_timing_log(log_line);
        if (!has_gitattributes && checked_count > 1000 && !repo_has_head_commit(state)) {
            append_commit_timing_log(L"stage whole project fast initial begin");
            if (fast_stage_initial_whole_project(state, checked_count)) {
                append_commit_timing_log(L"stage whole project fast initial end");
                if (selected_count) {
                    *selected_count = checked_count;
                }
                return TRUE;
            }
            append_commit_timing_log(L"stage whole project fast initial fallback");
        }
        if (!run_git_wait_silent(state->repo_path, add_args, &exit_code) || exit_code != 0) {
            wchar_t details[8192];
            if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project silent failed exit=%lu", (unsigned long)exit_code))) {
                return FALSE;
            }
            append_commit_timing_log(log_line);
            append_commit_timing_log(L"stage whole project fallback begin");
            run_git_capture(state->repo_path, add_args, &output, &exit_code);
            if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project fallback end exit=%lu", (unsigned long)exit_code))) {
                free(output);
                return FALSE;
            }
            append_commit_timing_log(log_line);
            if (output && output[0]) {
                StringCchPrintfW(
                    details,
                    ARRAYSIZE(details),
                    L"Unable to stage the whole project.\n\nGit command:\ngit -C \"%s\" %s\n\nGit output:\n%s",
                    state->repo_path,
                    add_args,
                    output);
            } else {
                StringCchPrintfW(
                    details,
                    ARRAYSIZE(details),
                    L"Unable to stage the whole project.\n\nGit command:\ngit -C \"%s\" %s",
                    state->repo_path,
                    add_args);
            }
            show_error_message(state->hwnd, L"Commit Failed", details);
            free(output);
            return FALSE;
        }
        if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project silent exit=%lu", (unsigned long)exit_code))) {
            return FALSE;
        }
        append_commit_timing_log(log_line);
        append_commit_timing_log(L"stage whole project end");
        free(output);
        if (selected_count) {
            *selected_count = checked_count;
        }
        return TRUE;
    }

    GetTempPathW(ARRAYSIZE(temp_path), temp_path);
    if (!GetTempFileNameW(temp_path, L"gps", 0, pathspec_file)) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to create a temporary staging path file.");
        return FALSE;
    }

    pathspec = _wfopen(pathspec_file, L"wb");
    if (!pathspec) {
        DeleteFileW(pathspec_file);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to write the temporary staging path file.");
        return FALSE;
    }

    checked_count = 0;
    for (i = 0; i < row_count; ++i) {
        wchar_t path[2048];
        const wchar_t* item_path;

        if (!commit_list_get_check(state, i)) {
            continue;
        }

        path[0] = L'\0';
        item_path = commit_item_path_param(state, i);
        if (!item_path) {
            item_path = commit_item_folder_path_param(state, i);
        }
        if (item_path) {
            StringCchCopyW(path, ARRAYSIZE(path), item_path);
        }
        if (!path[0] || wcscmp(path, L"No changes") == 0 || wcscmp(path, L"Unable to load git status.") == 0) {
            continue;
        }

        normalize_commit_pathspec(path, ARRAYSIZE(path));
        if (!write_utf8_pathspec(pathspec, path)) {
            fclose(pathspec);
            DeleteFileW(pathspec_file);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to write a selected path for staging.");
            return FALSE;
        }
        ++checked_count;
    }

    fclose(pathspec);

    if (checked_count == 0) {
        DeleteFileW(pathspec_file);
        if (selected_count) {
            *selected_count = 0;
        }
        return TRUE;
    }

    if (!quote_argument(pathspec_file, quoted_pathspec_file, ARRAYSIZE(quoted_pathspec_file))) {
        DeleteFileW(pathspec_file);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to prepare the staging path file.");
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        args,
        ARRAYSIZE(args),
        L"%sadd -A --pathspec-from-file=%s --pathspec-file-nul",
        fast_add_config_prefix(state),
        quoted_pathspec_file))) {
        DeleteFileW(pathspec_file);
        show_error_message(state->hwnd, APP_TITLE, L"Staging command was too long.");
        return FALSE;
    }

    output = NULL;
    append_commit_timing_log(L"stage pathspec begin");
    if (!run_git_capture(state->repo_path, args, &output, &exit_code) || exit_code != 0) {
        wchar_t details[8192];
        if (output && output[0]) {
            StringCchPrintfW(
                details,
                ARRAYSIZE(details),
                L"Unable to stage selected paths.\n\nGit command:\ngit -C \"%s\" %s\n\nGit output:\n%s",
                state->repo_path,
                args,
                output);
        } else {
            StringCchPrintfW(
                details,
                ARRAYSIZE(details),
                L"Unable to stage selected paths.\n\nGit command:\ngit -C \"%s\" %s",
                state->repo_path,
                args);
        }
        show_error_message(state->hwnd, L"Commit Failed", details);
        free(output);
        DeleteFileW(pathspec_file);
        return FALSE;
    }

    append_commit_timing_log(L"stage pathspec end");
    free(output);
    DeleteFileW(pathspec_file);
    if (selected_count) {
        *selected_count = checked_count;
    }
    return TRUE;
}

static BOOL clear_staged_changes(CommitWindowState* state) {
    wchar_t* output;
    DWORD exit_code;

    output = NULL;
    if (!run_git_capture(state->repo_path, L"reset", &output, &exit_code) || exit_code != 0) {
        show_error_message(state->hwnd, L"Commit Failed", output ? output : L"Unable to reset staged files.");
        free(output);
        return FALSE;
    }

    free(output);
    return TRUE;
}

