static BOOL append_text_buffer(wchar_t** buffer, size_t* length, size_t* capacity, const wchar_t* text) {
    size_t text_len;
    size_t required;
    size_t next_capacity;
    wchar_t* next;

    if (!buffer || !length || !capacity || !text) {
        return FALSE;
    }

    text_len = wcslen(text);
    required = *length + text_len + 1;
    if (required > *capacity) {
        next_capacity = (*capacity > 0) ? *capacity : 256;
        while (next_capacity < required) {
            next_capacity *= 2;
        }
        next = (wchar_t*)realloc(*buffer, next_capacity * sizeof(wchar_t));
        if (!next) {
            return FALSE;
        }
        *buffer = next;
        *capacity = next_capacity;
    }

    memcpy(*buffer + *length, text, text_len * sizeof(wchar_t));
    *length += text_len;
    (*buffer)[*length] = L'\0';
    return TRUE;
}

static BOOL copy_commit_selection_as_text(CommitWindowState* state) {
    wchar_t* buffer;
    size_t length;
    size_t capacity;
    int selected;

    if (!state) {
        return FALSE;
    }

    buffer = NULL;
    length = 0;
    capacity = 0;
    selected = commit_list_next_selected(state, -1);
    while (selected >= 0) {
        int col;
        CommitListRow* row = commit_list_row_at(state, selected);
        if (row) {
            for (col = 0; col < CHV_MAX_COLUMNS; ++col) {
                if (col > 0 && !append_text_buffer(&buffer, &length, &capacity, L"\t")) {
                    free(buffer);
                    return FALSE;
                }
                if (!append_text_buffer(&buffer, &length, &capacity, row->text[col])) {
                    free(buffer);
                    return FALSE;
                }
            }
            if (!append_text_buffer(&buffer, &length, &capacity, L"\r\n")) {
                free(buffer);
                return FALSE;
            }
        }
        selected = commit_list_next_selected(state, selected);
    }

    if (!buffer && !append_text_buffer(&buffer, &length, &capacity, L"")) {
        return FALSE;
    }

    if (!copy_text_to_clipboard(state->hwnd, buffer ? buffer : L"")) {
        free(buffer);
        return FALSE;
    }

    free(buffer);
    return TRUE;
}

static void show_commit_list_context_menu(CommitWindowState* state, int x, int y) {
    HMENU menu;
    int selected;
    int selected_for_open_folder = -1;
    BOOL has_actionable_selection = FALSE;
    UINT command;

    if (!state || !state->file_list) {
        return;
    }

    selected = commit_list_next_selected(state, -1);
    while (selected >= 0) {
        if (commit_item_path_param(state, selected) || commit_item_folder_path_param(state, selected)) {
            has_actionable_selection = TRUE;
            if (selected_for_open_folder < 0) {
                selected_for_open_folder = selected;
            }
        }
        selected = commit_list_next_selected(state, selected);
    }
    menu = CreatePopupMenu();
    if (!menu) {
        return;
    }
    if (has_actionable_selection && state->read_only_history) {
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_COMPARE_WORKTREE, L"Compare with Working Tree", MF_STRING, get_app_menu_bitmap(&g_menu_compare_bitmap, L"icons\\compare.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_OPEN_FOLDER, L"Open Folder", MF_STRING, get_app_menu_bitmap(&g_menu_folder_bitmap, L"icons\\folder.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_COPY_AS_TEXT, L"Copy Info As Text", MF_STRING, get_app_menu_bitmap(&g_menu_textfile_bitmap, L"icons\\textfile.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    } else if (has_actionable_selection) {
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_REVERT, L"Revert", MF_STRING, get_app_menu_bitmap(&g_menu_revert_bitmap, L"icons\\revert.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_OPEN_FOLDER, L"Open Folder", MF_STRING, get_app_menu_bitmap(&g_menu_folder_bitmap, L"icons\\folder.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_COPY_AS_TEXT, L"Copy Info As Text", MF_STRING, get_app_menu_bitmap(&g_menu_textfile_bitmap, L"icons\\textfile.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    append_icon_menu_item(menu, ID_COMMIT_CONTEXT_REFRESH, L"Refresh", MF_STRING, get_app_menu_bitmap(&g_menu_refresh_bitmap, L"icons\\refresh.ico"));

    SetForegroundWindow(state->hwnd);
    command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, state->hwnd, NULL);
    DestroyMenu(menu);
    PostMessageW(state->hwnd, WM_NULL, 0, 0);

    if (command == ID_COMMIT_CONTEXT_COMPARE_WORKTREE) {
        if (selected_for_open_folder >= 0) {
            open_selected_commit_file_diff(state, selected_for_open_folder);
        }
    } else if (command == ID_COMMIT_CONTEXT_REVERT) {
        revert_selected_commit_items(state);
    } else if (command == ID_COMMIT_CONTEXT_OPEN_FOLDER) {
        if (selected_for_open_folder >= 0) {
            open_commit_item_folder(state, selected_for_open_folder);
        }
    } else if (command == ID_COMMIT_CONTEXT_COPY_AS_TEXT) {
        if (!copy_commit_selection_as_text(state)) {
            show_error_message(state->hwnd, APP_TITLE, L"Unable to copy the selected change rows as text.");
        }
    } else if (command == ID_COMMIT_CONTEXT_REFRESH) {
        state->refresh_flash_pending = TRUE;
        refresh_commit_status(state);
    }
}

static BOOL commit_splitter_hit_test(CommitWindowState* state, int y) {
    RECT top_rect;
    RECT bottom_rect;

    if (!state || !state->hwnd || !state->message_group || !state->changes_group) {
        return FALSE;
    }
    if (!map_child_rect_to_parent(state->hwnd, state->message_group, &top_rect)
        || !map_child_rect_to_parent(state->hwnd, state->changes_group, &bottom_rect)) {
        return FALSE;
    }
    return y >= top_rect.bottom - 4 && y <= bottom_rect.top + 4;
}

