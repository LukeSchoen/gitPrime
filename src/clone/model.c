static BOOL create_repo(const wchar_t* path, HWND owner) {
    wchar_t* output;
    DWORD exit_code;

    output = NULL;
    if (!run_git_capture(path, L"init", &output, &exit_code)) {
        show_error_message(owner, APP_TITLE, L"Unable to launch git init.");
        return FALSE;
    }

    if (exit_code != 0) {
        show_error_message(owner, L"Create Repo Failed", output ? output : L"git init failed.");
        free(output);
        return FALSE;
    }

    MessageBoxW(owner, output ? output : L"Repository created.", L"Create Repo", MB_OK | MB_ICONINFORMATION);
    free(output);
    return TRUE;
}

static BOOL read_clipboard_text(HWND owner, wchar_t* text, size_t text_count) {
    HANDLE handle;
    const wchar_t* source;
    BOOL ok = FALSE;

    if (!text || text_count == 0) {
        return FALSE;
    }
    text[0] = L'\0';
    if (!OpenClipboard(owner)) {
        return FALSE;
    }
    handle = GetClipboardData(CF_UNICODETEXT);
    if (handle) {
        source = (const wchar_t*)GlobalLock(handle);
        if (source) {
            StringCchCopyW(text, text_count, source);
            GlobalUnlock(handle);
            ok = TRUE;
        }
    }
    CloseClipboard();
    return ok;
}

static void trim_clone_candidate(wchar_t* text) {
    wchar_t* start;
    size_t len;

    if (!text) {
        return;
    }
    start = text;
    while (*start == L' ' || *start == L'\t' || *start == L'\r' || *start == L'\n') {
        ++start;
    }
    if (start != text) {
        MoveMemory(text, start, (wcslen(start) + 1) * sizeof(wchar_t));
    }
    len = wcslen(text);
    while (len > 0 && (text[len - 1] == L' ' || text[len - 1] == L'\t' || text[len - 1] == L'\r' || text[len - 1] == L'\n')) {
        text[--len] = L'\0';
    }
    if (len >= 2 && ((text[0] == L'"' && text[len - 1] == L'"') || (text[0] == L'\'' && text[len - 1] == L'\'') || (text[0] == L'<' && text[len - 1] == L'>'))) {
        MoveMemory(text, text + 1, (len - 2) * sizeof(wchar_t));
        text[len - 2] = L'\0';
        len -= 2;
    }
    while (len > 0 && (text[len - 1] == L'/' || text[len - 1] == L'\\')) {
        text[--len] = L'\0';
    }
}

static BOOL clone_candidate_is_url_like(const wchar_t* text) {
    const wchar_t* p;
    size_t len;
    BOOL has_dot = FALSE;
    BOOL has_slash = FALSE;

    if (!text || !text[0]) {
        return FALSE;
    }
    len = wcslen(text);
    if (len >= 512) {
        return FALSE;
    }
    for (p = text; *p; ++p) {
        if (*p == L'\r' || *p == L'\n') {
            return FALSE;
        }
        if (*p == L'.') {
            has_dot = TRUE;
        } else if (*p == L'/' || *p == L'\\') {
            has_slash = TRUE;
        }
    }
    if (wcsstr(text, L"://") != NULL) {
        return TRUE;
    }
    if (len > 4 && _wcsicmp(text + len - 4, L".git") == 0) {
        return TRUE;
    }
    return has_dot || has_slash;
}

static void sanitize_clone_project_name(wchar_t* name) {
    size_t i;
    size_t len;

    if (!name) {
        return;
    }
    for (i = 0; name[i]; ++i) {
        wchar_t ch = name[i];
        if (ch < 32 || ch == L'<' || ch == L'>' || ch == L':' || ch == L'"' || ch == L'/' || ch == L'\\' || ch == L'|' || ch == L'?' || ch == L'*') {
            name[i] = L'_';
        }
    }
    len = wcslen(name);
    while (len > 0 && (name[len - 1] == L' ' || name[len - 1] == L'.')) {
        name[--len] = L'\0';
    }
    if (!name[0]) {
        StringCchCopyW(name, MAX_PATH, L"repo");
    }
}

static void guess_clone_project_name(const wchar_t* url, wchar_t* project, size_t project_count) {
    wchar_t copy[1024];
    wchar_t* end;
    wchar_t* slash;
    wchar_t* backslash;
    wchar_t* colon;
    wchar_t* segment;
    size_t len;

    if (!project || project_count == 0) {
        return;
    }
    StringCchCopyW(project, project_count, L"repo");
    if (!url || !url[0]) {
        return;
    }
    StringCchCopyW(copy, ARRAYSIZE(copy), url);
    end = wcspbrk(copy, L"?#");
    if (end) {
        *end = L'\0';
    }
    trim_clone_candidate(copy);
    slash = wcsrchr(copy, L'/');
    backslash = wcsrchr(copy, L'\\');
    colon = wcsrchr(copy, L':');
    segment = copy;
    if (slash && slash + 1 > segment) {
        segment = slash + 1;
    }
    if (backslash && backslash + 1 > segment) {
        segment = backslash + 1;
    }
    if (colon && colon + 1 > segment && !wcsstr(copy, L"://")) {
        segment = colon + 1;
    }
    StringCchCopyW(project, project_count, segment);
    len = wcslen(project);
    if (len > 4 && _wcsicmp(project + len - 4, L".git") == 0) {
        project[len - 4] = L'\0';
    }
    sanitize_clone_project_name(project);
}

