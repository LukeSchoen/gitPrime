static BOOL run_process_capture(const wchar_t* command_line, wchar_t** output, DWORD* exit_code) {
    SECURITY_ATTRIBUTES security;
    PROCESS_INFORMATION process_info;
    STARTUPINFOW startup_info;
    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE local_read;
    HANDLE stdin_handle;
    HANDLE nul_input;
    BYTE chunk[65536];
    char* bytes;
    size_t size;
    size_t capacity;
    DWORD bytes_read;
    BOOL ok;
    wchar_t* converted;
    wchar_t* mutable_command;

    *output = NULL;
    if (exit_code) {
        *exit_code = 1;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        return FALSE;
    }

    if (!DuplicateHandle(GetCurrentProcess(), read_pipe, GetCurrentProcess(), &local_read, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return FALSE;
    }

    CloseHandle(read_pipe);

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    nul_input = NULL;
    if (!stdin_handle || stdin_handle == INVALID_HANDLE_VALUE) {
        nul_input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (nul_input != INVALID_HANDLE_VALUE) {
            stdin_handle = nul_input;
        } else {
            nul_input = NULL;
            stdin_handle = NULL;
        }
    }
    startup_info.hStdInput = stdin_handle;
    startup_info.hStdOutput = write_pipe;
    startup_info.hStdError = write_pipe;

    ZeroMemory(&process_info, sizeof(process_info));

    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        CloseHandle(local_read);
        CloseHandle(write_pipe);
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_input) {
        CloseHandle(nul_input);
    }
    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(local_read);
        return FALSE;
    }

    bytes = NULL;
    size = 0;
    capacity = 0;
    for (;;) {
        size_t needed;
        char* next;

        bytes_read = 0;
        if (!ReadFile(local_read, chunk, (DWORD)sizeof(chunk), &bytes_read, NULL) || bytes_read == 0) {
            break;
        }

        needed = size + bytes_read + 1;

        if (needed > capacity) {
            size_t next_capacity = capacity == 0 ? 8192 : capacity * 2;
            while (next_capacity < needed) {
                next_capacity *= 2;
            }

            next = (char*)realloc(bytes, next_capacity);
            if (!next) {
                free(bytes);
                bytes = NULL;
                break;
            }

            bytes = next;
            capacity = next_capacity;
        }

        memcpy(bytes + size, chunk, bytes_read);
        size += bytes_read;
    }

    if (bytes) {
        bytes[size] = '\0';
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);
    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    CloseHandle(local_read);

    if (!bytes) {
        bytes = (char*)calloc(1, 1);
        if (!bytes) {
            return FALSE;
        }
    }

    converted = NULL;
    if (!utf8_to_wide_alloc(bytes, &converted)) {
        free(bytes);
        return FALSE;
    }

    free(bytes);
    *output = converted;
    return TRUE;
}

static BOOL run_process_has_output(const wchar_t* command_line, BOOL* has_output, DWORD* exit_code) {
    SECURITY_ATTRIBUTES security;
    PROCESS_INFORMATION process_info;
    STARTUPINFOW startup_info;
    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE local_read;
    HANDLE stdin_handle;
    HANDLE nul_input;
    BYTE byte;
    DWORD bytes_read;
    BOOL ok;
    wchar_t* mutable_command;

    if (has_output) {
        *has_output = FALSE;
    }
    if (exit_code) {
        *exit_code = 1;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        return FALSE;
    }

    if (!DuplicateHandle(GetCurrentProcess(), read_pipe, GetCurrentProcess(), &local_read, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return FALSE;
    }

    CloseHandle(read_pipe);

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    nul_input = NULL;
    if (!stdin_handle || stdin_handle == INVALID_HANDLE_VALUE) {
        nul_input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (nul_input != INVALID_HANDLE_VALUE) {
            stdin_handle = nul_input;
        } else {
            nul_input = NULL;
            stdin_handle = NULL;
        }
    }
    startup_info.hStdInput = stdin_handle;
    startup_info.hStdOutput = write_pipe;
    startup_info.hStdError = write_pipe;

    ZeroMemory(&process_info, sizeof(process_info));

    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        CloseHandle(local_read);
        CloseHandle(write_pipe);
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_input) {
        CloseHandle(nul_input);
    }
    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(local_read);
        return FALSE;
    }

    bytes_read = 0;
    if (ReadFile(local_read, &byte, 1, &bytes_read, NULL) && bytes_read > 0) {
        if (has_output) {
            *has_output = TRUE;
        }
        TerminateProcess(process_info.hProcess, 0);
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);
    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    CloseHandle(local_read);
    return TRUE;
}

