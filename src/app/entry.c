int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command) {
    int argc;
    wchar_t** argv;
    wchar_t exe_path[MAX_PATH];

    (void)previous;
    (void)command_line;
    (void)show_command;

    g_instance = instance;
    init_native_dark_mode();

    {
        INITCOMMONCONTROLSEX controls;
        controls.dwSize = sizeof(controls);
        controls.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
        InitCommonControlsEx(&controls);
    }

    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv || argc < 2) {
        show_usage();
        return 0;
    }

    if (_wcsicmp(argv[1], L"/test") == 0) {
        int result = run_tests();
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"diff") == 0) {
        int result;
        if (argc < 4) {
            show_error_message(NULL, L"Compare", L"Usage: gitPrime.exe diff <left-file> <right-file> [left-title] [right-title]");
            LocalFree(argv);
            return 1;
        }
        result = show_diff_command(
            argv[2],
            argv[3],
            argc >= 5 ? argv[4] : NULL,
            argc >= 6 ? argv[5] : NULL);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"diffreport") == 0) {
        int result;
        BOOL ignore_ws = (argc >= 5 && _wcsicmp(argv[4], L"ignore-ws") == 0);
        BOOL ignore_all_ws = (argc >= 5 && _wcsicmp(argv[4], L"ignore-all-ws") == 0);
        if (argc < 4) {
            write_test_message_to_stdout(L"diffreport: usage: gitPrime.exe diffreport <left-file> <right-file> [ignore-ws|ignore-all-ws]");
            LocalFree(argv);
            return 1;
        }
        result = run_diff_report(argv[2], argv[3], ignore_ws, ignore_all_ws);
        LocalFree(argv);
        return result;
    }

    if (!is_git_available()) {
        show_error_message(NULL, APP_TITLE, L"Git was not found. Install Git for Windows or add git.exe to PATH.");
        LocalFree(argv);
        return 1;
    }

    if (_wcsicmp(argv[1], L"/register") == 0) {
        GetModuleFileNameW(NULL, exe_path, ARRAYSIZE(exe_path));
        if (!register_shell_menu(exe_path)) {
            show_error_message(NULL, APP_TITLE, L"Unable to register the gitPrime shell menu.");
            LocalFree(argv);
            return 1;
        }

        LocalFree(argv);
        return 0;
    }

    if (_wcsicmp(argv[1], L"/unregister") == 0) {
        unregister_shell_menu();
        LocalFree(argv);
        return 0;
    }

    if (_wcsicmp(argv[1], L"about") == 0) {
        show_about_dialog();
        LocalFree(argv);
        return 0;
    }

    if (_wcsicmp(argv[1], L"commithere") == 0) {
        int result = show_commit_here_window();
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"benchstatus") == 0 && argc >= 3) {
        int result;
        normalize_directory(argv[2]);
        result = run_bench_status(argv[2]);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"benchlog") == 0 && argc >= 3) {
        int result;
        int commit_limit = (argc >= 4) ? _wtoi(argv[3]) : 5;
        normalize_directory(argv[2]);
        result = run_bench_log(argv[2], commit_limit);
        LocalFree(argv);
        return result;
    }

    if (argc < 3) {
        show_usage();
        LocalFree(argv);
        return 1;
    }

    normalize_directory(argv[2]);

    if (_wcsicmp(argv[1], L"createrepo") == 0) {
        int result = create_repo(argv[2], NULL) ? 0 : 1;
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"clone") == 0) {
        int result = show_clone_window(argv[2]);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"showlog") == 0) {
        int result = show_log_window(argv[2]);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"commit") == 0) {
        int result = show_commit_window(argv[2]);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"push") == 0) {
        wchar_t repo_root[MAX_PATH];
        int result = 1;
        BOOL resolved;
        repo_root[0] = L'\0';
        resolved = resolve_repo_root(argv[2], repo_root, ARRAYSIZE(repo_root));
        if (resolved && run_git_push_advanced(NULL, repo_root)) {
            result = 0;
        } else if (!resolved) {
            show_error_message(NULL, L"Push", L"Selected path is not inside a git repository.");
        }
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"pull") == 0) {
        int result = run_repo_command_window(argv[2], L"Pull", L"pull --ff-only", FALSE);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"switch") == 0) {
        wchar_t repo_root[MAX_PATH];
        int result = 1;
        if (resolve_repo_root(argv[2], repo_root, ARRAYSIZE(repo_root)) && launch_tortoisegit_switch_window(repo_root)) {
            result = 0;
        } else {
            show_error_message(NULL, L"Switch", L"Unable to launch the switch dialog.");
        }
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"reset") == 0) {
        int result = run_repo_command_window(argv[2], L"Reset", L"reset --hard HEAD", TRUE);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"rebase") == 0) {
        int result = run_repo_command_window(argv[2], L"Rebase", L"rebase @{u}", TRUE);
        LocalFree(argv);
        return result;
    }

    if (_wcsicmp(argv[1], L"compareworktree") == 0) {
        int result = compare_repo_worktree_window(argv[2]);
        LocalFree(argv);
        return result;
    }

    show_usage();
    LocalFree(argv);
    return 1;
}
