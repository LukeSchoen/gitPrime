static BOOL is_git_available(void) {
    if (file_exists_not_directory(GIT_EXE)) {
        return TRUE;
    }

    return find_git_exe_path(GIT_EXE, ARRAYSIZE(GIT_EXE));
}

static BOOL resolve_repo_root(const wchar_t* input_path, wchar_t* repo_root, size_t repo_root_count) {
    wchar_t* output;
    DWORD exit_code;
    wchar_t* trimmed;
    BOOL ok;

    if (!input_path || !input_path[0]) {
        return FALSE;
    }

    output = NULL;
    if (!run_git_capture(input_path, L"rev-parse --show-toplevel", &output, &exit_code) || exit_code != 0 || !output) {
        free(output);
        return FALSE;
    }

    trimmed = output;
    while (*trimmed == L'\r' || *trimmed == L'\n') {
        ++trimmed;
    }

    while (*trimmed) {
        wchar_t* end = trimmed + wcslen(trimmed) - 1;
        while (end >= trimmed && (*end == L'\r' || *end == L'\n' || *end == L' ' || *end == L'\t')) {
            *end-- = L'\0';
        }
        break;
    }

    ok = SUCCEEDED(StringCchCopyW(repo_root, repo_root_count, trimmed));
    free(output);
    return ok;
}