static void initialize_clone_defaults(CloneWindowState* state, HWND owner) {
    wchar_t candidate[1024];

    if (!state) {
        return;
    }
    candidate[0] = L'\0';
    state->default_url[0] = L'\0';
    if (read_clipboard_text(owner, candidate, ARRAYSIZE(candidate))) {
        trim_clone_candidate(candidate);
        if (clone_candidate_is_url_like(candidate)) {
            StringCchCopyW(state->default_url, ARRAYSIZE(state->default_url), candidate);
        }
    }
    guess_clone_project_name(state->default_url, state->default_name, ARRAYSIZE(state->default_name));
    StringCchCopyW(state->default_target, ARRAYSIZE(state->default_target), state->initial_path);
    normalize_directory(state->default_target);
}

static BOOL get_clone_url_text(CloneWindowState* state, wchar_t** url) {
    int url_length;

    if (!state || !url) {
        return FALSE;
    }
    *url = NULL;
    url_length = GetWindowTextLengthW(state->url_edit);
    if (url_length <= 0) {
        return FALSE;
    }
    *url = (wchar_t*)calloc((size_t)url_length + 1, sizeof(wchar_t));
    if (!*url) {
        return FALSE;
    }
    GetWindowTextW(state->url_edit, *url, url_length + 1);
    trim_clone_candidate(*url);
    return (*url)[0] != L'\0';
}

static void update_clone_submit_enabled(CloneWindowState* state) {
    wchar_t* url;
    BOOL enable = FALSE;

    if (!state) {
        return;
    }
    if (get_clone_url_text(state, &url)) {
        enable = clone_candidate_is_url_like(url);
    }
    free(url);
    EnableWindow(GetDlgItem(state->hwnd, IDC_CLONE_SUBMIT), enable);
}

static BOOL perform_clone(CloneWindowState* state) {
    int target_length;
    int name_length;
    wchar_t* url;
    wchar_t* target_base;
    wchar_t* name;
    wchar_t target[MAX_PATH];
    wchar_t* output;
    DWORD exit_code;

    target_length = GetWindowTextLengthW(state->target_edit);
    name_length = GetWindowTextLengthW(state->name_edit);
    if (!get_clone_url_text(state, &url) || !clone_candidate_is_url_like(url) || target_length <= 0 || name_length <= 0) {
        free(url);
        show_error_message(state->hwnd, L"Clone", L"Enter a valid repository URL, destination folder, and project name.");
        return FALSE;
    }

    target_base = (wchar_t*)calloc((size_t)target_length + 1, sizeof(wchar_t));
    name = (wchar_t*)calloc(MAX_PATH, sizeof(wchar_t));
    if (!target_base || !name) {
        free(url);
        free(target_base);
        free(name);
        show_error_message(state->hwnd, APP_TITLE, L"Out of memory.");
        return FALSE;
    }

    GetWindowTextW(state->target_edit, target_base, target_length + 1);
    GetWindowTextW(state->name_edit, name, min(name_length + 1, MAX_PATH));
    normalize_directory(target_base);
    trim_clone_candidate(name);
    sanitize_clone_project_name(name);
    if (!name[0]) {
        StringCchCopyW(name, MAX_PATH, L"repo");
    }
    SetWindowTextW(state->url_edit, url);
    SetWindowTextW(state->target_edit, target_base);
    SetWindowTextW(state->name_edit, name);

    if (FAILED(StringCchCopyW(target, ARRAYSIZE(target), target_base)) ||
        FAILED(StringCchCatW(target, ARRAYSIZE(target), L"\\")) ||
        FAILED(StringCchCatW(target, ARRAYSIZE(target), name))) {
        free(url);
        free(target_base);
        free(name);
        show_error_message(state->hwnd, APP_TITLE, L"Target path is too long.");
        return FALSE;
    }

    output = NULL;
    if (!run_git_clone_advanced(state->hwnd, url, target, &output, &exit_code)) {
        free(url);
        free(target_base);
        free(name);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to launch git clone.");
        return FALSE;
    }

    free(url);
    free(target_base);
    free(name);

    if (exit_code != 0) {
        show_error_message(state->hwnd, L"Clone Failed", output ? output : L"git clone failed.");
        free(output);
        return FALSE;
    }

    free(output);
    return TRUE;
}

