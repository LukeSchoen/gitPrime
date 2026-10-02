static void refresh_commit_status(CommitWindowState* state) {
    wchar_t* output;
    wchar_t* context;
    DWORD exit_code;
    int item_count;
    int modified_count;
    int unversioned_count;
    BOOL show_whole_project;
    BOOL flash_controls;
    BOOL amend_checked;
    wchar_t search_filter[256];
    BOOL has_search_filter;

    if (!state) {
        return;
    }

    flash_controls = state->refresh_flash_pending;
    state->refresh_flash_pending = FALSE;
    if (flash_controls) {
        set_commit_controls_visible(state, FALSE);
        RedrawWindow(state->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    }

    state->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(state);
    set_commit_list_checkboxes(state, TRUE);
    item_count = 0;
    modified_count = 0;
    unversioned_count = 0;
    amend_checked = commit_window_is_amend_checked(state);
    show_whole_project = (SendMessageW(GetDlgItem(state->hwnd, IDC_COMMIT_SHOW_PROJECT_ON), BM_GETCHECK, 0, 0) == BST_CHECKED);
    search_filter[0] = L'\0';
    has_search_filter = FALSE;
    if (state->filters) {
        wchar_t* trim;
        GetWindowTextW(state->filters, search_filter, ARRAYSIZE(search_filter));
        trim = search_filter;
        while (*trim == L' ' || *trim == L'\t') {
            ++trim;
        }
        if (trim != search_filter) {
            MoveMemory(search_filter, trim, (wcslen(trim) + 1) * sizeof(wchar_t));
        }
        {
            size_t len = wcslen(search_filter);
            while (len > 0 && (search_filter[len - 1] == L' ' || search_filter[len - 1] == L'\t')) {
                search_filter[len - 1] = L'\0';
                --len;
            }
        }
        has_search_filter = (search_filter[0] != L'\0');
    }

    output = NULL;
    append_commit_timing_log(L"commit status git uall begin");
    if (!run_git_capture(state->repo_path, L"status --short -uall", &output, &exit_code) || exit_code != 0 || !output) {
        commit_list_insert_row(state, L"Unable to load git status.", 0);
        state->suppress_file_list_invalidate = FALSE;
        set_commit_list_checkboxes(state, FALSE);
        state->modified_count = 0;
        state->unversioned_count = 0;
        SetWindowTextW(state->counts, L"Unable to load git status.");
        EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), FALSE);
        if (flash_controls) {
            set_commit_controls_visible(state, TRUE);
            RedrawWindow(state->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        }
        free(output);
        return;
    }
    append_commit_timing_log(L"commit status git uall end");

    state->has_synthetic_headers = FALSE;
    {
        typedef struct {
            wchar_t path[2048];
            wchar_t parent[2048];
            wchar_t name[260];
            wchar_t display_name[1024];
            wchar_t display_path[2048];
            int file_count;
            int direct_file_count;
            int shown_child_count;
            int total_added;
            int total_removed;
            int row_index;
            BOOL show;
            BOOL rendered;
            BOOL hidden_by_merge;
            int representative_index;
        } FolderInfo;
        CommitStatusEntry* entries = NULL;
        size_t entry_index = 0;
        size_t entry_count = 0;
        FolderInfo* folders = NULL;
        size_t folder_count = 0;
        size_t folder_capacity = 0;

        append_commit_timing_log(L"commit status collect begin");
        collect_commit_status_entries(
            state->repo_path,
            output,
            show_whole_project,
            state->scope_prefix,
            has_search_filter ? search_filter : NULL,
            &entries,
            &entry_count);
        append_commit_timing_log(L"commit status collect end");

        {
            size_t entry_index;
            size_t folder_index;

            if (entry_count > 1000) {
                for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                    int row;
                    const wchar_t* status_caption;
                    wchar_t added[32];
                    wchar_t removed[32];

                    row = commit_list_insert_row(state, entries[entry_index].path, (LPARAM)duplicate_commit_path(entries[entry_index].path));
                    if (row < 0) {
                        continue;
                    }

                    status_caption = commit_status_caption_with_stats(
                        entries[entry_index].code,
                        entries[entry_index].added_lines,
                        entries[entry_index].removed_lines);
                    commit_list_set_text(state, row, 1, (wchar_t*)path_extension(entries[entry_index].path));
                    commit_list_set_text(state, row, 2, (wchar_t*)status_caption);

                    if (entries[entry_index].binary) {
                        set_binary_size_cells(
                            state->repo_path,
                            entries[entry_index].path,
                            entries[entry_index].code,
                            added,
                            ARRAYSIZE(added),
                            removed,
                            ARRAYSIZE(removed));
                    } else if (wcscmp(status_caption, L"EDIT") == 0) {
                        StringCchCopyW(added, ARRAYSIZE(added), L"-");
                        StringCchCopyW(removed, ARRAYSIZE(removed), L"-");
                    } else {
                        if (entries[entry_index].added_lines > 0) {
                            StringCchPrintfW(added, ARRAYSIZE(added), L"%d", entries[entry_index].added_lines);
                        } else {
                            StringCchCopyW(added, ARRAYSIZE(added), L"");
                        }
                        if (entries[entry_index].removed_lines > 0) {
                            StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", entries[entry_index].removed_lines);
                        } else {
                            StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                        }
                    }

                    commit_list_set_text(state, row, 3, added);
                    commit_list_set_text(state, row, 4, removed);
                    commit_list_set_check(state, row, TRUE);

                    if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
                        ++unversioned_count;
                    } else {
                        ++modified_count;
                    }
                    ++item_count;
                }
                goto rendered_status_entries;
            }

            for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                wchar_t path_copy[2048];
                wchar_t* component_context;
                wchar_t* component;
                wchar_t folder_path[2048];
                wchar_t parent_path[2048];

                StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
                folder_path[0] = L'\0';
                parent_path[0] = L'\0';
                component_context = NULL;
                component = wcstok_s(path_copy, L"/\\", &component_context);
                while (component) {
                    wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
                    size_t i;
                    int folder_at = -1;
                    if (!peek) {
                        for (i = 0; i < folder_count; ++i) {
                            if (_wcsicmp(folders[i].path, parent_path) == 0) {
                                ++folders[i].direct_file_count;
                                break;
                            }
                        }
                        break;
                    }
                    if (folder_path[0]) {
                        StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
                    }
                    StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);
                    for (i = 0; i < folder_count; ++i) {
                        if (_wcsicmp(folders[i].path, folder_path) == 0) {
                            folder_at = (int)i;
                            break;
                        }
                    }
                    if (folder_at < 0) {
                        if (folder_count == folder_capacity) {
                            size_t next_capacity = folder_capacity ? folder_capacity * 2 : 32;
                            FolderInfo* next_folders = (FolderInfo*)realloc(folders, next_capacity * sizeof(FolderInfo));
                            if (!next_folders) {
                                break;
                            }
                            folders = next_folders;
                            folder_capacity = next_capacity;
                        }
                        folder_at = (int)folder_count;
                        ZeroMemory(&folders[folder_count], sizeof(folders[folder_count]));
                        StringCchCopyW(folders[folder_count].path, ARRAYSIZE(folders[folder_count].path), folder_path);
                        StringCchCopyW(folders[folder_count].parent, ARRAYSIZE(folders[folder_count].parent), parent_path);
                        StringCchCopyW(folders[folder_count].name, ARRAYSIZE(folders[folder_count].name), component);
                        StringCchCopyW(folders[folder_count].display_name, ARRAYSIZE(folders[folder_count].display_name), component);
                        StringCchCopyW(folders[folder_count].display_path, ARRAYSIZE(folders[folder_count].display_path), folder_path);
                        folders[folder_count].row_index = -1;
                        folders[folder_count].representative_index = (int)folder_count;
                        ++folder_count;
                    }
                    if (folder_at >= 0) {
                        ++folders[folder_at].file_count;
                    }
                    StringCchCopyW(parent_path, ARRAYSIZE(parent_path), folder_path);
                    component = peek;
                }
            }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                int name_len = (int)wcslen(folders[folder_index].name);
                int hidden_cost = folders[folder_index].file_count * (name_len + 1);
                int shown_cost = (name_len + 1) + 1; /* 1 char overhead for extra node */
                folders[folder_index].show = (hidden_cost > shown_cost);
                folders[folder_index].shown_child_count = 0;
            }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                if (folders[folder_index].show && folders[folder_index].parent[0]) {
                    size_t i;
                    for (i = 0; i < folder_count; ++i) {
                        if (_wcsicmp(folders[i].path, folders[folder_index].parent) == 0) {
                            ++folders[i].shown_child_count;
                            break;
                        }
                    }
                }
            }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                size_t current = folder_index;
                if (!folders[current].show || folders[current].hidden_by_merge) {
                    continue;
                }
                while (folders[current].show && folders[current].shown_child_count == 1 && folders[current].direct_file_count == 0) {
                    size_t i;
                    int child = -1;
                    for (i = 0; i < folder_count; ++i) {
                        if (folders[i].show && _wcsicmp(folders[i].parent, folders[current].path) == 0) {
                            child = (int)i;
                            break;
                        }
                    }
                    if (child < 0) {
                        break;
                    }
                    folders[child].hidden_by_merge = TRUE;
                    folders[child].representative_index = (int)folder_index;
                    StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), L"/");
                    StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), folders[child].name);
                    StringCchCopyW(folders[folder_index].display_path, ARRAYSIZE(folders[folder_index].display_path), folders[child].path);
                    current = (size_t)child;
                }
            }

            {
                int pass;
                for (pass = 0; pass < 2; ++pass) {
                    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                        BOOL has_folder = (wcschr(entries[entry_index].path, L'/') || wcschr(entries[entry_index].path, L'\\')) ? TRUE : FALSE;
                        if ((pass == 0 && has_folder) || (pass == 1 && !has_folder)) {
                            continue;
                        }
                wchar_t path_copy[2048];
                wchar_t* component_context;
                wchar_t* component;
                wchar_t folder_path[2048];
                wchar_t pending_prefix[2048];
                int visible_depth = 0;
                BOOL ancestor_collapsed = FALSE;
                const wchar_t* file_name = NULL;
                int row;

                StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
                folder_path[0] = L'\0';
                pending_prefix[0] = L'\0';
                component_context = NULL;
                component = wcstok_s(path_copy, L"/\\", &component_context);
                while (component) {
                    wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
                    if (!peek) {
                        file_name = component;
                        break;
                    }

                    if (folder_path[0]) {
                        StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
                    }
                    StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);

                    {
                        int at = -1;
                        size_t i;
                        for (i = 0; i < folder_count; ++i) {
                            if (_wcsicmp(folders[i].path, folder_path) == 0) {
                                at = (int)i;
                                break;
                            }
                        }
                        if (at >= 0 && folders[at].show) {
                            if (folders[at].hidden_by_merge) {
                                component = peek;
                                continue;
                            }
                            folders[at].total_added += entries[entry_index].added_lines;
                            folders[at].total_removed += entries[entry_index].removed_lines;
                            if (!folders[at].rendered && !ancestor_collapsed) {
                                BOOL collapsed = is_folder_collapsed(state, folders[at].display_path);
                                wchar_t folder_label[2100];
                                if (collapsed) {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [+] (%dfiles)",
                                        pending_prefix,
                                        folders[at].display_name,
                                        folders[at].file_count);
                                } else {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [-]",
                                        pending_prefix,
                                        folders[at].display_name);
                                }
                                row = commit_list_insert_row(state, folder_label, ((LPARAM)duplicate_commit_path(folders[at].display_path)) | 1);
                                if (row >= 0) {
                                    commit_list_set_text(state, row, 2, L"");
                                    commit_list_set_check(state, row, TRUE);
                                    state->rows[row].tree_depth = visible_depth;
                                    state->rows[row].is_folder_row = TRUE;
                                    folders[at].row_index = row;
                                    state->has_synthetic_headers = TRUE;
                                }
                            }
                            folders[at].rendered = TRUE;
                            if (is_folder_collapsed(state, folders[at].display_path)) {
                                ancestor_collapsed = TRUE;
                            }
                            ++visible_depth;
                            pending_prefix[0] = L'\0';
                        } else {
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), component);
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), L"/");
                        }
                    }

                    component = peek;
                }

                if (ancestor_collapsed || !file_name || !file_name[0]) {
                    continue;
                }
                {
                    wchar_t display_path[2100];
                    StringCchPrintfW(display_path, ARRAYSIZE(display_path), L"%s%s", pending_prefix, file_name);
                    row = commit_list_insert_row(state, display_path, (LPARAM)duplicate_commit_path(entries[entry_index].path));
                    if (row < 0) {
                        continue;
                    }
                    state->rows[row].tree_depth = visible_depth;
                }
                {
                    const wchar_t* status_caption = commit_status_caption_with_stats(
                        entries[entry_index].code,
                        entries[entry_index].added_lines,
                        entries[entry_index].removed_lines);
                    wchar_t added[32];
                    wchar_t removed[32];

                    commit_list_set_text(state, row, 1, (wchar_t*)path_extension(entries[entry_index].path));
                    commit_list_set_text(state, row, 2, (wchar_t*)status_caption);
                    if (entries[entry_index].binary) {
                        set_binary_size_cells(
                            state->repo_path,
                            entries[entry_index].path,
                            entries[entry_index].code,
                            added,
                            ARRAYSIZE(added),
                            removed,
                            ARRAYSIZE(removed));
                    } else if (wcscmp(status_caption, L"EDIT") == 0) {
                        StringCchCopyW(added, ARRAYSIZE(added), L"-");
                        StringCchCopyW(removed, ARRAYSIZE(removed), L"-");
                    } else {
                        if (entries[entry_index].added_lines > 0) {
                            StringCchPrintfW(added, ARRAYSIZE(added), L"%d", entries[entry_index].added_lines);
                        } else {
                            StringCchCopyW(added, ARRAYSIZE(added), L"");
                        }
                        if (entries[entry_index].removed_lines > 0) {
                            StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", entries[entry_index].removed_lines);
                        } else {
                            StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                        }
                    }
                    commit_list_set_text(state, row, 3, added);
                    commit_list_set_text(state, row, 4, removed);
                }
                commit_list_set_check(state, row, TRUE);

                if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
                    ++unversioned_count;
                } else {
                    ++modified_count;
                }
                ++item_count;
                    }
                    }
                }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                if (folders[folder_index].row_index >= 0 && is_folder_collapsed(state, folders[folder_index].display_path)) {
                    wchar_t added[32];
                    wchar_t removed[32];
                    if (folders[folder_index].total_added > 0) {
                        StringCchPrintfW(added, ARRAYSIZE(added), L"%d", folders[folder_index].total_added);
                    } else {
                        StringCchCopyW(added, ARRAYSIZE(added), L"");
                    }
                    if (folders[folder_index].total_removed > 0) {
                        StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", folders[folder_index].total_removed);
                    } else {
                        StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                    }
                    commit_list_set_text(state, folders[folder_index].row_index, 3, added);
                    commit_list_set_text(state, folders[folder_index].row_index, 4, removed);
                }
            }
        }

