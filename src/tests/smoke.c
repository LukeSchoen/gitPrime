static BOOL test_assert_true(BOOL condition, const wchar_t* message) {
    if (!condition) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), message ? message : L"Test failure.");
        return FALSE;
    }
    return TRUE;
}

static void write_test_message_to_stdout(const wchar_t* message) {
    HANDLE handle;
    char buffer[4096];
    int length;
    DWORD written;

    if (!message || !message[0]) {
        return;
    }
    handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!handle || handle == INVALID_HANDLE_VALUE) {
        return;
    }
    length = WideCharToMultiByte(CP_UTF8, 0, message, -1, buffer, (int)sizeof(buffer) - 1, NULL, NULL);
    if (length <= 1) {
        return;
    }
    buffer[length - 1] = '\n';
    WriteFile(handle, buffer, (DWORD)length, &written, NULL);
}

static int report_test_failure(void) {
    if (g_test_failure_message[0]) {
        OutputDebugStringW(g_test_failure_message);
        OutputDebugStringW(L"\r\n");
        write_test_message_to_stdout(g_test_failure_message);
    }
    return 1;
}

static BOOL test_commit_message_ctrl_backspace_char_variant(WPARAM follow_up_char) {
    HWND hwnd;
    WNDPROC original_proc;
    BYTE keyboard_state[256];
    BYTE clear_keyboard_state[256];
    wchar_t text[64];
    DWORD start = 0;
    DWORD end = 0;
    BOOL ok = FALSE;

    hwnd = CreateWindowExW(0, WC_EDITW, L"", ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL,
                           0, 0, 0, 0, NULL, NULL, g_instance, NULL);
    if (!test_assert_true(hwnd != NULL, L"Unable to create test edit control.")) {
        return FALSE;
    }

    original_proc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)commit_message_edit_proc);
    g_commit_message_edit_prev_proc = original_proc;

    ZeroMemory(keyboard_state, sizeof(keyboard_state));
    ZeroMemory(clear_keyboard_state, sizeof(clear_keyboard_state));
    keyboard_state[VK_CONTROL] = 0x80;

    if (!test_assert_true(SetWindowTextW(hwnd, L"Alpha Beta") != 0, L"Unable to seed test text.")) {
        goto cleanup;
    }

    SendMessageW(hwnd, EM_SETSEL, 10, 10);
    if (!test_assert_true(SetKeyboardState(keyboard_state) != 0, L"Unable to set keyboard state for test.")) {
        goto cleanup;
    }

    SendMessageW(hwnd, WM_KEYDOWN, VK_BACK, 0);
    SendMessageW(hwnd, WM_CHAR, follow_up_char, 0);
    SetKeyboardState(clear_keyboard_state);

    GetWindowTextW(hwnd, text, ARRAYSIZE(text));
    SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    if (!test_assert_true(wcscmp(text, L"Alpha ") == 0, L"Ctrl+Backspace regression: unexpected text after deletion.")) {
        goto cleanup;
    }
    if (!test_assert_true(start == 6 && end == 6, L"Ctrl+Backspace regression: caret was not restored to the expected position.")) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    RemovePropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)original_proc);
    DestroyWindow(hwnd);
    return ok;
}

static BOOL test_commit_message_ctrl_backspace_repro_and_fix(void) {
    return test_commit_message_ctrl_backspace_char_variant(0x17)
        && test_commit_message_ctrl_backspace_char_variant(L'\b')
        && test_commit_message_ctrl_backspace_char_variant(0x7f);
}

typedef struct {
    HWND button;
    int command_count;
    int last_notify_code;
} CommitToggleButtonTestState;

