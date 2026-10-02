static HRESULT dispatch_get_id(IDispatch* dispatch, const wchar_t* name, LONG* dispid) {
    BSTR member_name;
    HRESULT hr;

    if (!dispatch || !name || !dispid) {
        return E_INVALIDARG;
    }

    member_name = SysAllocString(name);
    if (!member_name) {
        return E_OUTOFMEMORY;
    }

    hr = dispatch->lpVtbl->GetIDsOfNames(dispatch, &GITPRIME_IID_NULL, &member_name, 1, LOCALE_USER_DEFAULT, dispid);
    SysFreeString(member_name);
    return hr;
}

static HRESULT dispatch_invoke_member(IDispatch* dispatch, const wchar_t* name, WORD flags, DISPPARAMS* params, VARIANT* result) {
    LONG dispid;
    EXCEPINFO dispatch_exception;
    UINT argument_error;
    HRESULT hr;

    if (result) {
        VariantInit(result);
    }

    hr = dispatch_get_id(dispatch, name, &dispid);
    if (FAILED(hr)) {
        return hr;
    }

    ZeroMemory(&dispatch_exception, sizeof(dispatch_exception));
    argument_error = 0;
    return dispatch->lpVtbl->Invoke(
        dispatch,
        dispid,
        &GITPRIME_IID_NULL,
        LOCALE_USER_DEFAULT,
        flags,
        params,
        result,
        &dispatch_exception,
        &argument_error);
}

static HRESULT dispatch_get_member(IDispatch* dispatch, const wchar_t* name, VARIANT* result) {
    DISPPARAMS params;
    HRESULT hr;

    ZeroMemory(&params, sizeof(params));
    hr = dispatch_invoke_member(dispatch, name, DISPATCH_PROPERTYGET, &params, result);
    if (FAILED(hr)) {
        hr = dispatch_invoke_member(dispatch, name, DISPATCH_METHOD, &params, result);
    }
    return hr;
}

static HRESULT dispatch_get_indexed_member(IDispatch* dispatch, const wchar_t* name, LONG index, VARIANT* result) {
    DISPPARAMS params;
    VARIANT argument;
    HRESULT hr;

    VariantInit(&argument);
    V_VT(&argument) = VT_I4;
    V_I4(&argument) = index;
    ZeroMemory(&params, sizeof(params));
    params.rgvarg = &argument;
    params.cArgs = 1;

    hr = dispatch_invoke_member(dispatch, name, DISPATCH_METHOD, &params, result);
    if (FAILED(hr)) {
        hr = dispatch_invoke_member(dispatch, name, DISPATCH_PROPERTYGET, &params, result);
    }

    VariantClear(&argument);
    return hr;
}

static BOOL dispatch_get_i4_property(IDispatch* dispatch, const wchar_t* name, LONG* value) {
    VARIANT result;
    VARIANT converted;
    HRESULT hr;
    BOOL ok;

    if (!value) {
        return FALSE;
    }
    *value = 0;

    VariantInit(&result);
    VariantInit(&converted);
    hr = dispatch_get_member(dispatch, name, &result);
    if (FAILED(hr)) {
        return FALSE;
    }

    ok = FALSE;
    if (V_VT(&result) == VT_I4) {
        *value = V_I4(&result);
        ok = TRUE;
    } else if (SUCCEEDED(VariantChangeType(&converted, &result, 0, VT_I4))) {
        *value = V_I4(&converted);
        ok = TRUE;
    }

    VariantClear(&converted);
    VariantClear(&result);
    return ok;
}

static BOOL dispatch_get_bstr_property(IDispatch* dispatch, const wchar_t* name, wchar_t* output, size_t output_count) {
    VARIANT result;
    VARIANT converted;
    HRESULT hr;
    BOOL ok;

    if (!output || output_count == 0) {
        return FALSE;
    }
    output[0] = L'\0';

    VariantInit(&result);
    VariantInit(&converted);
    hr = dispatch_get_member(dispatch, name, &result);
    if (FAILED(hr)) {
        return FALSE;
    }

    ok = FALSE;
    if (V_VT(&result) == VT_BSTR && V_BSTR(&result)) {
        ok = SUCCEEDED(StringCchCopyW(output, output_count, V_BSTR(&result)));
    } else if (SUCCEEDED(VariantChangeType(&converted, &result, 0, VT_BSTR)) && V_BSTR(&converted)) {
        ok = SUCCEEDED(StringCchCopyW(output, output_count, V_BSTR(&converted)));
    }

    VariantClear(&converted);
    VariantClear(&result);
    return ok && output[0];
}

static BOOL dispatch_get_dispatch_property(IDispatch* dispatch, const wchar_t* name, IDispatch** output) {
    VARIANT result;
    HRESULT hr;

    if (!output) {
        return FALSE;
    }
    *output = NULL;

    VariantInit(&result);
    hr = dispatch_get_member(dispatch, name, &result);
    if (FAILED(hr)) {
        return FALSE;
    }

    if (V_VT(&result) == VT_DISPATCH && V_DISPATCH(&result)) {
        *output = V_DISPATCH(&result);
        V_DISPATCH(&result) = NULL;
        V_VT(&result) = VT_EMPTY;
    }

    VariantClear(&result);
    return *output != NULL;
}

