/* Compares a revision against the working tree.  The old implementation wrote a
   patch file and handed it to TortoiseGitMerge; gitPrime now opens its own
   compare window with the repository's changed files on the left. */
static BOOL open_repo_diff(HWND owner, const wchar_t* repo_path, const wchar_t* commit_hash) {
    return show_repo_diff_window(owner, repo_path, commit_hash);
}

static BOOL run_repo_operation_with_output(HWND owner, const wchar_t* repo_path, const wchar_t* title, const wchar_t* arguments) {
    wchar_t* output = NULL;
    DWORD exit_code;
    BOOL ok;

    if (!repo_path || !repo_path[0] || !arguments || !arguments[0]) {
        return FALSE;
    }
    ok = run_git_capture(repo_path, arguments, &output, &exit_code);
    if (!ok || exit_code != 0) {
        show_error_message(owner, title ? title : APP_TITLE, output && output[0] ? output : L"Git command failed.");
        free(output);
        return FALSE;
    }
    MessageBoxW(owner, output && output[0] ? output : L"Done.", title ? title : APP_TITLE, MB_OK | MB_ICONINFORMATION);
    free(output);
    return TRUE;
}