static LRESULT CALLBACK whole_project_button_test_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitToggleButtonTestState* state = (CommitToggleButtonTestState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_COMMAND:
        if (state) {
            state->command_count += 1;
            state->last_notify_code = HIWORD(w_param);
        }
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL test_commit_toggle_button_click_notifications(void) {
    WNDCLASSW wc;
    HWND hwnd;
    CommitToggleButtonTestState state;
    HWND button;

    ZeroMemory(&state, sizeof(state));
    register_commit_toggle_button_class();

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = whole_project_button_test_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeWholeProjectButtonTest";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, wc.lpszClassName, L"gitPrime Whole Project Test", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 320, 200, NULL, NULL, g_instance, &state);
    if (!hwnd) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: failed to create host window.");
        return FALSE;
    }

    button = CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"Whole Project", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 10, 140, 28, hwnd, (HMENU)IDC_COMMIT_SHOW_PROJECT_ON, g_instance, NULL);
    if (!button) {
        DestroyWindow(hwnd);
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: failed to create button.");
        return FALSE;
    }

    state.button = button;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SendMessageW(button, BM_SETCHECK, BST_UNCHECKED, 0);
    SendMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 10));

    if (SendMessageW(button, BM_GETCHECK, 0, 0) != BST_CHECKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: mouse down did not toggle the check state on.");
        DestroyWindow(hwnd);
        return FALSE;
    }
    SendMessageW(button, WM_LBUTTONUP, 0, MAKELPARAM(300, 300));
    if (SendMessageW(button, BM_GETCHECK, 0, 0) != BST_CHECKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: mouse up outside changed the toggle state.");
        DestroyWindow(hwnd);
        return FALSE;
    }
    SendMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 10));

    if (SendMessageW(button, BM_GETCHECK, 0, 0) != BST_UNCHECKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: second mouse down did not toggle the check state off.");
        DestroyWindow(hwnd);
        return FALSE;
    }

    if (state.command_count < 2 || state.last_notify_code != BN_CLICKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: toggle did not notify the parent.");
        DestroyWindow(hwnd);
        return FALSE;
    }

    DestroyWindow(hwnd);
    return TRUE;
}

static int color_brightness(COLORREF color) {
    return (int)GetRValue(color) + (int)GetGValue(color) + (int)GetBValue(color);
}

