static BOOL file_exists_not_directory(const wchar_t* path) {
    DWORD attributes;

    if (!path || !path[0]) {
        return FALSE;
    }

    attributes = GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static BOOL build_program_files_tool_path(const wchar_t* env_name, const wchar_t* relative_path, wchar_t* output, size_t output_count) {
    wchar_t base[MAX_PATH];
    DWORD length;

    length = GetEnvironmentVariableW(env_name, base, ARRAYSIZE(base));
    if (length == 0 || length >= ARRAYSIZE(base)) {
        return FALSE;
    }

    return SUCCEEDED(StringCchPrintfW(output, output_count, L"%s\\%s", base, relative_path));
}

static BOOL find_executable_path(const wchar_t* executable_name, const wchar_t* relative_program_files_path, wchar_t* output, size_t output_count) {
    const wchar_t* program_files_envs[] = { L"ProgramFiles", L"ProgramW6432", L"ProgramFiles(x86)" };
    wchar_t candidate[MAX_PATH];
    DWORD length;
    size_t i;

    length = SearchPathW(NULL, executable_name, NULL, (DWORD)output_count, output, NULL);
    if (length > 0 && length < output_count && file_exists_not_directory(output)) {
        return TRUE;
    }

    for (i = 0; i < ARRAYSIZE(program_files_envs); ++i) {
        if (build_program_files_tool_path(program_files_envs[i], relative_program_files_path, candidate, ARRAYSIZE(candidate))
            && file_exists_not_directory(candidate)) {
            return SUCCEEDED(StringCchCopyW(output, output_count, candidate));
        }
    }

    output[0] = L'\0';
    return FALSE;
}

static BOOL find_git_exe_path(wchar_t* output, size_t output_count) {
    return find_executable_path(L"git.exe", L"Git\\cmd\\git.exe", output, output_count);
}

static BOOL find_tortoisegit_proc_path(wchar_t* output, size_t output_count) {
    return find_executable_path(L"TortoiseGitProc.exe", L"TortoiseGit\\bin\\TortoiseGitProc.exe", output, output_count);
}
