static BOOL write_wide_text_file_utf8(const wchar_t* path, const wchar_t* text) {
    FILE* file;
    int utf8_length;
    char* utf8_text;
    BOOL ok;

    if (!path || !path[0] || !text) {
        return FALSE;
    }

    file = _wfopen(path, L"wb");
    if (!file) {
        return FALSE;
    }

    utf8_length = WideCharToMultiByte(CP_UTF8, 0, text, -1, NULL, 0, NULL, NULL);
    if (utf8_length <= 0) {
        fclose(file);
        return FALSE;
    }

    utf8_text = (char*)malloc((size_t)utf8_length);
    if (!utf8_text) {
        fclose(file);
        return FALSE;
    }

    ok = WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8_text, utf8_length, NULL, NULL) > 0;
    if (ok) {
        ok = fwrite(utf8_text, 1, (size_t)(utf8_length - 1), file) == (size_t)(utf8_length - 1);
    }

    free(utf8_text);
    fclose(file);
    return ok;
}

static void replace_path_extension(wchar_t* path, size_t path_count, const wchar_t* extension) {
    wchar_t* dot;
    wchar_t* slash;
    wchar_t* backslash;

    if (!path || path_count == 0 || !extension) {
        return;
    }

    dot = wcsrchr(path, L'.');
    slash = wcsrchr(path, L'\\');
    backslash = wcsrchr(path, L'/');
    if (!dot || (slash && dot < slash) || (backslash && dot < backslash)) {
        StringCchCatW(path, path_count, extension);
        return;
    }

    *dot = L'\0';
    StringCchCatW(path, path_count, extension);
}

static BOOL shell_open_commit_worktree_diff(HWND owner, const wchar_t* repo_path, const wchar_t* commit_hash, const wchar_t* pathspec) {
    wchar_t resolved_path[2048];
    wchar_t absolute_path[4096];
    wchar_t mine_file[4096];
    wchar_t object_spec[4096];
    wchar_t quoted_object_spec[4096];
    wchar_t args[5120];
    wchar_t base_name[64];
    wchar_t temp_path[MAX_PATH];
    wchar_t base_file[MAX_PATH];
    wchar_t missing_mine_file[MAX_PATH];
    const wchar_t* ext;
    const wchar_t* mine_name;
    DWORD attributes;
    DWORD exit_code;
    BOOL base_ok;
    BOOL mine_is_temp;

    if (!repo_path || !repo_path[0] || !commit_hash || !commit_hash[0] || !pathspec || !pathspec[0]) {
        return FALSE;
    }

    StringCchCopyW(resolved_path, ARRAYSIZE(resolved_path), pathspec);
    normalize_commit_pathspec(resolved_path, ARRAYSIZE(resolved_path));
    if (!PathCombineW(absolute_path, repo_path, resolved_path)) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(object_spec, ARRAYSIZE(object_spec), L"%s:%s", commit_hash, resolved_path))) {
        return FALSE;
    }
    if (!quote_argument(object_spec, quoted_object_spec, ARRAYSIZE(quoted_object_spec))) {
        return FALSE;
    }

    if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path) || !GetTempFileNameW(temp_path, L"gpb", 0, base_file)) {
        return FALSE;
    }

    ext = path_extension(resolved_path);
    replace_path_extension(base_file, ARRAYSIZE(base_file), ext && ext[0] ? ext : L".txt");

    base_ok = FALSE;
    exit_code = 1;
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show --textconv %s", quoted_object_spec))) {
        DeleteFileW(base_file);
        return FALSE;
    }
    if (run_git_redirect_files(repo_path, args, NULL, base_file, &exit_code) && exit_code == 0) {
        base_ok = TRUE;
    }
    if (!base_ok) {
        exit_code = 1;
        if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show %s", quoted_object_spec))
            || !run_git_redirect_files(repo_path, args, NULL, base_file, &exit_code)
            || exit_code != 0) {
            if (!write_wide_text_file_utf8(base_file, L"")) {
                DeleteFileW(base_file);
                return FALSE;
            }
        }
    }

    mine_is_temp = FALSE;
    mine_name = L"Working Tree";
    attributes = GetFileAttributesW(absolute_path);
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        DeleteFileW(base_file);
        return FALSE;
    }
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path) || !GetTempFileNameW(temp_path, L"gpm", 0, missing_mine_file)) {
            DeleteFileW(base_file);
            return FALSE;
        }
        replace_path_extension(missing_mine_file, ARRAYSIZE(missing_mine_file), ext && ext[0] ? ext : L".txt");
        if (!write_wide_text_file_utf8(missing_mine_file, L"")) {
            DeleteFileW(base_file);
            DeleteFileW(missing_mine_file);
            return FALSE;
        }
        StringCchCopyW(mine_file, ARRAYSIZE(mine_file), missing_mine_file);
        mine_is_temp = TRUE;
        mine_name = L"Working Tree (missing)";
    } else {
        StringCchCopyW(mine_file, ARRAYSIZE(mine_file), absolute_path);
    }

    if (FAILED(StringCchPrintfW(base_name, ARRAYSIZE(base_name), L"Base %.8s", commit_hash))) {
        DeleteFileW(base_file);
        if (mine_is_temp) {
            DeleteFileW(missing_mine_file);
        }
        return FALSE;
    }

    /* gitPrime's own compare window takes over here; it owns the temporary base
       file (and the empty mine file when the working tree copy is missing) and
       deletes them when the window closes. */
    if (!show_diff_files_window(owner, base_file, base_name, mine_file, mine_name, TRUE, mine_is_temp)) {
        DeleteFileW(base_file);
        if (mine_is_temp) {
            DeleteFileW(missing_mine_file);
        }
        return FALSE;
    }

    return TRUE;
}
