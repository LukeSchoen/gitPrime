static void apply_default_commit_message(CommitWindowState* state) {
    wchar_t exe_path[MAX_PATH];
    wchar_t default_message_path[MAX_PATH];
    wchar_t* default_message;

    if (GetModuleFileNameW(NULL, exe_path, ARRAYSIZE(exe_path)) == 0) {
        return;
    }
    if (!build_install_path(exe_path, L"default\\commit_msg.txt", default_message_path, ARRAYSIZE(default_message_path))) {
        return;
    }

    default_message = NULL;
    if (!load_utf8_text_file_alloc(default_message_path, &default_message) || !default_message) {
        free(default_message);
        return;
    }

    SetWindowTextW(state->edit, default_message);
    free(default_message);
}

