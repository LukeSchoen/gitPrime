static BOOL confirm_selected_log_operation(LogWindowState* state, const wchar_t* action, wchar_t* selected_hash, size_t selected_hash_count) {
    wchar_t short_hash[16];
    wchar_t message[1024];
    CommitEntry* entry;

    if (!state || state->selected_index < 0 || (size_t)state->selected_index >= state->commit_count) {
        return FALSE;
    }
    entry = &state->commits[state->selected_index];
    StringCchCopyW(selected_hash, selected_hash_count, entry->hash);
    StringCchCopyNW(short_hash, ARRAYSIZE(short_hash), entry->hash, 8);
    short_hash[8] = L'\0';
    StringCchPrintfW(message, ARRAYSIZE(message), L"%s\r\n\r\n%s  %s\r\n\r\nThis can change repository history or working tree files.", action, short_hash, entry->subject);
    return MessageBoxW(state->hwnd, message, APP_TITLE, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

/* Builds the log window's context menu for the current selection. Kept apart from the
   tracking call so the smoke test can inspect the same menu the user sees. */
static void build_log_context_menu(LogWindowState* state, HMENU menu) {
    BOOL selected_worktree;
    BOOL selected_commit;
    BOOL selected_commit_has_branch;

    if (!state || !menu) {
        return;
    }
    selected_worktree = (state->selected_index == -2);
    selected_commit = (state->selected_index >= 0 && (size_t)state->selected_index < state->commit_count);
    selected_commit_has_branch = selected_commit && log_commit_has_local_branch(&state->commits[state->selected_index]);

    if (selected_worktree) {
        append_icon_menu_item(menu, ID_LOG_CONTEXT_COMMIT, L"Commit", MF_STRING, get_app_menu_bitmap(&g_menu_commit_bitmap, L"icons\\commit.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_FETCH, L"Fetch", MF_STRING, get_app_menu_bitmap(&g_menu_fetch_bitmap, L"icons\\fetch.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    if (selected_commit_has_branch) {
        append_icon_menu_item(menu, ID_LOG_CONTEXT_PUSH, L"Push", MF_STRING, get_app_menu_bitmap(&g_menu_push_bitmap, L"icons\\push.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_PULL, L"Pull", MF_STRING, get_app_menu_bitmap(&g_menu_pull_bitmap, L"icons\\pull.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_SWITCH, L"Switch...", MF_STRING, get_app_menu_bitmap(&g_menu_switch_bitmap, L"icons\\switch.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_DELETE_BRANCH, L"Delete branch", MF_STRING, get_app_menu_bitmap(&g_menu_reset_bitmap, L"icons\\reset.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    if (selected_commit) {
        append_icon_menu_item(menu, ID_LOG_CONTEXT_COMPARE_WORKTREE, L"Compare with Working Tree", MF_STRING, get_app_menu_bitmap(&g_menu_compare_bitmap, L"icons\\compare.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_RESET_TO, L"Reset here", MF_STRING, get_app_menu_bitmap(&g_menu_reset_bitmap, L"icons\\reset.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_REBASE_ONTO, L"rebase here", MF_STRING, get_app_menu_bitmap(&g_menu_rebase_bitmap, L"icons\\rebase.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_CREATE_BRANCH, L"Create branch here", MF_STRING, get_app_menu_bitmap(&g_menu_switch_bitmap, L"icons\\switch.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    append_icon_menu_item(menu, ID_LOG_CONTEXT_REFRESH, L"Refresh", MF_STRING, get_app_menu_bitmap(&g_menu_refresh_bitmap, L"icons\\refresh.ico"));
}

static void show_log_context_menu(LogWindowState* state, int x, int y) {
    HMENU menu;
    UINT command;
    BOOL selected_commit;

    if (!state) {
        return;
    }
    menu = CreatePopupMenu();
    if (!menu) {
        return;
    }
    selected_commit = (state->selected_index >= 0 && (size_t)state->selected_index < state->commit_count);
    build_log_context_menu(state, menu);

    SetForegroundWindow(state->hwnd);
    command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, state->hwnd, NULL);
    DestroyMenu(menu);
    PostMessageW(state->hwnd, WM_NULL, 0, 0);

    if (command == ID_LOG_CONTEXT_COMMIT) {
        HWND owner = state->hwnd;
        show_commit_window_owned(state->repo_path, owner);
        if (IsWindow(owner)) {
            LogWindowState* refreshed_state = (LogWindowState*)GetWindowLongPtrW(owner, GWLP_USERDATA);
            if (refreshed_state) {
                load_log_entries(refreshed_state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_PUSH) {
        if (run_git_push_advanced(state->hwnd, state->repo_path)) {
            load_log_entries(state);
        }
    } else if (command == ID_LOG_CONTEXT_FETCH) {
        if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Fetch", L"fetch")) {
            load_log_entries(state);
        }
    } else if (command == ID_LOG_CONTEXT_PULL) {
        if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Pull", L"pull --ff-only")) {
            load_log_entries(state);
        }
    } else if (command == ID_LOG_CONTEXT_SWITCH) {
        if (!launch_tortoisegit_switch_window(state->repo_path)) {
            show_error_message(state->hwnd, L"Switch", L"Unable to launch the switch dialog.");
        }
    } else if (command == ID_LOG_CONTEXT_DELETE_BRANCH) {
        wchar_t branch[256];
        wchar_t quoted_branch[512];
        wchar_t args[768];
        wchar_t message[768];
        if (selected_commit && log_commit_local_branch_name(state, &state->commits[state->selected_index], branch, ARRAYSIZE(branch))) {
            StringCchPrintfW(message, ARRAYSIZE(message), L"Delete local branch '%s'?\r\n\r\nGit will refuse if the branch is checked out or not fully merged.", branch);
            if (MessageBoxW(state->hwnd, message, APP_TITLE, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                if (!quote_argument(branch, quoted_branch, ARRAYSIZE(quoted_branch))) {
                    show_error_message(state->hwnd, L"Delete Branch", L"Unable to quote the selected branch name.");
                } else {
                    StringCchPrintfW(args, ARRAYSIZE(args), L"branch -d %s", quoted_branch);
                    if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Delete Branch", args)) {
                        load_log_entries(state);
                    }
                }
            }
        }
    } else if (command == ID_LOG_CONTEXT_COMPARE_WORKTREE) {
        if (state->selected_index >= 0 && !open_repo_diff(state->hwnd, state->repo_path, state->commits[state->selected_index].hash)) {
            show_error_message(state->hwnd, L"Compare", L"Unable to compare the selected commit with the working tree.");
        }
    } else if (command == ID_LOG_CONTEXT_RESET_TO) {
        wchar_t hash[65];
        wchar_t args[128];
        if (confirm_selected_log_operation(state, L"Reset hard to this commit?", hash, ARRAYSIZE(hash))) {
            StringCchPrintfW(args, ARRAYSIZE(args), L"reset --hard %s", hash);
            if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Reset", args)) {
                load_log_entries(state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_REBASE_ONTO) {
        wchar_t hash[65];
        wchar_t args[128];
        if (confirm_selected_log_operation(state, L"Rebase onto this commit?", hash, ARRAYSIZE(hash))) {
            StringCchPrintfW(args, ARRAYSIZE(args), L"rebase %s", hash);
            if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Rebase", args)) {
                load_log_entries(state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_CREATE_BRANCH) {
        if (selected_commit) {
            if (!launch_tortoisegit_branch_window(state->hwnd, state->repo_path, state->commits[state->selected_index].hash)) {
                show_error_message(state->hwnd, L"Create Branch", L"Unable to launch the create branch dialog.");
            } else {
                load_log_entries(state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_REFRESH) {
        load_log_entries(state);
    }
}
