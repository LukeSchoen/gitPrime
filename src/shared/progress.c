static void pump_ui_messages(void) {
    MSG message;
    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

static void set_commit_progress_target(CommitWindowState* state, int target_percent) {
    HWND bar;
    if (!state || !state->progress_hwnd) {
        return;
    }
    if (target_percent < 0) {
        target_percent = 0;
    } else if (target_percent > 100) {
        target_percent = 100;
    }
    SetPropW(state->progress_hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)target_percent);
    bar = GetDlgItem(state->progress_hwnd, IDC_COMMIT_PROGRESS_BAR);
    if (bar) {
        InvalidateRect(bar, NULL, FALSE);
    }
}

static void show_commit_progress(CommitWindowState* state, const wchar_t* text, int target_percent) {
    RECT owner_rect;
    int width = 380;
    int height = 124;
    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;

    if (!state || !state->progress_visible_for_operation || state->progress_hwnd) {
        return;
    }

    ensure_commit_progress_class();
    if (state->hwnd && GetWindowRect(state->hwnd, &owner_rect)) {
        x = owner_rect.left + ((owner_rect.right - owner_rect.left) - width) / 2;
        y = owner_rect.top + ((owner_rect.bottom - owner_rect.top) - height) / 2;
    }

    state->progress_hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"gitPrimeCommitProgressWindow",
        L"Commit",
        WS_POPUP | WS_CAPTION,
        x,
        y,
        width,
        height,
        state->hwnd,
        NULL,
        g_instance,
        NULL);
    if (!state->progress_hwnd) {
        return;
    }
    apply_native_dark_mode(state->progress_hwnd);
    state->progress_started_tick = GetTickCount();

    state->progress_label = CreateWindowExW(0, WC_STATICW, text ? text : L"Working...",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 10, width - 32, 34,
        state->progress_hwnd, (HMENU)IDC_COMMIT_PROGRESS_LABEL, g_instance, NULL);
    state->progress_bar = CreateWindowExW(0, WC_STATICW, L"",
        WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 16, 54, width - 32, 18,
        state->progress_hwnd, (HMENU)IDC_COMMIT_PROGRESS_BAR, g_instance, NULL);
    if (state->progress_label) {
        SendMessageW(state->progress_label, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    }
    SetPropW(state->progress_hwnd, COMMIT_PROGRESS_POS_PROP, 0);
    SetPropW(state->progress_hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)0);
    set_commit_progress_target(state, target_percent);
    SetTimer(state->progress_hwnd, IDT_COMMIT_PROGRESS_ANIMATE, 120, NULL);
    ShowWindow(state->progress_hwnd, SW_SHOW);
    UpdateWindow(state->progress_hwnd);
    pump_ui_messages();
}

static void update_commit_progress(CommitWindowState* state, const wchar_t* text, int target_percent) {
    wchar_t label_text[256];
    DWORD elapsed_ms;
    if (!state || !state->progress_hwnd) {
        return;
    }
    if (state->progress_label && text) {
        elapsed_ms = state->progress_started_tick ? (GetTickCount() - state->progress_started_tick) : 0;
        StringCchPrintfW(label_text, ARRAYSIZE(label_text), L"%s  (%lus)", text, (unsigned long)(elapsed_ms / 1000));
        SetWindowTextW(state->progress_label, label_text);
    }
    set_commit_progress_target(state, target_percent);
    UpdateWindow(state->progress_hwnd);
    pump_ui_messages();
}

static void close_commit_progress(CommitWindowState* state) {
    if (!state || !state->progress_hwnd) {
        return;
    }
    DestroyWindow(state->progress_hwnd);
    state->progress_hwnd = NULL;
    state->progress_label = NULL;
    state->progress_bar = NULL;
    pump_ui_messages();
}

static void set_operation_progress_target(OperationProgressState* state, int target_percent) {
    HWND bar;
    if (!state || !state->hwnd) {
        return;
    }
    if (target_percent < 0) {
        target_percent = 0;
    } else if (target_percent > 100) {
        target_percent = 100;
    }
    SetPropW(state->hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)target_percent);
    bar = GetDlgItem(state->hwnd, IDC_COMMIT_PROGRESS_BAR);
    if (bar) {
        InvalidateRect(bar, NULL, FALSE);
    }
}

