/* gitPrime - remaining TortoiseGit integration.
 *
 * Only the Switch and Create Branch dialogs still come from TortoiseGit.  Every
 * compare/diff path now uses gitPrime's own viewer in compare/viewer.c, so the
 * TortoiseGitMerge, TortoiseGitIDiff and TortoiseGitProc diff launchers that used
 * to live here have been removed.
 */

static BOOL launch_tortoisegit_switch_window(const wchar_t* repo_path) {
    wchar_t tortoise_proc[MAX_PATH];
    wchar_t cmdline[9000];
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t* mutable_command;
    BOOL ok;

    if (!repo_path || !repo_path[0]) {
        return FALSE;
    }

    if (!find_tortoisegit_proc_path(tortoise_proc, ARRAYSIZE(tortoise_proc))) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        cmdline,
        ARRAYSIZE(cmdline),
        L"\"%s\" /command:switch /path:\"%s\"",
        tortoise_proc,
        repo_path))) {
        return FALSE;
    }

    ZeroMemory(&startup_info, sizeof(startup_info));
    ZeroMemory(&process_info, sizeof(process_info));
    startup_info.cb = sizeof(startup_info);
    mutable_command = duplicate_wide(cmdline);
    if (!mutable_command) {
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, FALSE, 0, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (!ok) {
        return FALSE;
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return TRUE;
}

static BOOL launch_tortoisegit_branch_window(HWND owner, const wchar_t* repo_path, const wchar_t* revision) {
    wchar_t tortoise_proc[MAX_PATH];
    wchar_t cmdline[9000];
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t* mutable_command;
    BOOL ok;

    if (!repo_path || !repo_path[0] || !revision || !revision[0]) {
        return FALSE;
    }

    if (!find_tortoisegit_proc_path(tortoise_proc, ARRAYSIZE(tortoise_proc))) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        cmdline,
        ARRAYSIZE(cmdline),
        L"\"%s\" /command:branch /path:\"%s\" /rev:\"%s\"",
        tortoise_proc,
        repo_path,
        revision))) {
        return FALSE;
    }

    ZeroMemory(&startup_info, sizeof(startup_info));
    ZeroMemory(&process_info, sizeof(process_info));
    startup_info.cb = sizeof(startup_info);
    mutable_command = duplicate_wide(cmdline);
    if (!mutable_command) {
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, FALSE, 0, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (!ok) {
        return FALSE;
    }

    if (owner) {
        EnableWindow(owner, FALSE);
    }
    WaitForSingleObject(process_info.hProcess, INFINITE);
    if (owner) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return TRUE;
}