static COLORREF sample_commit_toggle_pixel(HWND button, BOOL checked, int x, int y) {
    HDC screen_dc;
    HDC mem_dc;
    HBITMAP bitmap;
    HGDIOBJ old_bitmap;
    RECT rc;
    COLORREF color;

    GetClientRect(button, &rc);
    if (x < 0 || y < 0 || x >= rc.right || y >= rc.bottom) {
        return CLR_INVALID;
    }

    screen_dc = GetDC(NULL);
    if (!screen_dc) {
        return CLR_INVALID;
    }
    mem_dc = CreateCompatibleDC(screen_dc);
    bitmap = mem_dc ? CreateCompatibleBitmap(screen_dc, rc.right, rc.bottom) : NULL;
    ReleaseDC(NULL, screen_dc);
    if (!mem_dc || !bitmap) {
        if (bitmap) {
            DeleteObject(bitmap);
        }
        if (mem_dc) {
            DeleteDC(mem_dc);
        }
        return CLR_INVALID;
    }

    old_bitmap = SelectObject(mem_dc, bitmap);
    SendMessageW(button, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    draw_commit_toggle_button(button, mem_dc);
    color = GetPixel(mem_dc, x, y);
    SelectObject(mem_dc, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(mem_dc);
    return color;
}

static BOOL test_commit_toggle_on_state_brightness(void) {
    typedef struct {
        int control_id;
        const wchar_t* label;
    } ToggleBrightnessCase;
    static const ToggleBrightnessCase cases[] = {
        { IDC_COMMIT_NEW_BRANCH_ON, L"New Branch" },
        { IDC_COMMIT_AMEND_ON, L"Amend Last" },
        { IDC_COMMIT_SHOW_PROJECT_ON, L"Whole Project" }
    };
    wchar_t report[512];
    WNDCLASSW wc;
    HWND host = NULL;
    BOOL ok = FALSE;
    size_t i;

    register_commit_toggle_button_class();

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitToggleBrightnessTest";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: failed to register host class.");
        return FALSE;
    }

    host = CreateWindowExW(0, wc.lpszClassName, L"gitPrime Commit Toggle Brightness Test", WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT, 320, 200, NULL, NULL, g_instance, NULL);
    if (!host) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: failed to create host window.");
        return FALSE;
    }

    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        HWND button;
        RECT rc;
        COLORREF off_fill;
        COLORREF off_border;
        COLORREF on_fill;
        COLORREF on_border;
        COLORREF hover_fill;
        COLORREF focused_fill;
        COLORREF focused_off_fill;
        BOOL focus_applied;
        int fill_delta;
        int border_delta;
        int sample_y;

        button = CreateWindowExW(0, L"gitPrimeCommitToggleButton", cases[i].label, WS_CHILD | WS_TABSTOP,
                                 0, 0, 120, 28, host, (HMENU)(INT_PTR)cases[i].control_id, g_instance, NULL);
        if (!button) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: failed to create toggle button.");
            goto cleanup;
        }

        GetClientRect(button, &rc);
        sample_y = rc.bottom / 2;
        off_fill = sample_commit_toggle_pixel(button, BST_UNCHECKED, 4, sample_y);
        off_border = sample_commit_toggle_pixel(button, BST_UNCHECKED, 1, sample_y);
        on_fill = sample_commit_toggle_pixel(button, BST_CHECKED, 4, sample_y);
        on_border = sample_commit_toggle_pixel(button, BST_CHECKED, 1, sample_y);
        SetPropW(button, L"gitPrimeNightHover", (HANDLE)1);
        hover_fill = sample_commit_toggle_pixel(button, BST_CHECKED, 4, sample_y);
        RemovePropW(button, L"gitPrimeNightHover");
        SetFocus(button);
        focus_applied = (GetFocus() == button);
        focused_off_fill = sample_commit_toggle_pixel(button, BST_UNCHECKED, 4, sample_y);
        focused_fill = sample_commit_toggle_pixel(button, BST_CHECKED, 4, sample_y);
        DestroyWindow(button);

        if (off_fill == CLR_INVALID || off_border == CLR_INVALID || on_fill == CLR_INVALID || on_border == CLR_INVALID
            || hover_fill == CLR_INVALID || focused_fill == CLR_INVALID || focused_off_fill == CLR_INVALID) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: unable to sample rendered button pixels.");
            goto cleanup;
        }

        fill_delta = color_brightness(on_fill) - color_brightness(off_fill);
        border_delta = color_brightness(on_border) - color_brightness(off_border);

        StringCchPrintfW(report, ARRAYSIZE(report),
                         L"Toggle render: %s off fill %u/%u/%u border %u/%u/%u -> on fill %u/%u/%u border %u/%u/%u (fill +%d, border +%d) hover-on fill %u/%u/%u focus-on fill %u/%u/%u focus-off fill %u/%u/%u focus applied %d\n",
                         cases[i].label,
                         (unsigned)GetRValue(off_fill), (unsigned)GetGValue(off_fill), (unsigned)GetBValue(off_fill),
                         (unsigned)GetRValue(off_border), (unsigned)GetGValue(off_border), (unsigned)GetBValue(off_border),
                         (unsigned)GetRValue(on_fill), (unsigned)GetGValue(on_fill), (unsigned)GetBValue(on_fill),
                         (unsigned)GetRValue(on_border), (unsigned)GetGValue(on_border), (unsigned)GetBValue(on_border),
                         fill_delta, border_delta,
                         (unsigned)GetRValue(hover_fill), (unsigned)GetGValue(hover_fill), (unsigned)GetBValue(hover_fill),
                         (unsigned)GetRValue(focused_fill), (unsigned)GetGValue(focused_fill), (unsigned)GetBValue(focused_fill),
                         (unsigned)GetRValue(focused_off_fill), (unsigned)GetGValue(focused_off_fill), (unsigned)GetBValue(focused_off_fill),
                         focus_applied ? 1 : 0);
        write_test_message_to_stdout(report);

        if (!focus_applied) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: unable to give the test toggle keyboard focus.");
            goto cleanup;
        }
        if (focused_off_fill != off_fill) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: a focused, toggled-off toggle kept a brighter fill than its idle tone.");
            goto cleanup;
        }

        if (fill_delta < 48) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: toggled-on fill is not clearly brighter than the toggled-off fill.");
            goto cleanup;
        }
        if (border_delta < 200) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: toggled-on outline is not clearly brighter than the toggled-off outline.");
            goto cleanup;
        }
        if (hover_fill != on_fill) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: hovering a toggled-on toggle dulled its fill.");
            goto cleanup;
        }
        if (focused_fill != on_fill) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: focusing a toggled-on toggle dulled its fill.");
            goto cleanup;
        }
    }

    ok = TRUE;

cleanup:
    DestroyWindow(host);
    return ok;
}

