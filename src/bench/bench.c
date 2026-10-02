static void bench_write_utf8(const wchar_t* text) {
    HANDLE handle;
    char buffer[16384];
    int length;
    DWORD written;

    if (!text || !text[0]) {
        return;
    }
    handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!handle || handle == INVALID_HANDLE_VALUE) {
        return;
    }
    length = WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer, (int)sizeof(buffer) - 1, NULL, NULL);
    if (length <= 1) {
        return;
    }
    WriteFile(handle, buffer, (DWORD)(length - 1), &written, NULL);
}

static void bench_write_row(const CommitStatusEntry* entry) {
    wchar_t line[2600];

    if (!entry) {
        return;
    }
    if (SUCCEEDED(StringCchPrintfW(
        line,
        ARRAYSIZE(line),
        L"ROW\t%ls\t%d\t%d\t%d\t%ls\n",
        entry->code,
        entry->added_lines,
        entry->removed_lines,
        entry->binary ? 1 : 0,
        entry->path))) {
        bench_write_utf8(line);
    }
}

static void bench_write_metric(const wchar_t* label, unsigned long long value) {
    wchar_t line[256];

    if (SUCCEEDED(StringCchPrintfW(line, ARRAYSIZE(line), L"%ls\t%llu\n", label, value))) {
        bench_write_utf8(line);
    }
}

static int run_bench_status(const wchar_t* path) {
    wchar_t repo_root[MAX_PATH];
    wchar_t* output = NULL;
    DWORD exit_code = 0;
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;
    unsigned long long start_tick;
    unsigned long long start_processes;
    unsigned long long elapsed_ms;
    unsigned long long processes;
    size_t entry_index;

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        bench_write_utf8(L"ERROR\tnot a git repository\n");
        return 1;
    }

    start_processes = g_git_process_count;
    start_tick = GetTickCount();
    if (run_git_capture(repo_root, L"status --short -uall", &output, &exit_code) && exit_code == 0 && output) {
        collect_commit_status_entries(repo_root, output, TRUE, NULL, NULL, &entries, &entry_count);
    }
    elapsed_ms = GetTickCount() - start_tick;
    processes = g_git_process_count - start_processes;

    bench_write_utf8(L"BENCH\tstatus\n");
    bench_write_metric(L"elapsed_ms", elapsed_ms);
    bench_write_metric(L"git_processes", processes);
    bench_write_metric(L"entries", (unsigned long long)entry_count);
    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        bench_write_row(&entries[entry_index]);
    }
    bench_write_utf8(L"END\n");

    free(entries);
    free(output);
    return 0;
}

static int run_bench_log(const wchar_t* path, int commit_limit) {
    wchar_t repo_root[MAX_PATH];
    wchar_t* output = NULL;
    wchar_t* line;
    wchar_t* context;
    DWORD exit_code = 0;
    unsigned long long start_tick;
    unsigned long long start_processes;
    unsigned long long elapsed_ms;
    unsigned long long processes;
    int printed_commits = 0;
    size_t total_entries = 0;

    if (commit_limit <= 0) {
        commit_limit = 5;
    }
    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        bench_write_utf8(L"ERROR\tnot a git repository\n");
        return 1;
    }

    start_processes = g_git_process_count;
    start_tick = GetTickCount();
    if (!run_git_capture(repo_root, L"log --all --pretty=format:%H -n 300", &output, &exit_code) || exit_code != 0 || !output) {
        bench_write_utf8(L"ERROR\tunable to read git log\n");
        free(output);
        return 1;
    }

    context = NULL;
    line = wcstok_s(output, L"\r\n", &context);
    while (line && printed_commits < commit_limit) {
        CommitStatusEntry* entries = NULL;
        size_t entry_count = 0;
        size_t entry_index;

        if (line[0]) {
            bench_write_utf8(L"COMMIT\t");
            bench_write_utf8(line);
            bench_write_utf8(L"\n");
            if (collect_commit_history_entries(repo_root, line, TRUE, &entries, &entry_count)) {
                for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                    bench_write_row(&entries[entry_index]);
                }
                total_entries += entry_count;
            }
            ++printed_commits;
        }
        free(entries);
        line = wcstok_s(NULL, L"\r\n", &context);
    }
    free(output);

    elapsed_ms = GetTickCount() - start_tick;
    processes = g_git_process_count - start_processes;

    bench_write_utf8(L"BENCH\tlog\n");
    bench_write_metric(L"elapsed_ms", elapsed_ms);
    bench_write_metric(L"git_processes", processes);
    bench_write_metric(L"commits", (unsigned long long)printed_commits);
    bench_write_metric(L"entries", (unsigned long long)total_entries);
    bench_write_utf8(L"END\n");
    return 0;
}

