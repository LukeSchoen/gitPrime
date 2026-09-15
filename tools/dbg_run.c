/*
 * dbg_run - launch a process under a minimal debugger and print any
 * OutputDebugString output plus the final exit code.
 *
 * Used by the gitPrime smoke test harness to capture the built-in /test
 * failure message, which the app reports through OutputDebugStringW.
 */
#define _CRT_SECURE_NO_WARNINGS
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#ifndef DBG_PRINTEXCEPTION_C
#define DBG_PRINTEXCEPTION_C 0x40010006L
#endif

#ifndef DBG_PRINTEXCEPTION_WIDE_C
#define DBG_PRINTEXCEPTION_WIDE_C 0x4001000AL
#endif

static void print_utf8(FILE* stream, const wchar_t* text) {
    char buffer[8192];
    int written;

    if (!text) {
        return;
    }
    written = WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer, (int)sizeof(buffer) - 1, NULL, NULL);
    if (written <= 0) {
        return;
    }
    buffer[written - 1] = '\0';
    fputs(buffer, stream);
}

static void report_debug_string(HANDLE process, const void* remote, ULONG_PTR count, int unicode) {
    wchar_t wide[2048];
    char narrow[2048];
    SIZE_T length;
    SIZE_T bytes;
    SIZE_T i;

    if (!remote) {
        return;
    }

    fputs("DEBUG: ", stdout);
    if (unicode) {
        length = (SIZE_T)count;
        if (length > (sizeof(wide) / sizeof(wide[0])) - 1) {
            length = (sizeof(wide) / sizeof(wide[0])) - 1;
        }
        bytes = length * sizeof(wchar_t);
        if (!ReadProcessMemory(process, remote, wide, bytes, NULL)) {
            fputs("<unreadable debug string>\n", stdout);
            return;
        }
        wide[length] = L'\0';
        while (length > 0 && (wide[length - 1] == L'\n' || wide[length - 1] == L'\r')) {
            wide[--length] = L'\0';
        }
        print_utf8(stdout, wide);
    } else {
        length = (SIZE_T)count;
        if (length > sizeof(narrow) - 1) {
            length = sizeof(narrow) - 1;
        }
        if (!ReadProcessMemory(process, remote, narrow, length, NULL)) {
            fputs("<unreadable debug string>\n", stdout);
            return;
        }
        narrow[length] = '\0';
        for (i = 0; i < length; ++i) {
            if (narrow[i] == '\r' || narrow[i] == '\n') {
                narrow[i] = '\0';
                break;
            }
        }
        fputs(narrow, stdout);
    }
    fputs("\n", stdout);
    fflush(stdout);
}

int wmain(int argc, wchar_t** argv) {
    wchar_t command_line[32768];
    STARTUPINFOW startup;
    PROCESS_INFORMATION info;
    DEBUG_EVENT event;
    DWORD exit_code = 0;
    size_t offset;
    int i;
    BOOL running = TRUE;

    if (argc < 2) {
        fputs("usage: dbg_run <exe> [args...]\n", stderr);
        return 2;
    }

    command_line[0] = L'\0';
    for (i = 1; i < argc; ++i) {
        if (argv[i][0] == L'\0' || wcspbrk(argv[i], L" \t")) {
            if (wcscat_s(command_line, sizeof(command_line) / sizeof(command_line[0]), L"\"") != 0) {
                return 2;
            }
            if (wcscat_s(command_line, sizeof(command_line) / sizeof(command_line[0]), argv[i]) != 0) {
                return 2;
            }
            if (wcscat_s(command_line, sizeof(command_line) / sizeof(command_line[0]), L"\"") != 0) {
                return 2;
            }
        } else if (wcscat_s(command_line, sizeof(command_line) / sizeof(command_line[0]), argv[i]) != 0) {
            return 2;
        }
        if (i + 1 < argc && wcscat_s(command_line, sizeof(command_line) / sizeof(command_line[0]), L" ") != 0) {
            return 2;
        }
    }

    ZeroMemory(&startup, sizeof(startup));
    startup.cb = sizeof(startup);
    ZeroMemory(&info, sizeof(info));

    offset = wcslen(argv[1]);
    if (!CreateProcessW(argv[1], command_line, NULL, NULL, FALSE,
                        DEBUG_ONLY_THIS_PROCESS | CREATE_UNICODE_ENVIRONMENT,
                        NULL, NULL, &startup, &info)) {
        fprintf(stderr, "CreateProcess failed: %lu\n", GetLastError());
        return 2;
    }

    while (running) {
        ZeroMemory(&event, sizeof(event));
        if (!WaitForDebugEvent(&event, INFINITE)) {
            break;
        }

        switch (event.dwDebugEventCode) {
        case OUTPUT_DEBUG_STRING_EVENT:
            report_debug_string(info.hProcess,
                                event.u.DebugString.lpDebugStringData,
                                event.u.DebugString.nDebugStringLength,
                                event.u.DebugString.fUnicode ? 1 : 0);
            ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_CONTINUE);
            break;
        case EXCEPTION_DEBUG_EVENT:
            if (event.u.Exception.ExceptionRecord.ExceptionCode == DBG_PRINTEXCEPTION_C) {
                report_debug_string(info.hProcess,
                                    (const void*)event.u.Exception.ExceptionRecord.ExceptionInformation[1],
                                    (ULONG_PTR)event.u.Exception.ExceptionRecord.ExceptionInformation[0],
                                    0);
            } else if (event.u.Exception.ExceptionRecord.ExceptionCode == DBG_PRINTEXCEPTION_WIDE_C) {
                report_debug_string(info.hProcess,
                                    (const void*)event.u.Exception.ExceptionRecord.ExceptionInformation[1],
                                    (ULONG_PTR)event.u.Exception.ExceptionRecord.ExceptionInformation[0],
                                    1);
            }
            ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_EXCEPTION_NOT_HANDLED);
            break;
        case EXIT_PROCESS_DEBUG_EVENT:
            exit_code = event.u.ExitProcess.dwExitCode;
            running = FALSE;
            ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_CONTINUE);
            break;
        default:
            ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_CONTINUE);
            break;
        }
    }

    (void)offset;
    printf("EXITCODE: %lu\n", (unsigned long)exit_code);
    if (info.hThread) {
        CloseHandle(info.hThread);
    }
    if (info.hProcess) {
        CloseHandle(info.hProcess);
    }
    return (int)exit_code;
}