static BOOL test_log_message_text_tone(void) {
    LogWindowState state;
    CommitEntry tip;
    CommitEntry other;
    int tip_brightness;
    int other_brightness;
    int previous_brightness;

    ZeroMemory(&state, sizeof(state));
    ZeroMemory(&tip, sizeof(tip));
    ZeroMemory(&other, sizeof(other));
    StringCchCopyW(state.current_branch, ARRAYSIZE(state.current_branch), L"main");
    StringCchCopyW(tip.refs, ARRAYSIZE(tip.refs), L"HEAD -> main, origin/main");
    StringCchCopyW(other.refs, ARRAYSIZE(other.refs), L"origin/feature");

    if (log_entry_message_color(&state, &tip) != g_commit_tip_subject_color) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: current-branch tip lost its bright message tone.");
        return FALSE;
    }
    if (log_entry_message_color(&state, &other) != g_log_message_text_color) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: non-tip message did not use the dimmed tone.");
        return FALSE;
    }

    tip_brightness = color_brightness(g_commit_tip_subject_color);
    other_brightness = color_brightness(g_log_message_text_color);
    previous_brightness = color_brightness(NIGHT_PRIMARY);
    if (other_brightness >= previous_brightness) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: message tone was not dimmed below the previous primary tone.");
        return FALSE;
    }
    if (other_brightness >= tip_brightness) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: message tone is not dimmer than the brightened current-branch tip.");
        return FALSE;
    }

    {
        wchar_t report[256];
        StringCchPrintfW(report, ARRAYSIZE(report),
                         L"Log message tone: tip %u/%u/%u, other %u/%u/%u (previous %u/%u/%u)\n",
                         (unsigned)GetRValue(g_commit_tip_subject_color), (unsigned)GetGValue(g_commit_tip_subject_color), (unsigned)GetBValue(g_commit_tip_subject_color),
                         (unsigned)GetRValue(g_log_message_text_color), (unsigned)GetGValue(g_log_message_text_color), (unsigned)GetBValue(g_log_message_text_color),
                         (unsigned)GetRValue(NIGHT_PRIMARY), (unsigned)GetGValue(NIGHT_PRIMARY), (unsigned)GetBValue(NIGHT_PRIMARY));
        write_test_message_to_stdout(report);
    }
    return TRUE;
}