static BOOL run_git_capture(const wchar_t* repo_path, const wchar_t* arguments, wchar_t** output, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];

    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git))) {
        return FALSE;
    }

    if (repo_path && repo_path[0]) {
        if (!quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
            return FALSE;
        }

        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s %s", quoted_git, arguments))) {
            return FALSE;
        }
    }

    ++g_git_process_count;
    return run_process_capture(command, output, exit_code);
}

static BOOL run_git_has_output(const wchar_t* repo_path, const wchar_t* arguments, BOOL* has_output, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];

    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git))) {
        return FALSE;
    }

    if (repo_path && repo_path[0]) {
        if (!quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
            return FALSE;
        }

        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s %s", quoted_git, arguments))) {
            return FALSE;
        }
    }

    ++g_git_process_count;
    return run_process_has_output(command, has_output, exit_code);
}

static BOOL run_process_wait_silent(const wchar_t* command_line, DWORD* exit_code) {
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    SECURITY_ATTRIBUTES security;
    HANDLE nul_output;
    wchar_t* mutable_command;
    BOOL ok;

    if (exit_code) {
        *exit_code = 1;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    nul_output = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (nul_output == INVALID_HANDLE_VALUE) {
        nul_output = NULL;
    }

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup_info.hStdOutput = nul_output ? nul_output : GetStdHandle(STD_OUTPUT_HANDLE);
    startup_info.hStdError = nul_output ? nul_output : GetStdHandle(STD_ERROR_HANDLE);

    ZeroMemory(&process_info, sizeof(process_info));
    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        if (nul_output) {
            CloseHandle(nul_output);
        }
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_output) {
        CloseHandle(nul_output);
    }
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

static BOOL run_git_wait_silent(const wchar_t* repo_path, const wchar_t* arguments, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];

    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git))) {
        return FALSE;
    }

    if (repo_path && repo_path[0]) {
        if (!quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
            return FALSE;
        }
        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
            return FALSE;
        }
    } else if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s %s", quoted_git, arguments))) {
        return FALSE;
    }

    ++g_git_process_count;
    return run_process_wait_silent(command, exit_code);
}

static BOOL append_process_output_bytes(char** bytes, size_t* size, size_t* capacity, const BYTE* chunk, DWORD chunk_size) {
    size_t needed;
    char* next;

    if (!bytes || !size || !capacity || !chunk || chunk_size == 0) {
        return TRUE;
    }

    needed = *size + (size_t)chunk_size + 1;
    if (needed > *capacity) {
        size_t next_capacity = *capacity == 0 ? 8192 : *capacity * 2;
        while (next_capacity < needed) {
            next_capacity *= 2;
        }
        next = (char*)realloc(*bytes, next_capacity);
        if (!next) {
            return FALSE;
        }
        *bytes = next;
        *capacity = next_capacity;
    }

    memcpy(*bytes + *size, chunk, chunk_size);
    *size += chunk_size;
    (*bytes)[*size] = '\0';
    return TRUE;
}

static BOOL find_latest_substring(const char* text, const char* needle, const char** match) {
    const char* cursor;
    const char* found = NULL;

    if (!text || !needle || !needle[0] || !match) {
        return FALSE;
    }

    cursor = text;
    while ((cursor = strstr(cursor, needle)) != NULL) {
        found = cursor;
        ++cursor;
    }

    if (!found) {
        return FALSE;
    }
    *match = found;
    return TRUE;
}