static BOOL get_browser_folder_path_from_document(IDispatch* browser, wchar_t* path, size_t path_count) {
    IDispatch* document;
    IDispatch* folder;
    IDispatch* self;
    BOOL ok;

    document = NULL;
    folder = NULL;
    self = NULL;
    ok = FALSE;

    if (dispatch_get_dispatch_property(browser, L"Document", &document) &&
        dispatch_get_dispatch_property(document, L"Folder", &folder) &&
        dispatch_get_dispatch_property(folder, L"Self", &self)) {
        ok = dispatch_get_bstr_property(self, L"Path", path, path_count);
    }

    if (self) {
        self->lpVtbl->Release(self);
    }
    if (folder) {
        folder->lpVtbl->Release(folder);
    }
    if (document) {
        document->lpVtbl->Release(document);
    }
    return ok;
}

static BOOL get_browser_folder_path_from_url(IDispatch* browser, wchar_t* path, size_t path_count) {
    wchar_t url[2048];
    DWORD path_length;
    HRESULT hr;

    if (!dispatch_get_bstr_property(browser, L"LocationURL", url, ARRAYSIZE(url))) {
        return FALSE;
    }

    path_length = (DWORD)path_count;
    hr = PathCreateFromUrlW(url, path, &path_length, 0);
    return SUCCEEDED(hr) && path[0];
}

static BOOL get_browser_folder_path(IDispatch* browser, wchar_t* path, size_t path_count) {
    DWORD attributes;

    if (!path || path_count == 0) {
        return FALSE;
    }
    path[0] = L'\0';

    if (!get_browser_folder_path_from_document(browser, path, path_count)) {
        if (!get_browser_folder_path_from_url(browser, path, path_count)) {
            return FALSE;
        }
    }

    normalize_directory(path);
    attributes = GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static BOOL get_active_explorer_folder_path(wchar_t* path, size_t path_count) {
    CLSID shell_application_clsid;
    IDispatch* shell_application;
    IDispatch* windows;
    VARIANT item;
    HRESULT hr;
    HWND foreground_root;
    LONG count;
    LONG i;
    BOOL initialized_com;
    BOOL ok;

    if (!path || path_count == 0) {
        return FALSE;
    }
    path[0] = L'\0';

    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    initialized_com = SUCCEEDED(hr);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) {
        return FALSE;
    }

    shell_application = NULL;
    windows = NULL;
    ok = FALSE;
    foreground_root = GetAncestor(GetForegroundWindow(), GA_ROOT);
    if (!foreground_root) {
        goto done;
    }

    hr = CLSIDFromProgID(L"Shell.Application", &shell_application_clsid);
    if (FAILED(hr)) {
        goto done;
    }

    hr = CoCreateInstance(&shell_application_clsid, NULL, CLSCTX_LOCAL_SERVER, &GITPRIME_IID_IDispatch, (void**)&shell_application);
    if (FAILED(hr) || !shell_application) {
        goto done;
    }

    if (!dispatch_get_dispatch_property(shell_application, L"Windows", &windows)) {
        goto done;
    }

    if (!dispatch_get_i4_property(windows, L"Count", &count)) {
        goto done;
    }

    for (i = 0; i < count && !ok; ++i) {
        IDispatch* browser;
        LONG browser_hwnd_value;

        browser = NULL;
        VariantInit(&item);
        if (SUCCEEDED(dispatch_get_indexed_member(windows, L"Item", i, &item)) &&
            V_VT(&item) == VT_DISPATCH &&
            V_DISPATCH(&item)) {
            browser = V_DISPATCH(&item);
            V_DISPATCH(&item) = NULL;
            V_VT(&item) = VT_EMPTY;
        }
        VariantClear(&item);

        if (!browser) {
            continue;
        }

        browser_hwnd_value = 0;
        if (dispatch_get_i4_property(browser, L"HWND", &browser_hwnd_value) &&
            (HWND)(LONG_PTR)browser_hwnd_value == foreground_root) {
            ok = get_browser_folder_path(browser, path, path_count);
        }

        browser->lpVtbl->Release(browser);
    }

done:
    if (windows) {
        windows->lpVtbl->Release(windows);
    }
    if (shell_application) {
        shell_application->lpVtbl->Release(shell_application);
    }
    if (initialized_com) {
        CoUninitialize();
    }
    return ok;
}

static int show_commit_here_window(void) {
    wchar_t path[MAX_PATH];

    if (!get_active_explorer_folder_path(path, ARRAYSIZE(path))) {
        show_error_message(NULL, L"Commit", L"Open an Explorer folder first, then press the gitPrime Commit hotkey.");
        return 1;
    }

    return show_commit_window(path);
}

static void show_usage(void) {
    MessageBoxW(NULL,
        L"gitPrime commands:\n"
        L"  /register\n"
        L"  /unregister\n"
        L"  about\n"
        L"  clone <path>\n"
        L"  createrepo <path>\n"
        L"  showlog <path>\n"
        L"  commit <path>\n"
        L"  commithere\n"
        L"  push <path>\n"
        L"  pull <path>\n"
        L"  switch <path>\n"
        L"  reset <path>\n"
        L"  rebase <path>\n"
        L"  compareworktree <path>\n"
        L"  diff <left-file> <right-file> [left-title] [right-title]\n"
        L"  benchstatus <path>\n"
        L"  benchlog <path> [commit-count]",
        APP_TITLE,
        MB_OK | MB_ICONINFORMATION);
}

static void show_about_dialog(void) {
    MessageBoxW(NULL,
        L"gitPrime\n"
        L"\n"
        L"A lightweight Git helper for Explorer context menus.\n"
        L"\n"
        L"Commands available from Explorer:\n"
        L"Commit, Show Log, Push, Pull, Switch, Rebase, Reset, Compare, Clone, Create Repo, About.",
        L"About gitPrime",
        MB_OK | MB_ICONINFORMATION);
}