static BOOL test_log_date_field(void) {
    wchar_t formatted[32];

    format_log_date_day_month_year(L"2026-09-17", formatted, ARRAYSIZE(formatted));
    if (wcscmp(formatted, L"17-09-2026") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log date test: date was not formatted as day-month-year.");
        return FALSE;
    }
    if (color_brightness(g_log_date_day_text_color) <= color_brightness(g_commit_tertiary_text_color)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log date test: the day number is not brighter than the rest of the date.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_log_time_field(void) {
    wchar_t formatted[32];

    format_log_time_ampm(L"2026-09-17T15:04:05+08:00", formatted, ARRAYSIZE(formatted));
    if (wcscmp(formatted, L"3:04 PM") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: afternoon time was not formatted as hour:minute PM.");
        return FALSE;
    }
    format_log_time_ampm(L"2026-09-17T00:05:00+08:00", formatted, ARRAYSIZE(formatted));
    if (wcscmp(formatted, L"12:05 AM") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: midnight hour was not formatted as 12 AM.");
        return FALSE;
    }
    if (log_metadata_highlight_color(FALSE) != g_log_date_day_text_color) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: the hour and AM/PM tone no longer matches the date day-number accent.");
        return FALSE;
    }
    if (color_brightness(log_metadata_highlight_color(FALSE)) <= color_brightness(log_metadata_text_color(g_commit_tertiary_text_color, FALSE))) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: the hour and AM/PM tone is not brighter than the dimmed minutes.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_commit_placeholder_name_split(void) {
    CommitListRow row;

    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"Loading...");
    if (!commit_row_is_placeholder(&row)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a Loading row is not recognised as a placeholder.");
        return FALSE;
    }
    if (commit_row_name_stem_chars(&row, row.text[0]) != (int)wcslen(L"Loading...")) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the trailing dot of a Loading row is still split off as a file extension.");
        return FALSE;
    }

    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"Loading working tree...");
    if (!commit_row_is_placeholder(&row) || commit_row_name_stem_chars(&row, row.text[0]) != (int)wcslen(row.text[0])) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the loading working tree row is still split as a file name.");
        return FALSE;
    }

    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"No file changes.");
    if (!commit_row_is_placeholder(&row) || commit_row_name_stem_chars(&row, row.text[0]) != (int)wcslen(row.text[0])) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the no file changes row is still split as a file name.");
        return FALSE;
    }

    /* Real file rows keep their two-tone stem and extension. */
    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"src/main.c");
    row.l_param = (LPARAM)L"src/main.c";
    if (commit_row_is_placeholder(&row)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a real file row is treated as a placeholder.");
        return FALSE;
    }
    if (commit_row_name_stem_chars(&row, L"main.c") != 4) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the file extension split for real rows changed.");
        return FALSE;
    }
    /* A dot with nothing after it is punctuation, not an extension. */
    if (commit_row_name_stem_chars(&row, L"notes.") != (int)wcslen(L"notes.")) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a trailing dot is still split off as a file extension.");
        return FALSE;
    }
    if (commit_row_name_stem_chars(&row, L".gitignore") != (int)wcslen(L".gitignore")) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a leading dot is treated as a file extension.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_log_selected_row_metadata_brightness(void) {
    struct {
        const wchar_t* field;
        COLORREF base;
    } cases[] = {
        { L"time", g_commit_tertiary_text_color },
        { L"time hour and AM/PM", g_log_date_day_text_color },
        { L"date", g_commit_tertiary_text_color },
        { L"date day number", g_log_date_day_text_color },
        { L"author", g_commit_tertiary_text_color }
    };
    int normal_brightness;
    int selected_brightness;
    int surface_brightness = color_brightness(g_commit_row_selected_color);
    size_t i;

    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        COLORREF normal = log_metadata_text_color(cases[i].base, FALSE);
        COLORREF selected = log_metadata_text_color(cases[i].base, TRUE);

        if (normal != cases[i].base) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Log selected row test: the unselected %s tone no longer matches its base colour.", cases[i].field);
            return FALSE;
        }
        normal_brightness = color_brightness(normal);
        selected_brightness = color_brightness(selected);
        if (selected_brightness != normal_brightness * LOG_SELECTED_ROW_METADATA_PERCENT / 100) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Log selected row test: the selected %s tone is not %d%% of its normal brightness.", cases[i].field, LOG_SELECTED_ROW_METADATA_PERCENT);
            return FALSE;
        }
        if (selected_brightness <= surface_brightness) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Log selected row test: the selected %s tone does not stand out from the selected row surface.", cases[i].field);
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL test_dark_surface_hierarchy(void) {
    int window_brightness = color_brightness(g_commit_background_color);

    if (color_brightness(g_commit_panel_color) >= window_brightness
        || color_brightness(g_commit_header_bg_color) >= window_brightness
        || color_brightness(g_commit_filter_idle_color) >= window_brightness
        || color_brightness(g_commit_button_submit_normal_color) >= window_brightness
        || color_brightness(g_commit_button_toggle_normal_color) >= window_brightness
        || color_brightness(g_commit_button_default_normal_color) >= window_brightness) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Dark surface hierarchy test: a box or control background is not darker than the page background.");
        return FALSE;
    }
    if (color_brightness(g_commit_row_selected_color) <= color_brightness(g_commit_panel_color)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Dark surface hierarchy test: selected rows no longer stand out from the dark panel background.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_repo_window_titles(void) {
    struct {
        const wchar_t* repo_root;
        const wchar_t* page;
        const wchar_t* expected;
    } cases[] = {
        { L"C:\\Luke\\Src\\OC", L"Log", L"OC - Log" },
        { L"C:\\Luke\\Src\\OC", L"Commit", L"OC - Commit" },
        { L"C:\\Luke\\Src\\OC\\", L"Log", L"OC - Log" },
        { L"C:\\Luke\\Src\\OC\\Nested", L"Log", L"Nested - Log" }
    };
    wchar_t title[MAX_PATH + 32];
    size_t i;

    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        title[0] = L'\0';
        build_repo_window_title(cases[i].repo_root, cases[i].page, title, ARRAYSIZE(title));
        if (wcscmp(title, cases[i].expected) != 0) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Window title test: expected '%s' for '%s' but got '%s'.",
                             cases[i].expected, cases[i].repo_root, title);
            return FALSE;
        }
    }
    return TRUE;
}