static BOOL parse_git_transfer_progress_from_bytes(const char* text, int* percent, const wchar_t** label, BOOL clone_progress_map) {
    static const char* phases[] = {
        "Enumerating objects:",
        "Counting objects:",
        "Compressing objects:",
        "Writing objects:",
        "Receiving objects:",
        "Resolving deltas:",
        "Checking out files:"
    };
    static const wchar_t* labels[] = {
        L"Enumerating objects...",
        L"Counting objects...",
        L"Compressing objects...",
        L"Writing objects...",
        L"Receiving objects...",
        L"Resolving deltas...",
        L"Checking out files..."
    };
    static const int phase_start[] = { 2, 5, 10, 15, 20, 88, 95 };
    static const int phase_end[] = { 5, 10, 15, 20, 88, 95, 99 };
    static const int clone_phase_start[] = { 2, 5, 10, 15, 20, 95, 98 };
    static const int clone_phase_end[] = { 5, 10, 15, 20, 95, 98, 99 };
    const int* starts = clone_progress_map ? clone_phase_start : phase_start;
    const int* ends = clone_progress_map ? clone_phase_end : phase_end;
    const char* latest = NULL;
    const wchar_t* latest_label = NULL;
    size_t latest_phase_index = 0;
    size_t i;
    int phase_percent;

    if (!text || !percent || !label) {
        return FALSE;
    }

    for (i = 0; i < ARRAYSIZE(phases); ++i) {
        const char* match = NULL;
        if (find_latest_substring(text, phases[i], &match) && (!latest || match > latest)) {
            latest = match;
            latest_label = labels[i];
            latest_phase_index = i;
        }
    }

    if (!latest) {
        return FALSE;
    }

    latest += strlen(phases[latest_phase_index]);
    while (*latest == ' ' || *latest == '\t') {
        ++latest;
    }
    if (*latest < '0' || *latest > '9') {
        return FALSE;
    }
    phase_percent = atoi(latest);
    if (phase_percent < 0) {
        phase_percent = 0;
    } else if (phase_percent > 100) {
        phase_percent = 100;
    }
    *percent = starts[latest_phase_index] + ((ends[latest_phase_index] - starts[latest_phase_index]) * phase_percent) / 100;
    *label = latest_label;
    return TRUE;
}

static BOOL parse_git_transfer_rate_from_bytes(const char* text, wchar_t* rate, size_t rate_count) {
    const char* cursor;
    const char* latest = NULL;

    if (!text || !rate || rate_count == 0) {
        return FALSE;
    }
    rate[0] = L'\0';

    cursor = text;
    while ((cursor = strstr(cursor, "/s")) != NULL) {
        latest = cursor;
        cursor += 2;
    }
    if (!latest) {
        return FALSE;
    }

    {
        const char* start = latest;
        const char* end = latest + 2;
        char ascii_rate[64];
        size_t length;
        size_t i;

        while (start > text && start[-1] != '\r' && start[-1] != '\n' && start[-1] != '|' && start[-1] != ',') {
            --start;
        }
        while (*start == ' ' || *start == '\t') {
            ++start;
        }
        while (*end == ' ' || *end == '\t') {
            ++end;
        }
        length = (size_t)(end - start);
        if (length == 0 || length >= ARRAYSIZE(ascii_rate)) {
            return FALSE;
        }
        memcpy(ascii_rate, start, length);
        ascii_rate[length] = '\0';
        while (length > 0 && (ascii_rate[length - 1] == '\r' || ascii_rate[length - 1] == '\n' || ascii_rate[length - 1] == ' ' || ascii_rate[length - 1] == '\t')) {
            ascii_rate[--length] = '\0';
        }
        if (length == 0) {
            return FALSE;
        }
        for (i = 0; i < length && i + 1 < rate_count; ++i) {
            rate[i] = (wchar_t)(unsigned char)ascii_rate[i];
        }
        rate[i] = L'\0';
    }
    return rate[0] != L'\0';
}

