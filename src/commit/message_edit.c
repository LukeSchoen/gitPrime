static void commit_list_clear_selection(CommitWindowState* state) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        state->rows[i].selected = FALSE;
    }
}

static void commit_list_select_range(CommitWindowState* state, int a, int b) {
    int i;
    int lo;
    int hi;
    if (!state) {
        return;
    }
    if (a > b) {
        lo = b;
        hi = a;
    } else {
        lo = a;
        hi = b;
    }
    if (lo < 0) {
        lo = 0;
    }
    if (hi >= (int)state->row_count) {
        hi = (int)state->row_count - 1;
    }
    commit_list_clear_selection(state);
    for (i = lo; i <= hi; ++i) {
        state->rows[i].selected = TRUE;
    }
}

static void commit_list_toggle_selected(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (row) {
        row->selected = !row->selected;
    }
}

static void update_commit_counts_from_state(CommitWindowState* state) {
    int i;
    int selected = 0;

    if (!state || !state->counts) {
        return;
    }

    for (i = 0; i < (int)state->row_count; ++i) {
        if (commit_item_path_param(state, i) && commit_list_get_check(state, i)) {
            ++selected;
        }
    }

    update_commit_counts(state->counts, selected, state->modified_count, state->unversioned_count);
}

static BOOL is_commit_message_word_char(wchar_t ch) {
    return iswalnum((wint_t)ch) || ch == L'_';
}

static BOOL commit_message_delete_range(HWND hwnd, int start, int end) {
    int length;
    wchar_t* text;
    wchar_t* updated;

    if (!hwnd || start < 0 || end < start) {
        return FALSE;
    }

    length = GetWindowTextLengthW(hwnd);
    if (start > length) {
        start = length;
    }
    if (end > length) {
        end = length;
    }
    if (start == end) {
        SendMessageW(hwnd, EM_SETSEL, start, start);
        return TRUE;
    }

    text = (wchar_t*)calloc((size_t)length + 1, sizeof(wchar_t));
    updated = (wchar_t*)calloc((size_t)(length - (end - start)) + 1, sizeof(wchar_t));
    if (!text || !updated) {
        free(text);
        free(updated);
        return FALSE;
    }

    GetWindowTextW(hwnd, text, length + 1);
    if (start > 0) {
        memcpy(updated, text, (size_t)start * sizeof(wchar_t));
    }
    if (end < length) {
        memcpy(updated + start, text + end, (size_t)(length - end + 1) * sizeof(wchar_t));
    } else {
        updated[start] = L'\0';
    }

    SetWindowTextW(hwnd, updated);
    SendMessageW(hwnd, EM_SETSEL, start, start);

    free(text);
    free(updated);
    return TRUE;
}

static void commit_message_request_char_suppression(HWND hwnd) {
    SetPropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP, (HANDLE)1);
}

static BOOL commit_message_consume_suppressed_char(HWND hwnd, WPARAM w_param) {
    UINT_PTR suppressed = (UINT_PTR)GetPropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
    if (suppressed != 0 && (w_param == 0x7f || (w_param < 0x20 && w_param != L'\r' && w_param != L'\n' && w_param != L'\t'))) {
        RemovePropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
        return TRUE;
    }
    if (suppressed != 0) {
        RemovePropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
    }
    return FALSE;
}

static BOOL commit_text_edit_handle_control_key(HWND hwnd, WPARAM w_param) {
    BOOL ctrl_down = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

    if (ctrl_down && (w_param == 'A' || w_param == 'a')) {
        commit_message_request_char_suppression(hwnd);
        SendMessageW(hwnd, EM_SETSEL, 0, -1);
        return TRUE;
    }

    if (ctrl_down && w_param == VK_DELETE) {
        DWORD start = 0;
        DWORD end = 0;
        int length;
        wchar_t* text;

        SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
        if (end > start) {
            commit_message_request_char_suppression(hwnd);
            commit_message_delete_range(hwnd, (int)start, (int)end);
            return TRUE;
        }

        length = GetWindowTextLengthW(hwnd);
        if (length <= 0 || (int)start >= length) {
            commit_message_request_char_suppression(hwnd);
            return TRUE;
        }

        text = (wchar_t*)calloc((size_t)length + 1, sizeof(wchar_t));
        if (!text) {
            return TRUE;
        }

        GetWindowTextW(hwnd, text, length + 1);
        end = start;

        if (is_commit_message_word_char(text[end])) {
            while ((int)end < length && is_commit_message_word_char(text[end])) {
                ++end;
            }
        } else {
            while ((int)end < length && !is_commit_message_word_char(text[end])) {
                ++end;
            }
        }

        commit_message_request_char_suppression(hwnd);
        commit_message_delete_range(hwnd, (int)start, (int)end);
        free(text);
        return TRUE;
    }

    if (ctrl_down && w_param == VK_BACK) {
        DWORD start = 0;
        DWORD end = 0;
        int length;
        wchar_t* text;
        int scan;
        int delete_from;

        SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
        if (end > start) {
            commit_message_request_char_suppression(hwnd);
            commit_message_delete_range(hwnd, (int)start, (int)end);
            return TRUE;
        }

        length = GetWindowTextLengthW(hwnd);
        if (length <= 0 || start == 0) {
            commit_message_request_char_suppression(hwnd);
            return TRUE;
        }

        text = (wchar_t*)calloc((size_t)length + 1, sizeof(wchar_t));
        if (!text) {
            return TRUE;
        }

        GetWindowTextW(hwnd, text, length + 1);
        scan = (int)start - 1;
        while (scan >= 0 && (text[scan] == L'\r' || text[scan] == L'\n')) {
            --scan;
        }

        if (scan >= 0 && is_commit_message_word_char(text[scan])) {
            while (scan >= 0 && is_commit_message_word_char(text[scan])) {
                --scan;
            }
        } else {
            while (scan >= 0 &&
                   !is_commit_message_word_char(text[scan]) &&
                   text[scan] != L'\r' &&
                   text[scan] != L'\n') {
                --scan;
            }
            while (scan >= 0 && is_commit_message_word_char(text[scan])) {
                --scan;
            }
        }

        delete_from = scan + 1;
        while (delete_from < (int)start && (text[delete_from] == L'\r' || text[delete_from] == L'\n')) {
            ++delete_from;
        }

        commit_message_request_char_suppression(hwnd);
        commit_message_delete_range(hwnd, delete_from, (int)start);
        free(text);
        return TRUE;
    }

    return FALSE;
}

static LRESULT CALLBACK commit_message_edit_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitWindowState* state;

    if (message == WM_CHAR && commit_message_consume_suppressed_char(hwnd, w_param)) {
        return 0;
    }

    if (message == WM_KEYDOWN) {
        if (commit_text_edit_handle_control_key(hwnd, w_param)) {
            return 0;
        }

        state = (CommitWindowState*)GetPropW(hwnd, L"gitPrimeCommitState");
        if (state && w_param == VK_RETURN) {
            HWND submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
            if (submit && IsWindowEnabled(submit)) {
                queue_commit_execution(state);
            } else {
                queue_cancel_execution(state);
            }
            return 0;
        }
        if (state && w_param == VK_ESCAPE) {
            DestroyWindow(state->hwnd);
            return 0;
        }
        if (state && w_param == VK_F5) {
            state->refresh_flash_pending = TRUE;
            refresh_commit_status(state);
            return 0;
        }
    }

    if (g_commit_message_edit_prev_proc) {
        return CallWindowProcW(g_commit_message_edit_prev_proc, hwnd, message, w_param, l_param);
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