static LRESULT CALLBACK creation_title_test_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    if (message == WM_NCCREATE) {
        return apply_creation_window_title(hwnd, l_param);
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL test_window_caption_from_creation(void) {
    WNDCLASSW wc;
    HWND hwnd;
    wchar_t title[MAX_PATH + 32];
    wchar_t actual[256];
    wchar_t report[512];

    title[0] = L'\0';
    build_repo_window_title(L"C:\\Luke\\Src\\OC", L"Log", title, ARRAYSIZE(title));

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = creation_title_test_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCreationTitleTest";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Window caption test: failed to register the test class.");
        return FALSE;
    }

    hwnd = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 300, 200, NULL, NULL, g_instance, NULL);
    if (!hwnd) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Window caption test: failed to create the test window.");
        return FALSE;
    }

    actual[0] = L'\0';
    GetWindowTextW(hwnd, actual, ARRAYSIZE(actual));
    DestroyWindow(hwnd);

    if (wcscmp(actual, title) != 0) {
        StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                         L"Window caption test: requested '%s' but the frame reported '%s'.", title, actual);
        return FALSE;
    }

    StringCchPrintfW(report, ARRAYSIZE(report), L"Window caption: frame reports '%s'\n", actual);
    write_test_message_to_stdout(report);
    return TRUE;
}

static BOOL test_unquote_git_status_paths(void) {
    wchar_t output[512];

    if (!unquote_git_status_path(L"plain/path.txt", output, ARRAYSIZE(output))
        || wcscmp(output, L"plain/path.txt") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Git status path test: plain path changed.");
        return FALSE;
    }

    if (!unquote_git_status_path(L"\"folder/space name.txt\"", output, ARRAYSIZE(output))
        || wcscmp(output, L"folder/space name.txt") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Git status path test: quoted path kept quotes.");
        return FALSE;
    }

    if (!unquote_git_status_path(L"\"folder/Adori \\342\\200\\234Dec\\342\\200\\235.txt\"", output, ARRAYSIZE(output))
        || wcscmp(output, L"folder/Adori \x201c" L"Dec\x201d" L".txt") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Git status path test: UTF-8 octal escapes were not decoded.");
        return FALSE;
    }

    return TRUE;
}

static BOOL register_log_window_test_classes(void) {
    WNDCLASSW wc;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = commit_changes_header_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitChangesHeader";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return FALSE;
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = commit_changes_view_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitChangesView";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return FALSE;
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = log_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeLogWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return FALSE;
    }

    return TRUE;
}

/* Height of a child inside the log window, in the parent's coordinates. */
static int log_test_child_height(HWND parent, HWND child) {
    RECT rect;

    if (!parent || !child || !GetWindowRect(child, &rect)) {
        return -1;
    }
    MapWindowPoints(NULL, parent, (POINT*)&rect, 2);
    return rect.bottom - rect.top;
}

static void test_fill_log_change_rows(LogWindowState* state, int row_count) {
    CommitWindowState* changes = state ? state->changes_state : NULL;
    int i;

    if (!changes) {
        return;
    }
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    changes->suppress_file_list_invalidate = FALSE;
    for (i = 0; i < row_count; ++i) {
        commit_list_insert_row(changes, L"src/example_file.c", 0);
    }
}

static void test_set_log_changes_message(LogWindowState* state, const wchar_t* text) {
    CommitWindowState* changes = state ? state->changes_state : NULL;
    int row;

    if (!changes) {
        return;
    }
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    changes->suppress_file_list_invalidate = FALSE;
    row = commit_list_insert_row(changes, text, 0);
    if (row >= 0) {
        commit_list_set_text(changes, row, 2, L"");
    }
}

/* The Show Log changes pane always keeps the height the user gave it. A log entry that is
   still loading used to look like "this commit has no changes" and collapse the pane, and an
   entry that really had no changes still collapsed it; both left the file list a sliver you
   had to scroll through one row at a time. The pane must never resize under the pointer. */
