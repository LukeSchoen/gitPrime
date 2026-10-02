static int run_window_loop(void) {
    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        if (message.message == WM_KEYDOWN && (message.wParam == VK_ESCAPE || message.wParam == VK_F5 || message.wParam == VK_RETURN)) {
            HWND focus = GetFocus();
            HWND root = focus ? GetAncestor(focus, GA_ROOT) : NULL;
            wchar_t class_name[64];
            class_name[0] = L'\0';
            if (root) {
                GetClassNameW(root, class_name, ARRAYSIZE(class_name));
            }
            if (root && _wcsicmp(class_name, L"gitPrimeCloneWindow") == 0 && (message.wParam == VK_ESCAPE || message.wParam == VK_RETURN)) {
                handle_clone_global_hotkey(root, message.wParam);
                continue;
            }
            if (root && _wcsicmp(class_name, L"gitPrimeCommitWindow") == 0 && (message.wParam == VK_ESCAPE || message.wParam == VK_F5)) {
                handle_commit_global_hotkey(root, message.wParam);
                continue;
            }
            if (root && _wcsicmp(class_name, L"gitPrimeLogWindow") == 0 && (message.wParam == VK_ESCAPE || message.wParam == VK_F5)) {
                handle_log_global_hotkey(root, message.wParam);
                continue;
            }
            if (root && _wcsicmp(class_name, L"gitPrimeDiffWindow") == 0 && message.wParam == VK_ESCAPE) {
                DestroyWindow(root);
                continue;
            }
            if (root && _wcsicmp(class_name, L"gitPrimeDiffWindow") == 0 && message.wParam == VK_F5) {
                PostMessageW(root, DIFF_MSG_RELOAD, 0, 0);
                continue;
            }
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}

static void handle_commit_global_hotkey(HWND target, WPARAM key) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(target, GWLP_USERDATA);
    if (!state) {
        return;
    }
    if (key == VK_ESCAPE) {
        DestroyWindow(target);
    } else if (key == VK_F5) {
        state->refresh_flash_pending = TRUE;
        refresh_commit_status(state);
    }
}

static void handle_clone_global_hotkey(HWND target, WPARAM key) {
    CloneWindowState* state = (CloneWindowState*)GetWindowLongPtrW(target, GWLP_USERDATA);
    if (key == VK_ESCAPE) {
        DestroyWindow(target);
    } else if (key == VK_RETURN && state && IsWindowEnabled(GetDlgItem(target, IDC_CLONE_SUBMIT))) {
        if (perform_clone(state)) {
            DestroyWindow(target);
        }
    }
}

static void handle_log_global_hotkey(HWND target, WPARAM key) {
    LogWindowState* state = (LogWindowState*)GetWindowLongPtrW(target, GWLP_USERDATA);
    if (!state) {
        return;
    }
    if (key == VK_ESCAPE) {
        DestroyWindow(target);
    } else if (key == VK_F5) {
        load_log_entries(state);
    }
}