rendered_status_entries:
        free(folders);
        free(entries);
    }

    if (amend_checked) {
        wchar_t* amend_output;
        DWORD amend_exit_code;

        amend_output = NULL;
        if (run_git_capture(state->repo_path, L"show --pretty=format: --name-status --no-renames HEAD", &amend_output, &amend_exit_code)
            && amend_exit_code == 0 && amend_output) {
            wchar_t* amend_mutable = amend_output;
            wchar_t* amend_line = wcstok_s(amend_mutable, L"\r\n", &context);
            while (amend_line) {
                if (wcslen(amend_line) >= 3) {
                    wchar_t code = amend_line[0];
                    wchar_t* path = amend_line + 1;
                    int row;
                    while (*path == L' ' || *path == L'\t') {
                        ++path;
                    }

                    if (path[0] && !commit_list_has_path(state, path)) {
                        if (has_search_filter && !contains_case_insensitive(path, search_filter)) {
                            amend_line = wcstok_s(NULL, L"\r\n", &context);
                            continue;
                        }
                        row = commit_list_insert_row(state, path, (LPARAM)duplicate_commit_path(path));
                        commit_list_set_text(state, row, 1, (wchar_t*)path_extension(path));
                        commit_list_set_text(state, row, 2, (wchar_t*)amend_code_caption(code));
                        commit_list_set_check(state, row, TRUE);
                        ++modified_count;
                        ++item_count;
                    }
                }
                amend_line = wcstok_s(NULL, L"\r\n", &context);
            }
        }
        free(amend_output);
    }

    if (item_count == 0 && commit_list_row_count(state) == 0) {
        commit_list_insert_row(state, has_search_filter ? L"No changes match the current search." : L"No changes", 0);
        set_commit_list_checkboxes(state, FALSE);
    }

    state->modified_count = modified_count;
    state->unversioned_count = unversioned_count;
    update_commit_counts_from_state(state);
    apply_commit_sort(state);
    state->suppress_file_list_invalidate = FALSE;
    update_commit_submit_enabled(state);
    if (flash_controls) {
        set_commit_controls_visible(state, TRUE);
        RedrawWindow(state->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    }
    if (state->file_list) {
        InvalidateRect(state->file_list, NULL, TRUE);
    }
    free(output);
}

