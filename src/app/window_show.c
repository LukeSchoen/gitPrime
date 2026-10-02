static int show_clone_window(const wchar_t* path) {
    WNDCLASSW wc;
    HWND hwnd;
    CloneWindowState* state;

    state = (CloneWindowState*)calloc(1, sizeof(CloneWindowState));
    if (!state) {
        show_error_message(NULL, APP_TITLE, L"Out of memory.");
        return 1;
    }

    StringCchCopyW(state->initial_path, ARRAYSIZE(state->initial_path), path);

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = clone_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCloneWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!g_commit_background_brush) {
        g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
    }
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, wc.lpszClassName, L"gitPrime Clone", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 760, 258, NULL, NULL, g_instance, state);
    if (!hwnd) {
        free(state);
        show_error_message(NULL, APP_TITLE, L"Unable to create the clone window.");
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return run_window_loop();
}

/* Window titles read "<repository folder> - Commit" and "<repository folder> - Log". */
static void build_repo_window_title(const wchar_t* repo_root, const wchar_t* page, wchar_t* output, size_t output_count) {
    wchar_t name[MAX_PATH];
    const wchar_t* folder;

    if (!output || output_count == 0) {
        return;
    }

    StringCchCopyW(name, ARRAYSIZE(name), repo_root ? repo_root : L"");
    normalize_directory(name);
    folder = PathFindFileNameW(name);
    if (!folder || !folder[0]) {
        folder = name;
    }
    StringCchPrintfW(output, output_count, L"%s - %s", folder, page ? page : L"");
}

static int show_log_window(const wchar_t* path) {
    WNDCLASSW wc;
    WNDCLASSW header_wc;
    WNDCLASSW view_wc;
    HWND hwnd;
    LogWindowState* state;
    wchar_t repo_root[MAX_PATH];
    wchar_t title[MAX_PATH + 32];

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, L"Show Log", L"Selected path is not inside a git repository.");
        return 1;
    }

    state = (LogWindowState*)calloc(1, sizeof(LogWindowState));
    if (!state) {
        show_error_message(NULL, APP_TITLE, L"Out of memory.");
        return 1;
    }

    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), repo_root);
    build_repo_window_title(repo_root, L"Log", title, ARRAYSIZE(title));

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
    wc.lpfnWndProc = log_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeLogWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1100, 720, NULL, NULL, g_instance, state);
    if (!hwnd) {
        free(state);
        show_error_message(NULL, APP_TITLE, L"Unable to create the log window.");
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return run_window_loop();
}

