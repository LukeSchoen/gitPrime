static int run_repo_command_window(const wchar_t* path, const wchar_t* title, const wchar_t* arguments, BOOL confirm_first) {
    wchar_t repo_root[MAX_PATH];
    wchar_t message[512];

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, title ? title : APP_TITLE, L"Selected path is not inside a git repository.");
        return 1;
    }
    if (confirm_first) {
        StringCchPrintfW(message, ARRAYSIZE(message), L"Run this operation in:\r\n\r\n%s\r\n\r\n%s", repo_root, arguments);
        if (MessageBoxW(NULL, message, title ? title : APP_TITLE, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
            return 1;
        }
    }
    return run_repo_operation_with_output(NULL, repo_root, title, arguments) ? 0 : 1;
}

static int compare_repo_worktree_window(const wchar_t* path) {
    wchar_t repo_root[MAX_PATH];
    wchar_t* output = NULL;
    DWORD exit_code;

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, L"Compare", L"Selected path is not inside a git repository.");
        return 1;
    }
    if (!run_git_capture(repo_root, L"rev-parse --verify HEAD", &output, &exit_code) || exit_code != 0 || !output) {
        free(output);
        show_error_message(NULL, L"Compare", L"Unable to resolve HEAD.");
        return 1;
    }
    trim_git_output_line(output);
    if (!open_repo_diff(NULL, repo_root, output)) {
        free(output);
        show_error_message(NULL, L"Compare", L"Unable to compare HEAD with the working tree.");
        return 1;
    }
    free(output);
    return 0;
}

static int show_commit_window_owned(const wchar_t* path, HWND owner) {
    WNDCLASSW wc;
    WNDCLASSW header_wc;
    WNDCLASSW view_wc;
    HWND hwnd;
    HICON big_icon;
    HICON small_icon;
    CommitWindowState* state;
    wchar_t repo_root[MAX_PATH];
    wchar_t title[MAX_PATH + 32];

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, L"Commit", L"Selected path is not inside a git repository.");
        return 1;
    }

    state = (CommitWindowState*)calloc(1, sizeof(CommitWindowState));
    if (!state) {
        show_error_message(NULL, APP_TITLE, L"Out of memory.");
        return 1;
    }

    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), repo_root);
    StringCchCopyW(state->initial_path, ARRAYSIZE(state->initial_path), path);
    state->selection_anchor = -1;
    build_scope_prefix(repo_root, path, state->scope_prefix, ARRAYSIZE(state->scope_prefix));
    build_repo_window_title(repo_root, L"Commit", title, ARRAYSIZE(title));
    append_commit_timing_log(L"show commit window begin");

    ZeroMemory(&wc, sizeof(wc));
    ZeroMemory(&header_wc, sizeof(header_wc));
    ZeroMemory(&view_wc, sizeof(view_wc));
    header_wc.lpfnWndProc = commit_changes_header_proc;
    header_wc.style = CS_HREDRAW | CS_VREDRAW;
    header_wc.hInstance = g_instance;
    header_wc.lpszClassName = L"gitPrimeCommitChangesHeader";
    header_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    header_wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&header_wc);
    view_wc.lpfnWndProc = commit_changes_view_proc;
    view_wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    view_wc.hInstance = g_instance;
    view_wc.lpszClassName = L"gitPrimeCommitChangesView";
    view_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    view_wc.hbrBackground = g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&view_wc);
    register_commit_toggle_button_class();

    wc.lpfnWndProc = commit_window_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!g_commit_background_brush) {
        g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
    }
    wc.hbrBackground = g_commit_background_brush;
    RegisterClassW(&wc);

    append_commit_timing_log(L"show commit CreateWindowEx begin");
    hwnd = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1010, 688, owner, NULL, g_instance, state);
    append_commit_timing_log(L"show commit CreateWindowEx end");
    if (!hwnd) {
        free(state);
        show_error_message(NULL, APP_TITLE, L"Unable to create the commit window.");
        return 1;
    }

    big_icon = load_install_icon(L"icons\\gitPrime.ico", GetSystemMetrics(SM_CXICON));
    small_icon = load_install_icon(L"icons\\gitPrime.ico", GetSystemMetrics(SM_CXSMICON));
    if (big_icon) {
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)big_icon);
    }
    if (small_icon) {
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
    }

    if (owner && IsWindow(owner)) {
        EnableWindow(owner, FALSE);
    }
    append_commit_timing_log(L"show commit ShowWindow begin");
    ShowWindow(hwnd, SW_SHOW);
    append_commit_timing_log(L"show commit ShowWindow end");
    append_commit_timing_log(L"show commit UpdateWindow begin");
    UpdateWindow(hwnd);
    append_commit_timing_log(L"show commit UpdateWindow end");
    {
        int result = run_window_loop();
        if (owner && IsWindow(owner)) {
            EnableWindow(owner, TRUE);
            SetForegroundWindow(owner);
        }
        return result;
    }
}

static int show_commit_window(const wchar_t* path) {
    return show_commit_window_owned(path, NULL);
}