static BOOL write_registry_string(HKEY root, const wchar_t* subkey, const wchar_t* name, const wchar_t* value) {
    HKEY key;
    LONG result;

    result = RegCreateKeyExW(root, subkey, 0, NULL, 0, KEY_WRITE, NULL, &key, NULL);
    if (result != ERROR_SUCCESS) {
        return FALSE;
    }

    result = RegSetValueExW(key, name, 0, REG_SZ, (const BYTE*)value, (DWORD)((wcslen(value) + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

static BOOL read_registry_dword(HKEY root, const wchar_t* subkey, const wchar_t* name, DWORD* value) {
    HKEY key;
    DWORD type;
    DWORD data;
    DWORD data_size;
    LONG result;

    if (!root || !subkey || !name || !value) {
        return FALSE;
    }

    result = RegOpenKeyExW(root, subkey, 0, KEY_READ, &key);
    if (result != ERROR_SUCCESS) {
        return FALSE;
    }

    type = 0;
    data = 0;
    data_size = sizeof(data);
    result = RegQueryValueExW(key, name, NULL, &type, (BYTE*)&data, &data_size);
    RegCloseKey(key);
    if (result != ERROR_SUCCESS || type != REG_DWORD || data_size != sizeof(data)) {
        return FALSE;
    }
    *value = data;
    return TRUE;
}

static BOOL write_registry_dword(HKEY root, const wchar_t* subkey, const wchar_t* name, DWORD value) {
    HKEY key;
    LONG result;

    if (!root || !subkey || !name) {
        return FALSE;
    }

    result = RegCreateKeyExW(root, subkey, 0, NULL, 0, KEY_WRITE, NULL, &key, NULL);
    if (result != ERROR_SUCCESS) {
        return FALSE;
    }

    result = RegSetValueExW(key, name, 0, REG_DWORD, (const BYTE*)&value, sizeof(value));
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

static void delete_registry_tree_recursive(HKEY key) {
    wchar_t child_name[256];

    if (!key) {
        return;
    }

    for (;;) {
        DWORD child_name_count = ARRAYSIZE(child_name);
        LONG result = RegEnumKeyExW(key, 0, child_name, &child_name_count, NULL, NULL, NULL, NULL);
        HKEY child_key;

        if (result != ERROR_SUCCESS) {
            break;
        }

        if (RegOpenKeyExW(key, child_name, 0, KEY_READ | KEY_WRITE, &child_key) == ERROR_SUCCESS) {
            delete_registry_tree_recursive(child_key);
            RegCloseKey(child_key);
        }

        RegDeleteKeyW(key, child_name);
    }
}

static void delete_registry_tree_if_present(HKEY root, const wchar_t* subkey) {
    HKEY key;

    if (!root || !subkey || !subkey[0]) {
        return;
    }

    if (RegOpenKeyExW(root, subkey, 0, KEY_READ | KEY_WRITE, &key) == ERROR_SUCCESS) {
        delete_registry_tree_recursive(key);
        RegCloseKey(key);
    }

    RegDeleteKeyW(root, subkey);
}

static void unregister_shell_menu(void);

static BOOL get_install_directory(const wchar_t* exe_path, wchar_t* directory, size_t directory_count) {
    if (FAILED(StringCchCopyW(directory, directory_count, exe_path))) {
        return FALSE;
    }

    return PathRemoveFileSpecW(directory);
}

static BOOL build_install_path(const wchar_t* exe_path, const wchar_t* relative_name, wchar_t* output, size_t output_count) {
    wchar_t directory[MAX_PATH];

    if (!get_install_directory(exe_path, directory, ARRAYSIZE(directory))) {
        return FALSE;
    }

    return SUCCEEDED(StringCchPrintfW(output, output_count, L"%s\\%s", directory, relative_name));
}

static HICON load_install_icon(const wchar_t* relative_name, int size) {
    wchar_t exe_path[MAX_PATH];
    wchar_t icon_path[MAX_PATH];

    if (GetModuleFileNameW(NULL, exe_path, ARRAYSIZE(exe_path)) == 0) {
        return NULL;
    }
    if (!build_install_path(exe_path, relative_name, icon_path, ARRAYSIZE(icon_path))) {
        return NULL;
    }
    return (HICON)LoadImageW(NULL, icon_path, IMAGE_ICON, size, size, LR_LOADFROMFILE);
}

static BOOL register_shell_extension(const wchar_t* exe_path) {
    wchar_t dll_path[MAX_PATH];
    const wchar_t* handler_subkeys[] = {
        L"Software\\Classes\\Directory\\shellex\\ContextMenuHandlers\\gitPrime",
        L"Software\\Classes\\Directory\\Background\\shellex\\ContextMenuHandlers\\gitPrime",
        L"Software\\Classes\\Folder\\shellex\\ContextMenuHandlers\\gitPrime"
    };
    const wchar_t* approved_subkey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Shell Extensions\\Approved";
    size_t i;
    BOOL ok = TRUE;

    if (!build_install_path(exe_path, L"gitPrimeShell.dll", dll_path, ARRAYSIZE(dll_path))) {
        return FALSE;
    }

    ok = ok && write_registry_string(HKEY_LOCAL_MACHINE, L"Software\\Classes\\CLSID\\" GITPRIME_SHELL_CLSID_TEXT, NULL, L"gitPrime Shell Extension");
    ok = ok && write_registry_string(HKEY_LOCAL_MACHINE, L"Software\\Classes\\CLSID\\" GITPRIME_SHELL_CLSID_TEXT L"\\InprocServer32", NULL, dll_path);
    ok = ok && write_registry_string(HKEY_LOCAL_MACHINE, L"Software\\Classes\\CLSID\\" GITPRIME_SHELL_CLSID_TEXT L"\\InprocServer32", L"ThreadingModel", L"Apartment");
    ok = ok && write_registry_string(HKEY_LOCAL_MACHINE, approved_subkey, GITPRIME_SHELL_CLSID_TEXT, L"gitPrime Shell Extension");
    for (i = 0; i < ARRAYSIZE(handler_subkeys); ++i) {
        ok = ok && write_registry_string(HKEY_LOCAL_MACHINE, handler_subkeys[i], NULL, GITPRIME_SHELL_CLSID_TEXT);
    }
    return ok;
}

static void unregister_shell_extension(void) {
    const wchar_t* handler_subkeys[] = {
        L"Software\\Classes\\Directory\\shellex\\ContextMenuHandlers\\gitPrime",
        L"Software\\Classes\\Directory\\Background\\shellex\\ContextMenuHandlers\\gitPrime",
        L"Software\\Classes\\Folder\\shellex\\ContextMenuHandlers\\gitPrime"
    };
    const wchar_t* approved_subkey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Shell Extensions\\Approved";
    HKEY roots[] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
    size_t root_index;
    size_t i;
    HKEY approved_key;

    for (root_index = 0; root_index < ARRAYSIZE(roots); ++root_index) {
        for (i = 0; i < ARRAYSIZE(handler_subkeys); ++i) {
            delete_registry_tree_if_present(roots[root_index], handler_subkeys[i]);
        }
        if (RegOpenKeyExW(roots[root_index], approved_subkey, 0, KEY_SET_VALUE, &approved_key) == ERROR_SUCCESS) {
            RegDeleteValueW(approved_key, GITPRIME_SHELL_CLSID_TEXT);
            RegCloseKey(approved_key);
        }
        delete_registry_tree_if_present(roots[root_index], L"Software\\Classes\\CLSID\\" GITPRIME_SHELL_CLSID_TEXT);
    }
}

static BOOL register_shell_menu(const wchar_t* exe_path) {
    unregister_shell_menu();
    if (!register_shell_extension(exe_path)) {
        return FALSE;
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    return TRUE;
}

static void unregister_shell_menu(void) {
    delete_registry_tree_if_present(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\gitPrime");
    delete_registry_tree_if_present(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\Background\\shell\\gitPrime");
    delete_registry_tree_if_present(HKEY_CURRENT_USER, L"Software\\Classes\\Folder\\shell\\gitPrime");
    unregister_shell_extension();
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
}