static BOOL run_process_with_delayed_progress(HWND owner, const wchar_t* command_line, const wchar_t* title, const wchar_t* idle_text, DWORD delay_ms, BOOL clone_progress_map, wchar_t** output, DWORD* exit_code) {
    SECURITY_ATTRIBUTES security;
    PROCESS_INFORMATION process_info;
    STARTUPINFOW startup_info;
    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE local_read;
    HANDLE stdin_handle;
    HANDLE nul_input;
    BYTE chunk[65536];
    char* bytes = NULL;
    size_t size = 0;
    size_t capacity = 0;
    wchar_t* mutable_command;
    BOOL ok;
    BOOL process_done = FALSE;
    BOOL progress_shown = FALSE;
    DWORD started_tick;
    DWORD last_idle_progress_tick = 0;
    int idle_target = 8;
    int last_percent = -1;
    wchar_t last_rate[64];
    OperationProgressState progress;

    if (output) {
        *output = NULL;
    }
    if (exit_code) {
        *exit_code = 1;
    }
    last_rate[0] = L'\0';
    ZeroMemory(&progress, sizeof(progress));
    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        return FALSE;
    }
    if (!DuplicateHandle(GetCurrentProcess(), read_pipe, GetCurrentProcess(), &local_read, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return FALSE;
    }
    CloseHandle(read_pipe);

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    nul_input = NULL;
    if (!stdin_handle || stdin_handle == INVALID_HANDLE_VALUE) {
        nul_input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (nul_input != INVALID_HANDLE_VALUE) {
            stdin_handle = nul_input;
        } else {
            nul_input = NULL;
            stdin_handle = NULL;
        }
    }
    startup_info.hStdInput = stdin_handle;
    startup_info.hStdOutput = write_pipe;
    startup_info.hStdError = write_pipe;

    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        if (nul_input) {
            CloseHandle(nul_input);
        }
        CloseHandle(local_read);
        CloseHandle(write_pipe);
        return FALSE;
    }
    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_input) {
        CloseHandle(nul_input);
    }
    CloseHandle(write_pipe);
    if (!ok) {
        CloseHandle(local_read);
        return FALSE;
    }

    started_tick = GetTickCount();
    while (!process_done) {
        DWORD available = 0;
        DWORD bytes_read = 0;

        while (PeekNamedPipe(local_read, NULL, 0, NULL, &available, NULL) && available > 0) {
            DWORD to_read = min((DWORD)sizeof(chunk), available);
            bytes_read = 0;
            if (!ReadFile(local_read, chunk, to_read, &bytes_read, NULL) || bytes_read == 0) {
                break;
            }
            if (!append_process_output_bytes(&bytes, &size, &capacity, chunk, bytes_read)) {
                TerminateProcess(process_info.hProcess, 1);
                process_done = TRUE;
                break;
            }
            if (progress_shown && bytes) {
                int percent;
                const wchar_t* label;
                wchar_t rate[64];
                if (parse_git_transfer_progress_from_bytes(bytes, &percent, &label, clone_progress_map) && (percent != last_percent || last_idle_progress_tick == 0)) {
                    last_percent = percent;
                    update_operation_progress(&progress, label, percent);
                    last_idle_progress_tick = GetTickCount();
                }
                if (parse_git_transfer_rate_from_bytes(bytes, rate, ARRAYSIZE(rate)) && wcscmp(rate, last_rate) != 0) {
                    StringCchCopyW(last_rate, ARRAYSIZE(last_rate), rate);
                    update_operation_transfer_rate(&progress, last_rate);
                }
            }
        }

        if (!progress_shown && GetTickCount() - started_tick >= delay_ms) {
            int percent;
            const wchar_t* label;
            progress_shown = TRUE;
            if (bytes && parse_git_transfer_progress_from_bytes(bytes, &percent, &label, clone_progress_map)) {
                last_percent = percent;
                show_operation_progress(&progress, owner, title, label, percent);
            } else {
                show_operation_progress(&progress, owner, title, idle_text, idle_target);
            }
            if (bytes && parse_git_transfer_rate_from_bytes(bytes, last_rate, ARRAYSIZE(last_rate))) {
                update_operation_transfer_rate(&progress, last_rate);
            }
            last_idle_progress_tick = GetTickCount();
        } else if (progress_shown && last_percent < 0 && GetTickCount() - last_idle_progress_tick >= 300) {
            idle_target += 3;
            if (idle_target > 92) {
                idle_target = 92;
            }
            update_operation_progress(&progress, idle_text, idle_target);
            last_idle_progress_tick = GetTickCount();
        }

        if (WaitForSingleObject(process_info.hProcess, 20) != WAIT_TIMEOUT) {
            process_done = TRUE;
        }
        pump_ui_messages();
    }

    for (;;) {
        DWORD available = 0;
        DWORD bytes_read = 0;
        if (!PeekNamedPipe(local_read, NULL, 0, NULL, &available, NULL) || available == 0) {
            break;
        }
        if (!ReadFile(local_read, chunk, min((DWORD)sizeof(chunk), available), &bytes_read, NULL) || bytes_read == 0) {
            break;
        }
        if (!append_process_output_bytes(&bytes, &size, &capacity, chunk, bytes_read)) {
            break;
        }
    }

    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }
    close_operation_progress(&progress);
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    CloseHandle(local_read);

    if (!bytes) {
        bytes = (char*)calloc(1, 1);
        if (!bytes) {
            return FALSE;
        }
    }
    if (output) {
        wchar_t* converted = NULL;
        if (!utf8_to_wide_alloc(bytes, &converted)) {
            free(bytes);
            return FALSE;
        }
        *output = converted;
    }
    free(bytes);
    return TRUE;
}