static BOOL test_log_changes_pane_keeps_height(void) {
    HWND hwnd;
    LogWindowState* state;
    CommitWindowState* changes;
    int loaded_pane;
    int loaded_view;
    int pane;
    int view;
    BOOL ok = FALSE;

    if (!test_assert_true(register_log_window_test_classes(), L"Log changes pane test: failed to register the log window classes.")) {
        return FALSE;
    }

    state = (LogWindowState*)calloc(1, sizeof(LogWindowState));
    if (!test_assert_true(state != NULL, L"Log changes pane test: out of memory.")) {
        return FALSE;
    }
    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), L"C:\\gitPrime\\log-changes-pane-test");

    hwnd = CreateWindowExW(0, L"gitPrimeLogWindow", L"gitPrime Log Changes Pane Test", WS_OVERLAPPEDWINDOW,
                           0, 0, 1100, 720, NULL, NULL, g_instance, state);
    if (!hwnd || !state->changes_state || !state->changes_state->file_list) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log changes pane test: failed to create the log window.");
        if (hwnd) {
            DestroyWindow(hwnd);
        }
        return FALSE;
    }

    changes = state->changes_state;
    state->changes_height = 300;
    layout_log_window(state);

    test_fill_log_change_rows(state, 40);
    finish_log_changes_load(state);
    loaded_pane = log_test_child_height(hwnd, state->changes_group);
    loaded_view = log_test_child_height(hwnd, changes->file_list);
    if (!test_assert_true(loaded_pane == 300, L"Log changes pane test: the pane did not take the requested height.")) {
        goto cleanup;
    }
    if (!test_assert_true(loaded_view > 100, L"Log changes pane test: the changes list was left as a strip while rows were loaded.")) {
        goto cleanup;
    }

    SetScrollPos(changes->file_list, SB_VERT, 40, TRUE);
    show_log_changes_loading(state, 1, L"Loading...");
    layout_log_window(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: the pane shrank while the next log entry was loading.")) {
        goto cleanup;
    }
    if (!test_assert_true(log_test_child_height(hwnd, changes->file_list) == loaded_view,
                          L"Log changes pane test: the changes list shrank while the next log entry was loading.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetScrollPos(changes->file_list, SB_VERT) == 0,
                          L"Log changes pane test: the changes list kept the previous log entry's scroll offset.")) {
        goto cleanup;
    }

    test_fill_log_change_rows(state, 6);
    finish_log_changes_load(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: loaded rows resized the pane.")) {
        goto cleanup;
    }
    if (!test_assert_true((GetWindowLongPtrW(state->changes_header, GWL_STYLE) & WS_VISIBLE) != 0,
                          L"Log changes pane test: the changes header stayed hidden after rows loaded.")) {
        goto cleanup;
    }

    test_set_log_changes_message(state, L"No file changes.");
    finish_log_changes_load(state);
    pane = log_test_child_height(hwnd, state->changes_group);
    view = log_test_child_height(hwnd, changes->file_list);
    if (!test_assert_true(pane == loaded_pane, L"Log changes pane test: an empty commit resized the pane.")) {
        goto cleanup;
    }
    if (!test_assert_true(view == loaded_view, L"Log changes pane test: an empty commit resized the changes list.")) {
        goto cleanup;
    }
    if (!test_assert_true((GetWindowLongPtrW(state->changes_header, GWL_STYLE) & WS_VISIBLE) != 0,
                          L"Log changes pane test: the changes header was hidden for an empty commit.")) {
        goto cleanup;
    }

    show_log_changes_loading(state, 2, L"Loading...");
    layout_log_window(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: the pane resized after an empty commit.")) {
        goto cleanup;
    }
    if (!test_assert_true(log_test_child_height(hwnd, changes->file_list) == loaded_view,
                          L"Log changes pane test: the changes list resized after an empty commit.")) {
        goto cleanup;
    }

    test_fill_log_change_rows(state, 40);
    finish_log_changes_load(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: the pane did not keep its height across a second log entry.")) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    DestroyWindow(hwnd);
    return ok;
}

/* The working tree row's context menu is the only place the log window offers its commit
   action, and that action leads the menu. The working tree commit icon has to read green
   (the TortoiseGit commit tone) instead of the old orange, and a working Fetch entry has to
   sit directly under it carrying the TortoiseGit fetch arrow. */