static void show_operation_progress(OperationProgressState* state, HWND owner, const wchar_t* title, const wchar_t* text, int target_percent) {
    RECT owner_rect;
    int width = 380;
    int height = 156;
    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;

    if (!state || state->hwnd) {
        return;
    }

    ensure_commit_progress_class();
    state->owner = owner;
    state->title = title ? title : APP_TITLE;
    if (owner && GetWindowRect(owner, &owner_rect)) {
        x = owner_rect.left + ((owner_rect.right - owner_rect.left) - width) / 2;
        y = owner_rect.top + ((owner_rect.bottom - owner_rect.top) - height) / 2;
    }

    state->hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"gitPrimeCommitProgressWindow",
        state->title,
        WS_POPUP | WS_CAPTION,
        x,
        y,
        width,
        height,
        owner,
        NULL,
        g_instance,
        NULL);
    if (!state->hwnd) {
        return;
    }
    apply_native_dark_mode(state->hwnd);
    state->started_tick = GetTickCount();
    state->label = CreateWindowExW(0, WC_STATICW, text ? text : L"Working...",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 10, width - 32, 34,
        state->hwnd, (HMENU)IDC_COMMIT_PROGRESS_LABEL, g_instance, NULL);
    state->bar = CreateWindowExW(0, WC_STATICW, L"",
        WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 16, 54, width - 32, 18,
        state->hwnd, (HMENU)IDC_COMMIT_PROGRESS_BAR, g_instance, NULL);
    state->rate_label = CreateWindowExW(0, WC_STATICW, L"Transfer: --",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 84, width - 32, 24,
        state->hwnd, NULL, g_instance, NULL);
    if (state->label) {
        SendMessageW(state->label, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    }
    if (state->rate_label) {
        SendMessageW(state->rate_label, WM_SETFONT, (WPARAM)(g_ui_small_font ? g_ui_small_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT))), TRUE);
    }
    SetPropW(state->hwnd, COMMIT_PROGRESS_POS_PROP, 0);
    SetPropW(state->hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)0);
    set_operation_progress_target(state, target_percent);
    SetTimer(state->hwnd, IDT_COMMIT_PROGRESS_ANIMATE, 120, NULL);
    ShowWindow(state->hwnd, SW_SHOW);
    UpdateWindow(state->hwnd);
    pump_ui_messages();
}

static void update_operation_progress(OperationProgressState* state, const wchar_t* text, int target_percent) {
    wchar_t label_text[256];
    DWORD elapsed_ms;
    if (!state || !state->hwnd) {
        return;
    }
    if (state->label && text) {
        elapsed_ms = state->started_tick ? (GetTickCount() - state->started_tick) : 0;
        StringCchPrintfW(label_text, ARRAYSIZE(label_text), L"%s  (%lus)", text, (unsigned long)(elapsed_ms / 1000));
        SetWindowTextW(state->label, label_text);
    }
    set_operation_progress_target(state, target_percent);
    UpdateWindow(state->hwnd);
    pump_ui_messages();
}

static void update_operation_transfer_rate(OperationProgressState* state, const wchar_t* rate_text) {
    wchar_t text[128];
    if (!state || !state->rate_label || !rate_text || !rate_text[0]) {
        return;
    }
    StringCchPrintfW(text, ARRAYSIZE(text), L"Transfer: %s", rate_text);
    SetWindowTextW(state->rate_label, text);
    InvalidateRect(state->rate_label, NULL, FALSE);
    UpdateWindow(state->rate_label);
}

static void close_operation_progress(OperationProgressState* state) {
    if (!state || !state->hwnd) {
        return;
    }
    DestroyWindow(state->hwnd);
    ZeroMemory(state, sizeof(*state));
    pump_ui_messages();
}

static void set_commit_operation_active(CommitWindowState* state, BOOL active) {
    if (!state || !state->hwnd) {
        return;
    }
    state->commit_in_progress = active;
    EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), !active);
    EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_CANCEL), !active);
}

static void queue_commit_execution(CommitWindowState* state) {
    if (!state || !state->hwnd || !IsWindow(state->hwnd) || state->commit_in_progress) {
        return;
    }

    begin_commit_button_push_visual(state);
    PostMessageW(state->hwnd, COMMIT_MSG_EXECUTE, 0, 0);
}

static void queue_cancel_execution(CommitWindowState* state) {
    if (!state || !state->hwnd || !IsWindow(state->hwnd)) {
        return;
    }

    begin_cancel_button_push_visual(state);
    PostMessageW(state->hwnd, COMMIT_CANCEL_MSG_EXECUTE, 0, 0);
}