static BOOL run_git_push_advanced(HWND owner, const wchar_t* repo_path) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];
    wchar_t* output = NULL;
    DWORD exit_code;
    BOOL ok;

    if (!repo_path || !repo_path[0]) {
        return FALSE;
    }
    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git)) || !quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s push --progress", quoted_git, quoted_repo))) {
        return FALSE;
    }

    ok = run_process_with_delayed_progress(owner, command, L"Push", L"Pushing...", PUSH_PROGRESS_DELAY_MS, FALSE, &output, &exit_code);
    if (!ok || exit_code != 0) {
        show_error_message(owner, L"Push", output && output[0] ? output : L"Git push failed.");
        free(output);
        return FALSE;
    }
    free(output);
    return TRUE;
}

static BOOL run_git_clone_advanced(HWND owner, const wchar_t* url, const wchar_t* target, wchar_t** output, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_target[MAX_PATH * 2];
    wchar_t command[8192];

    if (output) {
        *output = NULL;
    }
    if (exit_code) {
        *exit_code = 1;
    }
    if (!url || !url[0] || !target || !target[0]) {
        return FALSE;
    }
    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git)) || !quote_argument(target, quoted_target, ARRAYSIZE(quoted_target))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s clone --progress \"%s\" %s", quoted_git, url, quoted_target))) {
        return FALSE;
    }
    return run_process_with_delayed_progress(owner, command, L"Clone", L"Cloning...", CLONE_PROGRESS_DELAY_MS, TRUE, output, exit_code);
}

static void trim_git_output_line(wchar_t* text) {
    wchar_t* start;
    wchar_t* end;

    if (!text) {
        return;
    }

    start = text;
    while (*start == L'\r' || *start == L'\n' || *start == L' ' || *start == L'\t') {
        ++start;
    }
    if (start != text) {
        MoveMemory(text, start, (wcslen(start) + 1) * sizeof(wchar_t));
    }

    end = text + wcslen(text);
    while (end > text && (end[-1] == L'\r' || end[-1] == L'\n' || end[-1] == L' ' || end[-1] == L'\t')) {
        --end;
    }
    *end = L'\0';
}