static BOOL test_log_worktree_context_menu(void) {
    LogWindowState state;
    HMENU menu;
    MENUITEMINFOW item;
    DIBSECTION dib;
    wchar_t text[64];
    int green_pixels = 0;
    int orange_pixels = 0;
    int pixel_count;
    int i;
    BOOL ok = FALSE;

    ZeroMemory(&state, sizeof(state));
    state.selected_index = -2;

    menu = CreatePopupMenu();
    if (!test_assert_true(menu != NULL, L"Log working tree menu test: unable to create the context menu.")) {
        return FALSE;
    }
    build_log_context_menu(&state, menu);

    if (!test_assert_true(GetMenuItemCount(menu) == 4,
                          L"Log working tree menu test: the working tree menu is not Commit, Fetch, a separator and Refresh.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuStringW(menu, 0, text, ARRAYSIZE(text), MF_BYPOSITION) > 0 && wcscmp(text, L"Commit") == 0,
                          L"Log working tree menu test: the working tree menu does not lead with Commit.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuStringW(menu, 1, text, ARRAYSIZE(text), MF_BYPOSITION) > 0 && wcscmp(text, L"Fetch") == 0,
                          L"Log working tree menu test: Fetch is not sitting directly under Commit.")) {
        goto cleanup;
    }
    if (!test_assert_true((GetMenuState(menu, 2, MF_BYPOSITION) & MF_SEPARATOR) != 0,
                          L"Log working tree menu test: the separator under Fetch went missing.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuStringW(menu, 3, text, ARRAYSIZE(text), MF_BYPOSITION) > 0 && wcscmp(text, L"Refresh") == 0,
                          L"Log working tree menu test: Refresh no longer closes the working tree menu.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuItemID(menu, 0) == ID_LOG_CONTEXT_COMMIT && GetMenuItemID(menu, 1) == ID_LOG_CONTEXT_FETCH,
                          L"Log working tree menu test: the working tree menu commands are not wired to Commit and Fetch.")) {
        goto cleanup;
    }

    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_BITMAP;
    if (!test_assert_true(GetMenuItemInfoW(menu, 1, TRUE, &item) && item.hbmpItem != NULL,
                          L"Log working tree menu test: Fetch has no icon.")) {
        goto cleanup;
    }
    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_BITMAP;
    if (!test_assert_true(GetMenuItemInfoW(menu, 0, TRUE, &item) && item.hbmpItem != NULL,
                          L"Log working tree menu test: Commit has no icon.")) {
        goto cleanup;
    }

    ZeroMemory(&dib, sizeof(dib));
    if (!test_assert_true(GetObjectW(item.hbmpItem, sizeof(dib), &dib) == (int)sizeof(dib) && dib.dsBm.bmBits != NULL,
                          L"Log working tree menu test: unable to read the commit menu icon pixels.")) {
        goto cleanup;
    }
    pixel_count = dib.dsBm.bmWidth * dib.dsBm.bmHeight;
    for (i = 0; i < pixel_count; ++i) {
        DWORD pixel = ((DWORD*)dib.dsBm.bmBits)[i];
        int alpha = (int)(pixel >> 24);
        int red = (int)((pixel >> 16) & 0xFF);
        int green = (int)((pixel >> 8) & 0xFF);
        int blue = (int)(pixel & 0xFF);

        if (alpha < 40) {
            continue;
        }
        if (green > red + 20 && green > blue + 20) {
            ++green_pixels;
        } else if (red > green + 20 && red > blue + 20) {
            ++orange_pixels;
        }
    }
    if (!test_assert_true(green_pixels > 0 && green_pixels > orange_pixels * 4,
                          L"Log working tree menu test: the commit icon is not the green TortoiseGit tone.")) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    DestroyMenu(menu);
    return ok;
}

static int run_tests(void) {
    g_test_failure_message[0] = L'\0';
    if (!test_commit_message_ctrl_backspace_repro_and_fix()) {
        return report_test_failure();
    }
    if (!test_commit_toggle_button_click_notifications()) {
        return report_test_failure();
    }
    if (!test_commit_toggle_on_state_brightness()) {
        return report_test_failure();
    }
    if (!test_log_message_text_tone()) {
        return report_test_failure();
    }
    if (!test_log_date_field()) {
        return report_test_failure();
    }
    if (!test_log_time_field()) {
        return report_test_failure();
    }
    if (!test_commit_placeholder_name_split()) {
        return report_test_failure();
    }
    if (!test_log_selected_row_metadata_brightness()) {
        return report_test_failure();
    }
    if (!test_dark_surface_hierarchy()) {
        return report_test_failure();
    }
    if (!test_repo_window_titles()) {
        return report_test_failure();
    }
    if (!test_window_caption_from_creation()) {
        return report_test_failure();
    }
    if (!test_unquote_git_status_paths()) {
        return report_test_failure();
    }
    if (!test_log_changes_pane_keeps_height()) {
        return report_test_failure();
    }
    if (!test_log_worktree_context_menu()) {
        return report_test_failure();
    }
    if (!run_diff_engine_tests()) {
        return report_test_failure();
    }
    return 0;
}
