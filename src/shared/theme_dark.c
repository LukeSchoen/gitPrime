static void init_native_dark_mode(void) {
    HMODULE theme = LoadLibraryW(L"uxtheme.dll");
    if (!theme) {
        return;
    }

    g_set_preferred_app_mode = (SetPreferredAppModeFn)GetProcAddress(theme, MAKEINTRESOURCEA(135));
    g_allow_dark_mode_for_window = (AllowDarkModeForWindowFn)GetProcAddress(theme, MAKEINTRESOURCEA(133));
    g_flush_menu_themes = (FlushMenuThemesFn)GetProcAddress(theme, MAKEINTRESOURCEA(136));
    g_set_window_theme = (SetWindowThemeFn)GetProcAddress(theme, "SetWindowTheme");

    if (g_set_preferred_app_mode) {
        g_set_preferred_app_mode(APP_MODE_FORCE_DARK);
    }
    if (g_flush_menu_themes) {
        g_flush_menu_themes();
    }
}

static void apply_native_dark_mode(HWND hwnd) {
    BOOL enabled = TRUE;
    COLORREF border = g_commit_background_color;
    COLORREF caption = g_commit_background_color;
    COLORREF text = g_commit_text_color;

    if (g_allow_dark_mode_for_window) {
        g_allow_dark_mode_for_window(hwnd, TRUE);
    }
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &enabled, sizeof(enabled));
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &text, sizeof(text));
}

static void apply_dark_theme_to_control(HWND hwnd, const wchar_t* theme_name) {
    if (!hwnd) {
        return;
    }
    if (g_allow_dark_mode_for_window) {
        g_allow_dark_mode_for_window(hwnd, TRUE);
    }
    if (g_set_window_theme && theme_name && theme_name[0]) {
        g_set_window_theme(hwnd, theme_name, NULL);
    }
}

static BOOL CALLBACK set_child_visibility_callback(HWND hwnd, LPARAM l_param) {
    BOOL visible = (BOOL)l_param;
    if (GetDlgCtrlID(hwnd) == IDC_COMMIT_SHOW_PROJECT_ON) {
        return TRUE;
    }
    ShowWindow(hwnd, visible ? SW_SHOWNA : SW_HIDE);
    return TRUE;
}

static void set_commit_controls_visible(CommitWindowState* state, BOOL visible) {
    if (!state || !state->hwnd) {
        return;
    }
    EnumChildWindows(state->hwnd, set_child_visibility_callback, (LPARAM)visible);
}
static void normalize_directory(wchar_t* path) {
    size_t length;

    if (!path || !path[0]) {
        return;
    }

    length = wcslen(path);
    while (length > 3 && (path[length - 1] == L'\\' || path[length - 1] == L'/')) {
        path[length - 1] = L'\0';
        --length;
    }
}

static BOOL quote_argument(const wchar_t* source, wchar_t* destination, size_t destination_count) {
    HRESULT hr;

    if (!source || !destination || destination_count == 0) {
        return FALSE;
    }

    hr = StringCchPrintfW(destination, destination_count, L"\"%s\"", source);
    return SUCCEEDED(hr);
}

static BOOL utf8_to_wide_alloc(const char* input, wchar_t** output) {
    int required;
    wchar_t* buffer;

    *output = NULL;
    if (!input) {
        return FALSE;
    }

    required = MultiByteToWideChar(CP_UTF8, 0, input, -1, NULL, 0);
    if (required <= 0) {
        required = MultiByteToWideChar(CP_ACP, 0, input, -1, NULL, 0);
        if (required <= 0) {
            return FALSE;
        }

        buffer = (wchar_t*)calloc((size_t)required, sizeof(wchar_t));
        if (!buffer) {
            return FALSE;
        }

        if (MultiByteToWideChar(CP_ACP, 0, input, -1, buffer, required) <= 0) {
            free(buffer);
            return FALSE;
        }

        *output = buffer;
        return TRUE;
    }

    buffer = (wchar_t*)calloc((size_t)required, sizeof(wchar_t));
    if (!buffer) {
        return FALSE;
    }

    if (MultiByteToWideChar(CP_UTF8, 0, input, -1, buffer, required) <= 0) {
        free(buffer);
        return FALSE;
    }

    *output = buffer;
    return TRUE;
}

static void build_scope_prefix(const wchar_t* repo_root, const wchar_t* selected_path, wchar_t* scope_prefix, size_t scope_prefix_count) {
    wchar_t selected[MAX_PATH];
    wchar_t root[MAX_PATH];
    wchar_t* relative;
    wchar_t* slash;
    DWORD attributes;
    size_t len;

    if (!scope_prefix || scope_prefix_count == 0) {
        return;
    }
    scope_prefix[0] = L'\0';
    if (!repo_root || !repo_root[0] || !selected_path || !selected_path[0]) {
        return;
    }

    StringCchCopyW(selected, ARRAYSIZE(selected), selected_path);
    StringCchCopyW(root, ARRAYSIZE(root), repo_root);
    normalize_directory(selected);
    normalize_directory(root);

    attributes = GetFileAttributesW(selected);
    if (attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        if (!PathRemoveFileSpecW(selected)) {
            return;
        }
    }

    if (_wcsnicmp(selected, root, wcslen(root)) != 0) {
        return;
    }

    relative = selected + wcslen(root);
    while (*relative == L'\\' || *relative == L'/') {
        ++relative;
    }

    if (!relative[0]) {
        return;
    }

    StringCchCopyW(scope_prefix, scope_prefix_count, relative);
    slash = scope_prefix;
    while (*slash) {
        if (*slash == L'\\') {
            *slash = L'/';
        }
        ++slash;
    }

    len = wcslen(scope_prefix);
    if (len > 0 && scope_prefix[len - 1] != L'/') {
        if (len + 1 < scope_prefix_count) {
            scope_prefix[len] = L'/';
            scope_prefix[len + 1] = L'\0';
        }
    }
}

static BOOL build_install_path(const wchar_t* exe_path, const wchar_t* relative_name, wchar_t* output, size_t output_count);

static BOOL load_utf8_text_file_alloc(const wchar_t* path, wchar_t** output) {
    FILE* file;
    long size;
    char* bytes;
    BOOL ok;

    *output = NULL;
    file = _wfopen(path, L"rb");
    if (!file) {
        return FALSE;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return FALSE;
    }

    size = ftell(file);
    if (size < 0) {
        fclose(file);
        return FALSE;
    }

    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return FALSE;
    }

    bytes = (char*)calloc((size_t)size + 1, sizeof(char));
    if (!bytes) {
        fclose(file);
        return FALSE;
    }

    if (size > 0 && fread(bytes, 1, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return FALSE;
    }
    fclose(file);
    bytes[size] = '\0';

    ok = utf8_to_wide_alloc(bytes, output);
    free(bytes);
    return ok;
}

