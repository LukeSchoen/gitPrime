#define _CRT_SECURE_NO_WARNINGS
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif


#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <windowsx.h>
#include <ole2.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <strsafe.h>
#include <wchar.h>
#include <wctype.h>

#include "shell_extension.h"

#ifndef __IDispatch_FWD_DEFINED__
#define __IDispatch_FWD_DEFINED__
typedef struct IDispatch IDispatch;
#endif

#ifndef VT_EMPTY
typedef unsigned short VARTYPE;
typedef wchar_t* BSTR;
#define VT_EMPTY 0
#define VT_I4 3
#define VT_R8 5
#define VT_BSTR 8
#define VT_DISPATCH 9
#define VT_UI4 19
#define VT_I8 20
#define VT_UI8 21
#endif

#ifndef DISPATCH_METHOD
#define DISPATCH_METHOD 0x1
#define DISPATCH_PROPERTYGET 0x2
#endif

#ifndef V_VT
#define V_VT(X) ((X)->vt)
#define V_I4(X) ((X)->lVal)
#define V_I8(X) ((X)->llVal)
#define V_UI4(X) ((X)->ulVal)
#define V_UI8(X) ((X)->ullVal)
#define V_BSTR(X) ((X)->bstrVal)
#define V_DISPATCH(X) ((X)->pdispVal)
#endif

#ifndef _VARIANT_DEFINED
#define _VARIANT_DEFINED
typedef struct tagVARIANT {
    VARTYPE vt;
    WORD wReserved1;
    WORD wReserved2;
    WORD wReserved3;
    union {
        LONG lVal;
        LONGLONG llVal;
        ULONG ulVal;
        ULONGLONG ullVal;
        double dblVal;
        BSTR bstrVal;
        IDispatch* pdispVal;
        void* punkVal;
    };
} VARIANT;
typedef VARIANT VARIANTARG;
typedef VARIANT* LPVARIANT;
typedef VARIANTARG* LPVARIANTARG;
#endif

__declspec(dllimport) BSTR __stdcall SysAllocString(const wchar_t*);
__declspec(dllimport) void __stdcall SysFreeString(BSTR);
__declspec(dllimport) void __stdcall VariantInit(VARIANTARG*);
__declspec(dllimport) HRESULT __stdcall VariantClear(VARIANTARG*);
__declspec(dllimport) HRESULT __stdcall VariantChangeType(VARIANTARG*, VARIANTARG*, USHORT, VARTYPE);
__declspec(dllimport) HRESULT __stdcall PathCreateFromUrlW(LPCWSTR, LPWSTR, DWORD*, DWORD);
__declspec(dllimport) HRESULT __stdcall CoInitializeEx(LPVOID, DWORD);
__declspec(dllimport) void __stdcall CoUninitialize(void);
__declspec(dllimport) HRESULT __stdcall CLSIDFromProgID(LPCOLESTR, LPCLSID);
__declspec(dllimport) HRESULT __stdcall CoCreateInstance(REFCLSID, void*, DWORD, REFIID, void**);

#ifndef COINIT_APARTMENTTHREADED
#define COINIT_APARTMENTTHREADED 0x2
#endif

#ifndef RPC_E_CHANGED_MODE
#define RPC_E_CHANGED_MODE ((HRESULT)0x80010106L)
#endif

#ifndef CLSCTX_LOCAL_SERVER
#define CLSCTX_LOCAL_SERVER 0x4
#endif

#ifndef _DISPPARAMS_DEFINED
#define _DISPPARAMS_DEFINED
typedef struct tagDISPPARAMS {
    VARIANTARG* rgvarg;
    LONG* rgdispidNamedArgs;
    UINT cArgs;
    UINT cNamedArgs;
} DISPPARAMS;
#endif

#ifndef _EXCEPINFO_DEFINED
#define _EXCEPINFO_DEFINED
typedef struct tagEXCEPINFO {
    WORD wCode;
    WORD wReserved;
    BSTR bstrSource;
    BSTR bstrDescription;
    BSTR bstrHelpFile;
    DWORD dwHelpContext;
    void* pvReserved;
    HRESULT (STDMETHODCALLTYPE* pfnDeferredFillIn)(struct tagEXCEPINFO*);
    HRESULT scode;
} EXCEPINFO;
#endif

#ifndef __IDispatch_INTERFACE_DEFINED__
#define __IDispatch_INTERFACE_DEFINED__
typedef struct ITypeInfo ITypeInfo;
typedef struct IDispatchVtbl {
    HRESULT (STDMETHODCALLTYPE* QueryInterface)(IDispatch*, REFIID, void**);
    ULONG (STDMETHODCALLTYPE* AddRef)(IDispatch*);
    ULONG (STDMETHODCALLTYPE* Release)(IDispatch*);
    HRESULT (STDMETHODCALLTYPE* GetTypeInfoCount)(IDispatch*, UINT*);
    HRESULT (STDMETHODCALLTYPE* GetTypeInfo)(IDispatch*, UINT, LCID, ITypeInfo**);
    HRESULT (STDMETHODCALLTYPE* GetIDsOfNames)(IDispatch*, REFIID, wchar_t**, UINT, LCID, LONG*);
    HRESULT (STDMETHODCALLTYPE* Invoke)(IDispatch*, LONG, REFIID, LCID, WORD, DISPPARAMS*, VARIANT*, EXCEPINFO*, UINT*);
} IDispatchVtbl;
struct IDispatch {
    const IDispatchVtbl* lpVtbl;
};
#endif

static const IID GITPRIME_IID_IDispatch = { 0x00020400, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID GITPRIME_IID_NULL = { 0x00000000, 0x0000, 0x0000, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } };

#define APP_TITLE L"gitPrime"
#define IDC_LOG_LIST 1001
#define IDC_LOG_DETAILS 1002
#define IDC_LOG_REFRESH 1003
#define IDC_LOG_PATH 1004
#define IDC_LOG_CHANGES_GROUP 1005
#define IDC_LOG_CHANGES_HEADER 1006
#define IDC_LOG_CHANGES_VIEW 1007
#define IDC_LOG_FILTERS 1008
#define IDC_LOG_FILTER_ICON 1009
#define IDC_COMMIT_MESSAGE 1101
#define IDC_COMMIT_STATUS 1102
#define IDC_COMMIT_SUBMIT 1103
#define IDC_COMMIT_PATH 1104
#define IDC_COMMIT_BRANCH_LABEL 1105
#define IDC_COMMIT_BRANCH 1106
#define IDC_COMMIT_NEW_BRANCH 1107
#define IDC_COMMIT_MESSAGE_GROUP 1108
#define IDC_COMMIT_AMEND 1109
#define IDC_COMMIT_AUTHOR_DATE 1110
#define IDC_COMMIT_AUTHOR 1111
#define IDC_COMMIT_SIGNOFF 1112
#define IDC_COMMIT_CHANGES_GROUP 1113
#define IDC_COMMIT_FILTERS 1114
#define IDC_COMMIT_STAGING 1115
#define IDC_COMMIT_SHOW_UNVERSIONED 1116
#define IDC_COMMIT_NO_SUBMODULES 1117
#define IDC_COMMIT_SHOW_PROJECT 1118
#define IDC_COMMIT_MESSAGE_ONLY 1119
#define IDC_COMMIT_CANCEL 1120
#define IDC_COMMIT_HELP 1121
#define IDC_COMMIT_COUNTS 1122
#define IDC_COMMIT_BRANCH_VALUE 1123
#define IDC_COMMIT_NEW_BRANCH_ON 1124
#define IDC_COMMIT_NEW_BRANCH_OFF 1125
#define IDC_COMMIT_AMEND_ON 1126
#define IDC_COMMIT_AMEND_OFF 1127
#define IDC_COMMIT_SHOW_PROJECT_ON 1128
#define IDC_COMMIT_SHOW_PROJECT_OFF 1129
#define IDC_CLONE_URL 1201
#define IDC_CLONE_TARGET 1202
#define IDC_CLONE_STATUS 1203
#define IDC_CLONE_SUBMIT 1204
#define IDC_CLONE_NAME 1205
#define ID_COMMIT_CONTEXT_REVERT 40001
#define ID_COMMIT_CONTEXT_OPEN_FOLDER 40002
#define ID_COMMIT_CONTEXT_COPY_AS_TEXT 40003
#define ID_COMMIT_CONTEXT_REFRESH 40004
#define ID_COMMIT_CONTEXT_COMPARE_WORKTREE 40005
#define ID_LOG_CONTEXT_COMMIT 40101
#define ID_LOG_CONTEXT_PUSH 40102
#define ID_LOG_CONTEXT_PULL 40103
#define ID_LOG_CONTEXT_RESET_TO 40104
#define ID_LOG_CONTEXT_REBASE_ONTO 40105
#define ID_LOG_CONTEXT_COMPARE_WORKTREE 40106
#define ID_LOG_CONTEXT_REFRESH 40107
#define ID_LOG_CONTEXT_SWITCH 40108
#define ID_LOG_CONTEXT_CREATE_BRANCH 40109
#define ID_LOG_CONTEXT_DELETE_BRANCH 40110
#define ID_LOG_CONTEXT_FETCH 40111
#define IDC_COMMIT_CHANGES_HEADER 1130
#define IDC_COMMIT_FILTER_ICON 1131
#define IDT_COMMIT_FILTER_REFRESH 50001
#define IDT_COMMIT_STATUS_REFRESH 50002

#define CHV_MAX_COLUMNS 5
#define CHV_MSG_SET_COLUMNS (WM_APP + 301)
#define CHV_MSG_SET_SORT (WM_APP + 302)
#define CHV_MSG_GET_HEIGHT (WM_APP + 303)
#define CHV_MSG_GET_COLUMN_WIDTH (WM_APP + 304)
#define CHV_MSG_COLUMN_CLICKED (WM_APP + 305)
#define CHV_MSG_ROW_CLICKED (WM_APP + 306)
#define CHV_MSG_ROW_DBLCLICK (WM_APP + 307)
#define CHV_MSG_SPACE_TOGGLE (WM_APP + 308)
#define CHV_MSG_ENTER_ACTIVATE (WM_APP + 309)
#define CHV_MSG_SET_HOFFSET (WM_APP + 310)
#define CHV_MSG_GET_TOTAL_WIDTH (WM_APP + 311)
#define CHV_MSG_LOAD_VISIBLE_STATS (WM_APP + 312)
#define COMMIT_MSG_EXECUTE (WM_APP + 350)
#define COMMIT_CANCEL_MSG_EXECUTE (WM_APP + 351)
#define LOG_MSG_LOAD_ENTRIES (WM_APP + 360)
#define LOG_MSG_LOAD_CHANGES (WM_APP + 361)
#define CLONE_MSG_FOCUS_NAME (WM_APP + 370)
#define IDC_COMMIT_PROGRESS_LABEL 1140
#define IDC_COMMIT_PROGRESS_BAR 1141
#define IDT_COMMIT_PROGRESS_ANIMATE 50003
#define COMMIT_PROGRESS_POS_PROP L"gitPrimeCommitProgressPos"
#define COMMIT_PROGRESS_TARGET_PROP L"gitPrimeCommitProgressTarget"
#define PUSH_PROGRESS_DELAY_MS 1500
#define CLONE_PROGRESS_DELAY_MS 1000
#ifndef PBS_MARQUEE
#define PBS_MARQUEE 0x08
#endif
#ifndef PBM_SETMARQUEE
#define PBM_SETMARQUEE (WM_USER + 10)
#endif

typedef struct {
    wchar_t hash[65];
    wchar_t parents[4][65];
    int parent_count;
    wchar_t author[128];
    wchar_t date[32];
    wchar_t time[16];
    wchar_t refs[512];
    wchar_t subject[512];
    int graph_lane;
    unsigned int active_lanes;
    unsigned int merge_lanes;
} CommitEntry;

typedef struct CommitWindowState CommitWindowState;

typedef struct {
    wchar_t repo_path[MAX_PATH];
    wchar_t current_branch[128];
    HWND hwnd;
    HWND list;
    HWND details;
    HWND path_label;
    HWND filters;
    HWND filter_icon;
    HWND changes_group;
    HWND changes_header;
    CommitWindowState* changes_state;
    CommitEntry* commits;
    size_t commit_count;
    int selected_index;
    int pending_log_changes_index;
    int log_scroll;
    int horizontal_scroll;
    int changes_height;
    BOOL splitter_drag_active;
    int splitter_origin_y;
    int splitter_origin_value;
    int max_lane;
    int graph_width;
    int message_width;
    int author_width;
    int date_width;
    int time_width;
    int resizing_column;
    int resize_origin_x;
    int resize_origin_width;
    HBITMAP back_bitmap;
    int back_width;
    int back_height;
    BOOL has_working_tree_changes;
} LogWindowState;

typedef struct {
    wchar_t path[2048];
    BOOL collapsed;
} CollapsedFolderState;

typedef struct {
    wchar_t text[5][2048];
    LPARAM l_param;
    BOOL checked;
    BOOL selected;
    int tree_depth;
    BOOL is_folder_row;
    BOOL history_stats_loaded;
} CommitListRow;

typedef struct CommitWindowState {
    wchar_t repo_path[MAX_PATH];
    wchar_t initial_path[MAX_PATH];
    wchar_t scope_prefix[MAX_PATH];
    wchar_t branch[128];
    HWND hwnd;
    HWND branch_value;
    HWND branch_edit;
    HWND message_group;
    HWND changes_group;
    HWND filters;
    HWND filter_icon;
    HWND changes_header;
    HWND file_list;
    HWND counts;
    HWND edit;
    BOOL refresh_flash_pending;
    int sort_column;
    BOOL sort_ascending;
    CollapsedFolderState* collapsed_folders;
    size_t collapsed_folder_count;
    size_t collapsed_folder_capacity;
    BOOL has_synthetic_headers;
    BOOL suppress_check_events;
    CommitListRow* rows;
    size_t row_count;
    size_t row_capacity;
    int selection_anchor;
    BOOL drag_select_active;
    BOOL drag_select_box_visible;
    BOOL suppress_file_list_invalidate;
    POINT drag_select_start;
    POINT drag_select_end;
    int horizontal_scroll;
    int message_height;
    /* 0 means the default row height; the log window asks for tighter rows. */
    int view_row_height;
    BOOL splitter_drag_active;
    int splitter_origin_y;
    int splitter_origin_value;
    int modified_count;
    int unversioned_count;
    BOOL read_only_history;
    wchar_t history_commit_hash[65];
    HWND progress_hwnd;
    HWND progress_label;
    HWND progress_bar;
    DWORD progress_started_tick;
    BOOL commit_in_progress;
    BOOL progress_visible_for_operation;
    HBITMAP changes_back_bitmap;
    int changes_back_width;
    int changes_back_height;
} CommitWindowState;

typedef struct {
    int width;
    wchar_t title[48];
} ChangesHeaderColumn;

typedef struct {
    ChangesHeaderColumn columns[CHV_MAX_COLUMNS];
    int column_count;
    int sort_column;
    BOOL sort_ascending;
    int resize_column;
    int resize_origin_x;
    int resize_origin_width;
    int resize_pending_width;
    int horizontal_offset;
    BOOL mouse_captured;
} ChangesHeaderState;

typedef struct {
    wchar_t initial_path[MAX_PATH];
    wchar_t default_url[1024];
    wchar_t default_target[MAX_PATH];
    wchar_t default_name[MAX_PATH];
    HWND hwnd;
    HWND url_edit;
    HWND target_edit;
    HWND name_edit;
} CloneWindowState;

typedef struct {
    HWND owner;
    HWND hwnd;
    HWND label;
    HWND bar;
    HWND rate_label;
    DWORD started_tick;
    const wchar_t* title;
} OperationProgressState;

typedef struct {
    wchar_t code[3];
    wchar_t path[2048];
    wchar_t added_text[32];
    wchar_t removed_text[32];
    int added_lines;
    int removed_lines;
    BOOL binary;
} CommitStatusEntry;

typedef enum {
    COMMIT_ENTRY_RENDER_WORKTREE,
    COMMIT_ENTRY_RENDER_HISTORY
} CommitEntryRenderMode;

typedef struct {
    wchar_t path[2048];
    wchar_t added[32];
    wchar_t removed[32];
} HistoryNumstatEntry;

typedef struct {
    char** paths;
    char** hashes;
    size_t path_count;
    size_t path_capacity;
} FastStagePathList;

typedef struct {
    wchar_t repo_path[MAX_PATH];
    wchar_t input_file[MAX_PATH];
    wchar_t output_file[MAX_PATH];
    DWORD exit_code;
} FastStageWorker;

static HINSTANCE g_instance;
static wchar_t GIT_EXE[MAX_PATH];
static HBRUSH g_commit_background_brush;
static HBRUSH g_commit_edit_brush;
static HBRUSH g_night_input_focus_brush;
static HBRUSH g_commit_filter_idle_brush;
static HBITMAP g_menu_commit_bitmap;
static HBITMAP g_menu_push_bitmap;
static HBITMAP g_menu_pull_bitmap;
static HBITMAP g_menu_fetch_bitmap;
static HBITMAP g_menu_switch_bitmap;
static HBITMAP g_menu_compare_bitmap;
static HBITMAP g_menu_reset_bitmap;
static HBITMAP g_menu_rebase_bitmap;
static HBITMAP g_menu_refresh_bitmap;
static HBITMAP g_menu_revert_bitmap;
static HBITMAP g_menu_folder_bitmap;
static HBITMAP g_menu_textfile_bitmap;
static HIMAGELIST g_commit_checkbox_image_list;
static int g_commit_checkbox_image_size;
static const wchar_t* COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP = L"gitPrimeCommitSuppressNextCtrlChar";
static wchar_t g_test_failure_message[512];
static unsigned long long g_git_process_count;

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

static BOOL find_tortoisegit_merge_path(wchar_t* output, size_t output_count) {
    return find_executable_path(L"TortoiseGitMerge.exe", L"TortoiseGit\\bin\\TortoiseGitMerge.exe", output, output_count);
}

static BOOL find_tortoisegiti_diff_path(wchar_t* output, size_t output_count) {
    return find_executable_path(L"TortoiseGitIDiff.exe", L"TortoiseGit\\bin\\TortoiseGitIDiff.exe", output, output_count);
}

/* Shared night-theme roles: content surfaces sink below the page; selection stays visible. */
#define NIGHT_WINDOW RGB(10, 10, 10)
#define NIGHT_SURFACE RGB(0, 0, 0)
#define NIGHT_RAISED RGB(0, 0, 0)
#define NIGHT_HOVER RGB(6, 6, 6)
#define NIGHT_SELECTED RGB(38, 38, 38)
#define NIGHT_SEPARATOR RGB(4, 4, 4)
#define NIGHT_BORDER RGB(24, 24, 24)
/* Checked commit toggles (New Branch / Amend Last / Whole Project) read brighter than the shared selected surface. */
#define NIGHT_TOGGLE_ON RGB(58, 58, 58)
#define NIGHT_TOGGLE_ON_BORDER RGB(124, 124, 124)
#define NIGHT_PRIMARY RGB(160, 160, 160)
#define NIGHT_BRIGHT RGB(255, 255, 255)
#define NIGHT_TEXT RGB(104, 104, 104)
#define NIGHT_HEADING RGB(72, 72, 72)
/* Show Log messages step down from the current-branch tip, which stays the brightest row. */
#define NIGHT_LOG_MESSAGE RGB(88, 88, 88)
/* Show Log date days sit halfway between the primary and tertiary tones. */
#define NIGHT_LOG_DATE_DAY RGB(104, 104, 104)
#define NIGHT_SECONDARY RGB(64, 64, 64)
#define NIGHT_DIM RGB(48, 48, 48)
#define NIGHT_GRAPH RGB(48, 57, 50)
/* Show Log ref pills: branch tips read red, every other ref reads green. */
#define NIGHT_BRANCH_FILL RGB(214, 42, 42)
#define NIGHT_BRANCH_TEXT RGB(255, 246, 245)
#define NIGHT_REF_FILL RGB(70, 206, 99)
#define NIGHT_REF_TEXT RGB(9, 32, 15)
/* The commit window's branch label keeps the older muted tone. */
#define NIGHT_BRANCH_LABEL RGB(140, 105, 103)
#define NIGHT_ADD RGB(106, 139, 112)
#define NIGHT_DELETE RGB(151, 108, 108)
#define NIGHT_EDIT RGB(143, 130, 94)
#define NIGHT_EDIT_DIM RGB(91, 84, 64)
#define NIGHT_ADD_DIM RGB(74, 96, 79)

static COLORREF g_commit_background_color = NIGHT_WINDOW;
static COLORREF g_commit_panel_color = NIGHT_SURFACE;
static COLORREF g_commit_filter_idle_color = NIGHT_SURFACE;
static COLORREF g_commit_filter_idle_border_color = NIGHT_BORDER;
static COLORREF g_commit_text_color = NIGHT_TEXT;
static COLORREF g_commit_header_color = NIGHT_RAISED;
static COLORREF g_commit_group_border_color = NIGHT_BORDER;
static COLORREF g_commit_header_bg_color = NIGHT_RAISED;
static COLORREF g_commit_header_divider_color = NIGHT_SEPARATOR;
static COLORREF g_commit_header_text_color = NIGHT_HEADING;
static COLORREF g_commit_checkbox_fill_color = NIGHT_SURFACE;
static COLORREF g_commit_checkbox_border_color = NIGHT_BORDER;
static COLORREF g_commit_row_selected_color = NIGHT_SELECTED;
static COLORREF g_commit_muted_text_color = NIGHT_SECONDARY;
static COLORREF g_commit_tertiary_text_color = NIGHT_DIM;
static COLORREF g_commit_graph_color = NIGHT_GRAPH;
static COLORREF g_commit_drag_box_color = NIGHT_SECONDARY;
static COLORREF g_commit_button_submit_disabled_color = NIGHT_SURFACE;
static COLORREF g_commit_button_submit_pressed_color = NIGHT_SELECTED;
static COLORREF g_commit_button_submit_normal_color = NIGHT_RAISED;
static COLORREF g_commit_button_toggle_disabled_color = NIGHT_SURFACE;
static COLORREF g_commit_button_toggle_active_color = NIGHT_SELECTED;
static COLORREF g_commit_button_toggle_on_color = NIGHT_TOGGLE_ON;
static COLORREF g_commit_button_toggle_on_border_color = NIGHT_TOGGLE_ON_BORDER;
static COLORREF g_commit_button_toggle_on_text_color = NIGHT_TEXT;
static COLORREF g_commit_button_toggle_normal_color = NIGHT_RAISED;
static COLORREF g_commit_button_project_off_color = NIGHT_RAISED;
static COLORREF g_commit_button_project_off_border_color = NIGHT_BORDER;
static COLORREF g_commit_button_default_disabled_color = NIGHT_SURFACE;
static COLORREF g_commit_button_default_pressed_color = NIGHT_SELECTED;
static COLORREF g_commit_button_default_normal_color = NIGHT_RAISED;
static COLORREF g_commit_button_text_disabled_color = NIGHT_DIM;
static COLORREF g_commit_button_text_normal_color = NIGHT_SECONDARY;
static COLORREF g_commit_label_tone_color = NIGHT_HEADING;
static COLORREF g_commit_branch_accent_color = NIGHT_BRANCH_LABEL;
static COLORREF g_commit_counts_secondary_text_color = NIGHT_SECONDARY;
static COLORREF g_commit_size_preview_color = NIGHT_SECONDARY;
static COLORREF g_commit_size_preview_unit_color = NIGHT_DIM;
static COLORREF g_type_add_color = NIGHT_ADD;
static COLORREF g_type_del_color = NIGHT_DELETE;
static COLORREF g_type_edit_color = NIGHT_EDIT;
static COLORREF g_type_edit_soft_color = NIGHT_EDIT_DIM;
static COLORREF g_type_add_dim_color = NIGHT_ADD_DIM;
static COLORREF g_lines_add_color = NIGHT_ADD;
static COLORREF g_lines_del_color = NIGHT_DELETE;

/* The changes grid is the commit window's primary decision surface. */
static COLORREF g_changes_header_text_color = RGB(72, 72, 72);
static COLORREF g_changes_path_text_color = RGB(164, 164, 164);
static COLORREF g_changes_detail_text_color = RGB(128, 128, 128);
static COLORREF g_changes_add_color = RGB(125, 211, 142);
static COLORREF g_changes_delete_color = RGB(239, 137, 137);
static COLORREF g_changes_edit_color = RGB(235, 205, 112);
static COLORREF g_changes_edit_soft_color = RGB(202, 181, 109);
static COLORREF g_changes_size_text_color = RGB(144, 144, 144);
static COLORREF g_changes_size_unit_color = RGB(104, 104, 104);

static COLORREF g_commit_primary_text_color = NIGHT_PRIMARY;
/* The commit carrying the current-branch pill is the Show Log headline row. */
static COLORREF g_commit_tip_subject_color = NIGHT_BRIGHT;
static COLORREF g_log_message_text_color = NIGHT_LOG_MESSAGE;
/* The day number is the log date column's primary scanning cue. */
static COLORREF g_log_date_day_text_color = NIGHT_LOG_DATE_DAY;
static const COLORREF g_log_lane_colors[] = {
    NIGHT_GRAPH, RGB(60, 71, 64), RGB(70, 79, 71), RGB(58, 70, 62),
    RGB(68, 76, 69), RGB(59, 68, 62), RGB(72, 81, 73), RGB(62, 74, 66)
};

static HFONT g_ui_font;
static HFONT g_ui_bold_font;
static HFONT g_ui_small_font;
static WNDPROC g_commit_message_edit_prev_proc;
static WNDPROC g_commit_group_box_prev_proc;
static WNDPROC g_commit_filter_edit_prev_proc;
static int commit_changes_view_sync_scrollbar(HWND hwnd, CommitWindowState* state);
static BOOL register_commit_toggle_button_class(void);
static LRESULT CALLBACK commit_toggle_button_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static LRESULT CALLBACK commit_group_box_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static LRESULT CALLBACK commit_filter_edit_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static BOOL commit_message_consume_suppressed_char(HWND hwnd, WPARAM w_param);
static BOOL commit_text_edit_handle_control_key(HWND hwnd, WPARAM w_param);
static int commit_list_next_selected(CommitWindowState* state, int after);
static void show_commit_list_context_menu(CommitWindowState* state, int x, int y);
static LRESULT CALLBACK log_graph_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static LRESULT CALLBACK log_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
static BOOL register_log_graph_view_class(void);
static void load_log_commit_changes(LogWindowState* state, int index);
static void layout_log_window(LogWindowState* state);
static void show_log_changes_loading(LogWindowState* state, int index, const wchar_t* text);
static void finish_log_changes_load(LogWindowState* state);
static void load_visible_history_numstats(CommitWindowState* state, HWND hwnd);
static void load_log_entries(LogWindowState* state);
static void build_log_context_menu(LogWindowState* state, HMENU menu);
static void show_log_context_menu(LogWindowState* state, int x, int y);
static BOOL run_repo_operation_with_output(HWND owner, const wchar_t* repo_path, const wchar_t* title, const wchar_t* arguments);
typedef enum PreferredAppMode {
    APP_MODE_DEFAULT,
    APP_MODE_ALLOW_DARK,
    APP_MODE_FORCE_DARK,
    APP_MODE_FORCE_LIGHT,
    APP_MODE_MAX
} PreferredAppMode;
typedef PreferredAppMode(WINAPI* SetPreferredAppModeFn)(PreferredAppMode app_mode);
typedef BOOL(WINAPI* AllowDarkModeForWindowFn)(HWND hwnd, BOOL allow);
typedef VOID(WINAPI* FlushMenuThemesFn)(VOID);
typedef HRESULT(WINAPI* SetWindowThemeFn)(HWND hwnd, LPCWSTR sub_app_name, LPCWSTR sub_id_list);
static SetPreferredAppModeFn g_set_preferred_app_mode;
static AllowDarkModeForWindowFn g_allow_dark_mode_for_window;
static FlushMenuThemesFn g_flush_menu_themes;
static SetWindowThemeFn g_set_window_theme;
static void refresh_commit_status(CommitWindowState* state);
static void perform_commit(CommitWindowState* state);
static void handle_commit_global_hotkey(HWND target, WPARAM key);
static void handle_clone_global_hotkey(HWND target, WPARAM key);
static void apply_commit_sort(CommitWindowState* state);
static const wchar_t* commit_item_path_param(CommitWindowState* state, int index);
static const wchar_t* commit_item_folder_path_param(CommitWindowState* state, int index);
static BOOL path_is_within_folder(const wchar_t* item_path, const wchar_t* folder_path);
static void ensure_commit_checkbox_imagelist(HWND list_view);
static int commit_list_row_count(CommitWindowState* state);
static CommitListRow* commit_list_row_at(CommitWindowState* state, int index);
static void commit_list_set_check(CommitWindowState* state, int index, BOOL checked);
static BOOL commit_list_get_check(CommitWindowState* state, int index);
static void commit_list_select_only(CommitWindowState* state, int index);
static void commit_list_select_range(CommitWindowState* state, int a, int b);
static void commit_list_toggle_selected(CommitWindowState* state, int index);
static void commit_list_clear_selection(CommitWindowState* state);
static void update_commit_counts(HWND label, int selected, int modified, int unversioned);
static void draw_commit_counts_label(const DRAWITEMSTRUCT* dis);
static BOOL copy_commit_selection_as_text(CommitWindowState* state);
static void update_commit_counts_from_state(CommitWindowState* state);
static void free_commit_changes_back_buffer(CommitWindowState* state);
static void begin_commit_button_push_visual(CommitWindowState* state);
static void end_commit_button_push_visual(CommitWindowState* state);
static void begin_cancel_button_push_visual(CommitWindowState* state);
static void end_cancel_button_push_visual(CommitWindowState* state);
static void queue_commit_execution(CommitWindowState* state);
static void queue_cancel_execution(CommitWindowState* state);
static BOOL is_folder_collapsed(CommitWindowState* state, const wchar_t* folder_path);
static void apply_native_dark_mode(HWND hwnd);
static void append_commit_timing_log(const wchar_t* label);
static int show_commit_window(const wchar_t* path);
static int show_commit_window_owned(const wchar_t* path, HWND owner);
static int show_commit_here_window(void);
static void open_selected_commit_file_diff(CommitWindowState* state, int index);
static void handle_log_global_hotkey(HWND target, WPARAM key);
static void build_repo_window_title(const wchar_t* repo_root, const wchar_t* page, wchar_t* output, size_t output_count);
static COLORREF log_entry_message_color(LogWindowState* state, const CommitEntry* entry);
static void format_log_date_day_month_year(const wchar_t* field_date, wchar_t* out, size_t out_count);
static void format_log_time_ampm(const wchar_t* field_time, wchar_t* out, size_t out_count);
static BOOL apply_creation_window_title(HWND hwnd, LPARAM l_param);
static int parse_commit_stat_cell(const wchar_t* text);
static int __cdecl commit_status_entry_compare_qsort(const void* left_ptr, const void* right_ptr);
static void render_commit_entries(
    CommitWindowState* state,
    CommitStatusEntry* entries,
    size_t entry_count,
    CommitEntryRenderMode mode,
    BOOL force_flat,
    int* item_count,
    int* modified_count,
    int* unversioned_count);

static BOOL build_app_sibling_path(const wchar_t* file_name, wchar_t* output, size_t output_count) {
    wchar_t path[MAX_PATH];

    if (!file_name || !output || output_count == 0) {
        return FALSE;
    }
    if (GetModuleFileNameW(NULL, path, ARRAYSIZE(path)) == 0) {
        return FALSE;
    }
    if (!PathRemoveFileSpecW(path)) {
        return FALSE;
    }
    return SUCCEEDED(StringCchPrintfW(output, output_count, L"%s\\%s", path, file_name));
}

static HBITMAP create_app_menu_bitmap_from_icon(const wchar_t* icon_relative_path) {
    wchar_t icon_path[MAX_PATH];
    int size;
    HICON icon;
    HDC screen_dc;
    HDC memory_dc;
    BITMAPINFO bitmap_info;
    void* bits = NULL;
    HBITMAP bitmap;
    HBITMAP old_bitmap;

    if (!build_app_sibling_path(icon_relative_path, icon_path, ARRAYSIZE(icon_path))) {
        return NULL;
    }
    size = GetSystemMetrics(SM_CXMENUCHECK);
    if (size <= 0) {
        size = 16;
    }
    icon = (HICON)LoadImageW(NULL, icon_path, IMAGE_ICON, size, size, LR_LOADFROMFILE);
    if (!icon) {
        return NULL;
    }
    screen_dc = GetDC(NULL);
    if (!screen_dc) {
        DestroyIcon(icon);
        return NULL;
    }
    memory_dc = CreateCompatibleDC(screen_dc);
    if (!memory_dc) {
        ReleaseDC(NULL, screen_dc);
        DestroyIcon(icon);
        return NULL;
    }
    ZeroMemory(&bitmap_info, sizeof(bitmap_info));
    bitmap_info.bmiHeader.biSize = sizeof(bitmap_info.bmiHeader);
    bitmap_info.bmiHeader.biWidth = size;
    bitmap_info.bmiHeader.biHeight = -size;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;
    bitmap = CreateDIBSection(screen_dc, &bitmap_info, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bitmap) {
        DeleteDC(memory_dc);
        ReleaseDC(NULL, screen_dc);
        DestroyIcon(icon);
        return NULL;
    }
    old_bitmap = (HBITMAP)SelectObject(memory_dc, bitmap);
    if (bits) {
        ZeroMemory(bits, (size_t)size * (size_t)size * 4);
    }
    DrawIconEx(memory_dc, 0, 0, icon, size, size, 0, NULL, DI_NORMAL);
    SelectObject(memory_dc, old_bitmap);
    if (bits) {
        DWORD* pixels = (DWORD*)bits;
        int i;
        for (i = 0; i < size * size; ++i) {
            if ((pixels[i] & 0xFF000000) == 0 && (pixels[i] & 0x00FFFFFF) != 0) {
                pixels[i] |= 0xFF000000;
            }
        }
    }
    DeleteDC(memory_dc);
    ReleaseDC(NULL, screen_dc);
    DestroyIcon(icon);
    return bitmap;
}

static HBITMAP get_app_menu_bitmap(HBITMAP* cache, const wchar_t* icon_relative_path) {
    if (!cache) {
        return NULL;
    }
    if (!*cache) {
        *cache = create_app_menu_bitmap_from_icon(icon_relative_path);
    }
    return *cache;
}

static void append_icon_menu_item(HMENU menu, UINT id, const wchar_t* text, UINT flags, HBITMAP bitmap) {
    MENUITEMINFOW item;
    if (!menu) {
        return;
    }
    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_ID | MIIM_STRING | MIIM_FTYPE | MIIM_STATE;
    item.fType = MFT_STRING;
    item.fState = (flags & MF_GRAYED) ? MFS_GRAYED : MFS_ENABLED;
    item.wID = id;
    item.dwTypeData = (LPWSTR)text;
    InsertMenuItemW(menu, GetMenuItemCount(menu), TRUE, &item);
    if (bitmap) {
        ZeroMemory(&item, sizeof(item));
        item.cbSize = sizeof(item);
        item.fMask = MIIM_BITMAP;
        item.hbmpItem = bitmap;
        SetMenuItemInfoW(menu, id, FALSE, &item);
    }
}

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

static BOOL commit_list_has_changes(CommitWindowState* state) {
    int row_count;
    int i;

    if (!state) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        const wchar_t* path = commit_item_path_param(state, i);
        const wchar_t* folder = commit_item_folder_path_param(state, i);
        if ((path && path[0]) || (folder && folder[0])) {
            return TRUE;
        }
    }

    return FALSE;
}

static BOOL commit_window_is_amend_checked(CommitWindowState* state) {
    HWND amend;
    if (!state || !state->hwnd) {
        return FALSE;
    }
    amend = GetDlgItem(state->hwnd, IDC_COMMIT_AMEND_ON);
    return amend && (SendMessageW(amend, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

static BOOL contains_case_insensitive(const wchar_t* haystack, const wchar_t* needle) {
    size_t hay_len;
    size_t needle_len;
    size_t i;
    size_t j;

    if (!needle || !needle[0]) {
        return TRUE;
    }
    if (!haystack || !haystack[0]) {
        return FALSE;
    }

    hay_len = wcslen(haystack);
    needle_len = wcslen(needle);
    if (needle_len > hay_len) {
        return FALSE;
    }

    for (i = 0; i + needle_len <= hay_len; ++i) {
        BOOL matches = TRUE;
        for (j = 0; j < needle_len; ++j) {
            if (towlower(haystack[i + j]) != towlower(needle[j])) {
                matches = FALSE;
                break;
            }
        }
        if (matches) {
            return TRUE;
        }
    }

    return FALSE;
}

static void update_commit_submit_enabled(CommitWindowState* state) {
    HWND submit;
    if (!state || !state->hwnd) {
        return;
    }
    submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
    if (!submit) {
        return;
    }
    EnableWindow(submit, commit_list_has_changes(state) || commit_window_is_amend_checked(state));
}

static void normalize_commit_pathspec(wchar_t* path, size_t path_count);
static const wchar_t* path_extension(const wchar_t* path);
static BOOL is_image_file_path(const wchar_t* path);
static BOOL run_git_redirect_files(const wchar_t* repo_path, const wchar_t* arguments, const wchar_t* stdin_file, const wchar_t* stdout_file, DWORD* exit_code);
static BOOL get_file_size_from_worktree(const wchar_t* repo_path, const wchar_t* path, ULONGLONG* size_out);
static BOOL get_blob_size_from_git(const wchar_t* repo_path, const wchar_t* revision, const wchar_t* path, ULONGLONG* size_out);
static void format_file_size_preview(ULONGLONG size_bytes, wchar_t* out, size_t out_count);
static BOOL is_size_preview_text(const wchar_t* text);
static BOOL split_size_preview_text(const wchar_t* text, wchar_t* number_part, size_t number_count, wchar_t* unit_part, size_t unit_count);
static BOOL count_worktree_text_lines(const wchar_t* repo_path, const wchar_t* path, int* line_count_out);
static BOOL unquote_git_status_path(const wchar_t* input, wchar_t* output, size_t output_count);
static void set_binary_size_cells(
    const wchar_t* repo_path,
    const wchar_t* path,
    const wchar_t* code,
    wchar_t* added,
    size_t added_count,
    wchar_t* removed,
    size_t removed_count);

static wchar_t* duplicate_wide(const wchar_t* text) {
    size_t length;
    wchar_t* copy;

    if (!text) {
        return NULL;
    }

    length = wcslen(text);
    copy = (wchar_t*)calloc(length + 1, sizeof(wchar_t));
    if (!copy) {
        return NULL;
    }

    wcscpy(copy, text);
    return copy;
}

static void show_error_message(HWND owner, const wchar_t* title, const wchar_t* message) {
    MessageBoxW(owner, message, title, MB_OK | MB_ICONERROR);
}

static void ensure_ui_font(void) {
    HDC screen_dc;
    int dpi;
    int height;
    int small_height;

    if (g_ui_font && g_ui_bold_font && g_ui_small_font) {
        return;
    }

    screen_dc = GetDC(NULL);
    dpi = screen_dc ? GetDeviceCaps(screen_dc, LOGPIXELSY) : 96;
    if (screen_dc) {
        ReleaseDC(NULL, screen_dc);
    }

    /* 13pt is about 17px at 96 DPI: compact without sacrificing scanability. */
    height = -MulDiv(13, dpi, 72);
    small_height = -MulDiv(12, dpi, 72);
    if (!g_ui_font) {
        g_ui_font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
    if (!g_ui_bold_font) {
        g_ui_bold_font = CreateFontW(height, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
    if (!g_ui_small_font) {
        g_ui_small_font = CreateFontW(small_height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
}

static void draw_commit_filter_edit_border(HWND hwnd);

/* Shared interaction treatment for native buttons, toggles and text inputs. */
static LRESULT CALLBACK night_control_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param, UINT_PTR subclass_id, DWORD_PTR is_button) {
    LRESULT result;
    if (message == WM_MOUSEMOVE && is_button && !GetPropW(hwnd, L"gitPrimeNightHover")) {
        TRACKMOUSEEVENT tracking;
        ZeroMemory(&tracking, sizeof(tracking));
        tracking.cbSize = sizeof(tracking);
        tracking.dwFlags = TME_LEAVE;
        tracking.hwndTrack = hwnd;
        _TrackMouseEvent(&tracking);
        SetPropW(hwnd, L"gitPrimeNightHover", (HANDLE)1);
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (message == WM_MOUSELEAVE || message == WM_ENABLE) {
        RemovePropW(hwnd, L"gitPrimeNightHover");
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (message == WM_NCDESTROY) {
        RemovePropW(hwnd, L"gitPrimeNightHover");
        RemoveWindowSubclass(hwnd, night_control_proc, subclass_id);
    }
    result = DefSubclassProc(hwnd, message, w_param, l_param);
    if (!is_button && (message == WM_PAINT || message == WM_NCPAINT)) {
        draw_commit_filter_edit_border(hwnd);
    }
    if (message == WM_SETFOCUS || message == WM_KILLFOCUS) {
        InvalidateRect(hwnd, NULL, TRUE);
    }
    return result;
}

static COLORREF night_button_surface(HWND hwnd, COLORREF idle, BOOL disabled) {
    if (disabled) return NIGHT_SURFACE;
    if (GetFocus() == hwnd) return NIGHT_SELECTED;
    if (GetPropW(hwnd, L"gitPrimeNightHover")) return NIGHT_HOVER;
    return idle;
}

/* Commit toggles carry their own on/off fill, so a lingering focus shade would read as "still on". */
static COLORREF night_toggle_surface(HWND hwnd, COLORREF idle, BOOL disabled) {
    if (disabled) return NIGHT_SURFACE;
    if (GetPropW(hwnd, L"gitPrimeNightHover")) return NIGHT_HOVER;
    return idle;
}

static BOOL CALLBACK apply_ui_font_to_child(HWND hwnd, LPARAM l_param) {
    HFONT font = (HFONT)l_param;
    wchar_t class_name[64];
    BOOL is_button;
    if (!g_night_input_focus_brush) g_night_input_focus_brush = CreateSolidBrush(NIGHT_HOVER);
    GetClassNameW(hwnd, class_name, ARRAYSIZE(class_name));
    is_button = (_wcsicmp(class_name, WC_BUTTONW) == 0 &&
        (GetWindowLongPtrW(hwnd, GWL_STYLE) & BS_TYPEMASK) == BS_OWNERDRAW)
        || _wcsicmp(class_name, L"gitPrimeCommitToggleButton") == 0;
    if (is_button || _wcsicmp(class_name, WC_EDITW) == 0) {
        SetWindowSubclass(hwnd, night_control_proc, 1, (DWORD_PTR)is_button);
        if (!is_button) {
            /* Input surfaces define their bounds without native bright edges. */
            SetWindowLongPtrW(hwnd, GWL_STYLE, GetWindowLongPtrW(hwnd, GWL_STYLE) & ~WS_BORDER);
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & ~(WS_EX_STATICEDGE | WS_EX_CLIENTEDGE));
            SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
    }
    SendMessageW(hwnd, WM_SETFONT, (WPARAM)font, TRUE);
    return TRUE;
}

static int commit_changes_header_height(void) {
    return 30;
}

static int commit_changes_header_hit_divider(ChangesHeaderState* state, int x) {
    int i;
    int edge = 0;
    if (!state) {
        return -1;
    }
    x += state->horizontal_offset;
    for (i = 0; i < state->column_count; ++i) {
        edge += state->columns[i].width;
        if (x >= edge - 4 && x <= edge + 4) {
            return i;
        }
    }
    return -1;
}

static int commit_changes_header_hit_column(ChangesHeaderState* state, int x) {
    int i;
    int left = 0;
    if (!state) {
        return -1;
    }
    x += state->horizontal_offset;
    for (i = 0; i < state->column_count; ++i) {
        int right = left + state->columns[i].width;
        if (x >= left && x < right) {
            return i;
        }
        left = right;
    }
    return -1;
}

static void commit_changes_header_paint(HWND hwnd, ChangesHeaderState* state, HDC dc) {
    RECT rect;
    int i;
    int left = state ? -state->horizontal_offset : 0;
    HBRUSH bg = CreateSolidBrush(g_commit_header_bg_color);
    HBRUSH border = CreateSolidBrush(g_commit_header_divider_color);
    GetClientRect(hwnd, &rect);
    FillRect(dc, &rect, bg);
    DeleteObject(bg);

    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, g_changes_header_text_color);
    for (i = 0; state && i < state->column_count; ++i) {
        RECT text_rect;
        text_rect.left = left + 8;
        text_rect.top = rect.top - 2;
        text_rect.right = left + state->columns[i].width - 8;
        text_rect.bottom = rect.bottom - 2;
        DrawTextW(dc, state->columns[i].title, -1, &text_rect, (i >= 3 ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (state->sort_column == i) {
            RECT marker = text_rect;
            marker.left = marker.right - 12;
            DrawTextW(dc, state->sort_ascending ? L"^" : L"v", -1, &marker, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        left += state->columns[i].width;
        if (i < state->column_count) {
            RECT divider = { left - 1, rect.top + 6, left, rect.bottom - 6 };
            FillRect(dc, &divider, border);
        }
    }
    DeleteObject(border);
}

static LRESULT CALLBACK commit_changes_header_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    ChangesHeaderState* state = (ChangesHeaderState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE:
    {
        ChangesHeaderState* created = (ChangesHeaderState*)calloc(1, sizeof(ChangesHeaderState));
        if (!created) {
            return FALSE;
        }
        created->sort_column = 0;
        created->sort_ascending = TRUE;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)created);
        return TRUE;
    }
    case WM_SETCURSOR:
        if (LOWORD(l_param) == HTCLIENT && state) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (commit_changes_header_hit_divider(state, pt.x) >= 0) {
                SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state) {
            int divider = commit_changes_header_hit_divider(state, GET_X_LPARAM(l_param));
            if (divider >= 0) {
                state->resize_column = divider;
                state->resize_origin_x = GET_X_LPARAM(l_param);
                state->resize_origin_width = state->columns[divider].width;
                state->resize_pending_width = state->resize_origin_width;
                state->mouse_captured = TRUE;
                SetCapture(hwnd);
                return 0;
            }
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->mouse_captured && state->resize_column >= 0) {
            int new_width = state->resize_origin_width + (GET_X_LPARAM(l_param) - state->resize_origin_x);
            if (new_width < 60) {
                new_width = 60;
            }
            state->resize_pending_width = new_width;
            state->columns[state->resize_column].width = new_width;
            InvalidateRect(hwnd, NULL, TRUE);
            SendMessageW(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(IDC_COMMIT_CHANGES_HEADER, 0), 0);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && state->mouse_captured) {
            if (state->resize_column >= 0) {
                state->columns[state->resize_column].width = state->resize_pending_width;
                InvalidateRect(hwnd, NULL, TRUE);
                SendMessageW(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(IDC_COMMIT_CHANGES_HEADER, 0), 0);
            }
            state->mouse_captured = FALSE;
            state->resize_column = -1;
            ReleaseCapture();
            return 0;
        } else if (state) {
            int clicked_column = commit_changes_header_hit_column(state, GET_X_LPARAM(l_param));
            if (clicked_column >= 0) {
                if (state->sort_column == clicked_column) {
                    state->sort_ascending = !state->sort_ascending;
                } else {
                    state->sort_column = clicked_column;
                    state->sort_ascending = TRUE;
                }
                InvalidateRect(hwnd, NULL, TRUE);
                SendMessageW(GetParent(hwnd), CHV_MSG_COLUMN_CLICKED, (WPARAM)clicked_column, 0);
                return 0;
            }
        }
        break;
    case CHV_MSG_SET_COLUMNS:
        if (state && l_param) {
            ChangesHeaderColumn* columns = (ChangesHeaderColumn*)l_param;
            int i;
            state->column_count = (int)w_param;
            if (state->column_count > CHV_MAX_COLUMNS) {
                state->column_count = CHV_MAX_COLUMNS;
            }
            for (i = 0; i < state->column_count; ++i) {
                state->columns[i] = columns[i];
            }
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    case CHV_MSG_SET_SORT:
        if (state) {
            state->sort_column = LOWORD(w_param);
            state->sort_ascending = HIWORD(w_param) ? TRUE : FALSE;
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    case CHV_MSG_GET_HEIGHT:
        return commit_changes_header_height();
    case CHV_MSG_GET_COLUMN_WIDTH:
        if (state && (int)w_param >= 0 && (int)w_param < state->column_count) {
            return state->columns[(int)w_param].width;
        }
        return 0;
    case CHV_MSG_SET_HOFFSET:
        if (state) {
            int offset = (int)w_param;
            if (offset < 0) {
                offset = 0;
            }
            if (state->horizontal_offset != offset) {
                state->horizontal_offset = offset;
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        return 0;
    case CHV_MSG_GET_TOTAL_WIDTH:
        if (state) {
            int total = 0;
            int idx;
            for (idx = 0; idx < state->column_count; ++idx) {
                total += state->columns[idx].width;
            }
            return total;
        }
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        commit_changes_header_paint(hwnd, state, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        free(state);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

#define COMMIT_CHANGES_DEFAULT_ROW_HEIGHT 30

static int commit_changes_row_height(CommitWindowState* state) {
    if (state && state->view_row_height > 0) {
        return state->view_row_height;
    }
    return COMMIT_CHANGES_DEFAULT_ROW_HEIGHT;
}

static BOOL commit_row_hidden_by_collapse(CommitWindowState* state, int index) {
    const wchar_t* row_path;
    int i;
    if (!state || index < 0 || (size_t)index >= state->row_count) {
        return FALSE;
    }
    row_path = commit_item_path_param(state, index);
    if (!row_path || !row_path[0]) {
        row_path = commit_item_folder_path_param(state, index);
    }
    if (!row_path || !row_path[0]) {
        return FALSE;
    }
    for (i = 0; i < (int)state->collapsed_folder_count; ++i) {
        const wchar_t* collapsed_path = state->collapsed_folders[i].path;
        if (!state->collapsed_folders[i].collapsed || !collapsed_path[0]) {
            continue;
        }
        if (_wcsicmp(row_path, collapsed_path) == 0) {
            continue;
        }
        if (path_is_within_folder(row_path, collapsed_path)) {
            return TRUE;
        }
    }
    return FALSE;
}

static int commit_visible_row_count(CommitWindowState* state) {
    int i;
    int visible = 0;
    if (!state) {
        return 0;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (!commit_row_hidden_by_collapse(state, i)) {
            ++visible;
        }
    }
    return visible;
}

static int commit_visible_to_actual_row(CommitWindowState* state, int visible_row) {
    int i;
    int at = 0;
    if (!state || visible_row < 0) {
        return -1;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        if (at == visible_row) {
            return i;
        }
        ++at;
    }
    return -1;
}

static int commit_actual_to_visible_row(CommitWindowState* state, int actual_row) {
    int i;
    int visible = 0;
    if (!state || actual_row < 0 || actual_row >= (int)state->row_count) {
        return -1;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        if (i == actual_row) {
            return visible;
        }
        ++visible;
    }
    return -1;
}

static int commit_adjacent_visible_row(CommitWindowState* state, int actual_row, int direction) {
    int visible_row;
    if (!state || direction == 0) {
        return -1;
    }
    visible_row = commit_actual_to_visible_row(state, actual_row);
    if (visible_row < 0) {
        return -1;
    }
    return commit_visible_to_actual_row(state, visible_row + (direction < 0 ? -1 : 1));
}

static void commit_changes_view_ensure_row_visible(HWND hwnd, CommitWindowState* state, int actual_row) {
    int visible_row;
    int row_h;
    RECT client;
    int scroll;
    int top;
    int bottom;
    int max_scroll;
    if (!hwnd || !state || actual_row < 0) {
        return;
    }
    visible_row = commit_actual_to_visible_row(state, actual_row);
    if (visible_row < 0) {
        return;
    }
    row_h = commit_changes_row_height(state);
    GetClientRect(hwnd, &client);
    scroll = GetScrollPos(hwnd, SB_VERT);
    top = visible_row * row_h;
    bottom = top + row_h;
    if (top < scroll) {
        scroll = top;
    } else if (bottom > scroll + (client.bottom - client.top)) {
        scroll = bottom - (client.bottom - client.top);
    }
    max_scroll = commit_changes_view_sync_scrollbar(hwnd, state);
    if (scroll < 0) {
        scroll = 0;
    }
    if (scroll > max_scroll) {
        scroll = max_scroll;
    }
    SetScrollPos(hwnd, SB_VERT, scroll, TRUE);
}

static void commit_changes_view_apply_drag_selection(CommitWindowState* state, HWND hwnd) {
    int row_h;
    int scroll;
    int top;
    int bottom;
    int first_visible;
    int last_visible;
    int vr;
    int first_actual = -1;

    if (!state || !hwnd) {
        return;
    }

    row_h = commit_changes_row_height(state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    top = min(state->drag_select_start.y, state->drag_select_end.y);
    bottom = max(state->drag_select_start.y, state->drag_select_end.y);
    first_visible = max(0, (top + scroll) / row_h);
    last_visible = max(0, (bottom + scroll) / row_h);

    if (first_visible > last_visible) {
        int t = first_visible;
        first_visible = last_visible;
        last_visible = t;
    }

    commit_list_clear_selection(state);
    for (vr = first_visible; vr <= last_visible; ++vr) {
        int actual = commit_visible_to_actual_row(state, vr);
        if (actual >= 0 && actual < (int)state->row_count) {
            state->rows[actual].selected = TRUE;
            if (first_actual < 0) {
                first_actual = actual;
            }
        }
    }
    state->selection_anchor = first_actual;
}

static void commit_changes_view_move_selection(HWND hwnd, CommitWindowState* state, int direction, BOOL extend) {
    int selected;
    int first_selected = -1;
    int last_selected = -1;
    int target = -1;

    if (!hwnd || !state || direction == 0 || state->row_count == 0) {
        return;
    }

    selected = commit_list_next_selected(state, -1);
    while (selected >= 0) {
        if (first_selected < 0) {
            first_selected = selected;
        }
        last_selected = selected;
        selected = commit_list_next_selected(state, selected);
    }

    if (extend) {
        int anchor = state->selection_anchor;
        if (anchor < 0) {
            anchor = (direction < 0) ? (last_selected >= 0 ? last_selected : 0) : (first_selected >= 0 ? first_selected : 0);
        }
        if (first_selected < 0) {
            target = anchor;
        } else if (direction < 0) {
            target = commit_adjacent_visible_row(state, first_selected, -1);
            if (target < 0) {
                target = first_selected;
            }
        } else {
            target = commit_adjacent_visible_row(state, last_selected, 1);
            if (target < 0) {
                target = last_selected;
            }
        }
        commit_list_select_range(state, anchor, target);
        state->selection_anchor = anchor;
    } else {
        if (first_selected < 0) {
            target = (direction < 0) ? commit_visible_to_actual_row(state, commit_visible_row_count(state) - 1) : commit_visible_to_actual_row(state, 0);
        } else if (first_selected != last_selected) {
            target = (direction < 0) ? commit_adjacent_visible_row(state, first_selected, -1) : commit_adjacent_visible_row(state, last_selected, 1);
        } else {
            target = commit_adjacent_visible_row(state, first_selected, direction);
        }
        if (target < 0) {
            target = (direction < 0) ? first_selected : last_selected;
        }
        if (target >= 0) {
            commit_list_select_only(state, target);
            state->selection_anchor = target;
        }
    }

    if (target >= 0) {
        commit_changes_view_ensure_row_visible(hwnd, state, target);
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

static int commit_row_checkbox_size(const CommitListRow* row) {
    if (row && row->is_folder_row) {
        return 18;
    }
    return 15;
}

static void draw_commit_checkbox(HDC dc, const RECT* box, BOOL checked) {
    HBRUSH fill_brush;
    HBRUSH border_brush;
    HPEN glyph_pen;
    HGDIOBJ old_pen;
    RECT inner;

    if (!dc || !box) {
        return;
    }

    fill_brush = CreateSolidBrush(g_commit_checkbox_fill_color);
    border_brush = CreateSolidBrush(g_commit_checkbox_border_color);
    FillRect(dc, box, fill_brush ? fill_brush : (HBRUSH)(COLOR_WINDOW + 1));
    FrameRect(dc, box, border_brush ? border_brush : (HBRUSH)(COLOR_WINDOWFRAME + 1));
    if (fill_brush) {
        DeleteObject(fill_brush);
    }
    if (border_brush) {
        DeleteObject(border_brush);
    }

    inner = *box;
    InflateRect(&inner, -3, -3);
    if (inner.right <= inner.left || inner.bottom <= inner.top) {
        return;
    }

    if (checked) {
        glyph_pen = CreatePen(PS_SOLID, 3, g_changes_add_color);
        old_pen = SelectObject(dc, glyph_pen);
        MoveToEx(dc, inner.left, inner.top + ((inner.bottom - inner.top) * 3 / 5), NULL);
        LineTo(dc, inner.left + ((inner.right - inner.left) / 3), inner.bottom);
        LineTo(dc, inner.right, inner.top);
        SelectObject(dc, old_pen);
        DeleteObject(glyph_pen);
    }
}

static int commit_changes_view_hit_row(HWND hwnd, int y) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    int top = 0;
    int scroll = GetScrollPos(hwnd, SB_VERT);
    int visible_row = (y + scroll - top) / commit_changes_row_height(state);
    return commit_visible_to_actual_row(state, visible_row);
}

static void commit_changes_view_invalidate_actual_row(HWND hwnd, CommitWindowState* state, int actual_row) {
    int visible_row;
    int row_h;
    int scroll;
    RECT client;
    RECT row_rect;

    if (!hwnd || !state || actual_row < 0) {
        return;
    }

    visible_row = commit_actual_to_visible_row(state, actual_row);
    if (visible_row < 0) {
        return;
    }

    row_h = commit_changes_row_height(state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    GetClientRect(hwnd, &client);
    row_rect.left = client.left;
    row_rect.right = client.right;
    row_rect.top = (visible_row * row_h) - scroll;
    row_rect.bottom = row_rect.top + row_h;
    InvalidateRect(hwnd, &row_rect, FALSE);
}

static void commit_changes_view_invalidate_selection_change(HWND hwnd, CommitWindowState* state, int old_selected, int new_selected) {
    if (old_selected >= 0) {
        commit_changes_view_invalidate_actual_row(hwnd, state, old_selected);
    }
    if (new_selected >= 0 && new_selected != old_selected) {
        commit_changes_view_invalidate_actual_row(hwnd, state, new_selected);
    }
}

static int commit_changes_view_sync_scrollbar(HWND hwnd, CommitWindowState* state) {
    RECT client;
    int row_h = commit_changes_row_height(state);
    int content_height;
    int content_width;
    int client_height;
    int client_width;
    int max_scroll;
    int max_hscroll;
    int scroll;
    int hscroll;
    SCROLLINFO si;

    if (!hwnd || !state) {
        ShowScrollBar(hwnd, SB_VERT, FALSE);
        ShowScrollBar(hwnd, SB_HORZ, FALSE);
        return 0;
    }

    GetClientRect(hwnd, &client);
    client_height = client.bottom - client.top;
    client_width = client.right - client.left;
    if (client_height < 0) {
        client_height = 0;
    }
    if (client_width < 0) {
        client_width = 0;
    }
    content_height = commit_visible_row_count(state) * row_h;
    content_width = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_TOTAL_WIDTH, 0, 0) : 0;
    max_scroll = max(0, content_height - client_height);
    max_hscroll = max(0, content_width - client_width);
    scroll = GetScrollPos(hwnd, SB_VERT);
    hscroll = GetScrollPos(hwnd, SB_HORZ);
    if (scroll < 0) {
        scroll = 0;
    }
    if (scroll > max_scroll) {
        scroll = max_scroll;
    }
    if (hscroll < 0) {
        hscroll = 0;
    }
    if (hscroll > max_hscroll) {
        hscroll = max_hscroll;
    }

    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_height - 1);
    si.nPage = (UINT)client_height;
    si.nPos = scroll;
    SetScrollInfo(hwnd, SB_VERT, &si, FALSE);
    ShowScrollBar(hwnd, SB_VERT, max_scroll > 0);

    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_width - 1);
    si.nPage = (UINT)client_width;
    si.nPos = hscroll;
    SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
    ShowScrollBar(hwnd, SB_HORZ, max_hscroll > 0);
    state->horizontal_scroll = hscroll;
    if (state->changes_header) {
        SendMessageW(state->changes_header, CHV_MSG_SET_HOFFSET, (WPARAM)hscroll, 0);
    }

    return max_scroll;
}

/* Rows the changes view shows while the file list is still on its way in. The Show Log
   changes pane has to hold the height the user gave it for these, so they must never be
   mistaken for the empty state that collapses the pane. */
static BOOL commit_row_is_loading_message(const CommitListRow* row) {
    if (!row || row->l_param || row->is_folder_row) {
        return FALSE;
    }
    return wcscmp(row->text[0], L"Loading...") == 0
        || wcscmp(row->text[0], L"Loading working tree...") == 0
        || wcscmp(row->text[0], L"Loading changes...") == 0;
}

/* The one case that shrinks the Show Log changes pane to its compact strip: a list that
   really has nothing to show. Loading rows and error rows keep the pane at its size. */
static BOOL commit_row_is_empty_changes_state(const CommitListRow* row) {
    if (!row || row->l_param || row->is_folder_row) {
        return FALSE;
    }
    return wcscmp(row->text[0], L"No changes") == 0
        || wcscmp(row->text[0], L"No changes match the current search.") == 0
        || wcscmp(row->text[0], L"No file changes.") == 0;
}

static BOOL commit_row_is_placeholder(const CommitListRow* row) {
    if (!row || row->l_param || row->is_folder_row) {
        return FALSE;
    }
    return commit_row_is_loading_message(row)
        || commit_row_is_empty_changes_state(row)
        || wcscmp(row->text[0], L"Unable to load commit changes.") == 0
        || wcscmp(row->text[0], L"Unable to load git status.") == 0;
}

/* File rows split the name so the stem and its extension can carry different tones.
   Placeholder rows are sentences such as "No file changes." whose trailing dot is
   punctuation, not an extension, so they keep a single tone end to end. The same
   applies to any name whose dot has nothing after it. */
static int commit_row_name_stem_chars(const CommitListRow* row, const wchar_t* file_name) {
    const wchar_t* dot;

    if (!file_name) {
        return 0;
    }
    if (commit_row_is_placeholder(row)) {
        return (int)wcslen(file_name);
    }
    dot = wcsrchr(file_name, L'.');
    if (dot && dot > file_name && dot[1] != L'\0') {
        return (int)(dot - file_name);
    }
    return (int)wcslen(file_name);
}

static void commit_changes_view_paint(HWND hwnd, CommitWindowState* state, HDC dc) {
    RECT client;
    int row_h = commit_changes_row_height(state);
    int i;
    int y;
    int scroll;
    int widths[5] = { 318, 63, 77, 113, 109 };
    HBRUSH divider_brush = CreateSolidBrush(g_commit_header_divider_color);
    GetClientRect(hwnd, &client);
    FillRect(dc, &client, g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1));
    if (!state) {
        return;
    }
    for (i = 0; i < 5 && state->changes_header; ++i) {
        int w = (int)SendMessageW(state->changes_header, CHV_MSG_GET_COLUMN_WIDTH, (WPARAM)i, 0);
        if (w > 0) widths[i] = w;
    }
    commit_changes_view_sync_scrollbar(hwnd, state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    y = -scroll;
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    for (i = 0; i < (int)state->row_count; ++i) {
        CommitListRow* row = &state->rows[i];
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        RECT rr = { 0, y, client.right, y + row_h };
        int x = -state->horizontal_scroll;
        int c;
        if (rr.bottom >= 0 && rr.top <= client.bottom) {
            HBRUSH row_brush = CreateSolidBrush(row->selected ? g_commit_row_selected_color : g_commit_panel_color);
            FillRect(dc, &rr, row_brush);
            DeleteObject(row_brush);
            for (c = 0; c < 5; ++c) {
                if (c == 0) {
                    int left_padding = 6 + (row->tree_depth * 14);
                    int box_size = commit_row_checkbox_size(row);
                    int box_top = y + ((row_h - box_size) / 2);
                    /* Keep the shell icon clear of the row edges when rows are tight. */
                    int icon_size = max(16, min(24, row_h - 6));
                    int icon_left;
                    RECT box = { x + left_padding, box_top, x + left_padding + box_size, box_top + box_size };
                    BOOL show_checkbox = !state->read_only_history && (row->is_folder_row || (commit_item_path_param(state, i) != NULL));
                    BOOL show_icon = !commit_row_is_placeholder(row);
                    RECT tr;
                    if (show_checkbox) {
                        tr.left = box.right + 7;
                        draw_commit_checkbox(dc, &box, row->checked);
                    } else {
                        tr.left = x + left_padding;
                    }
                    tr.top = y;
                    tr.right = x + widths[c] - 6;
                    tr.bottom = y + row_h - 1;
                    icon_left = tr.left;

                    {
                        SHFILEINFO file_info;
                        HICON row_icon = NULL;
                        UINT flags = SHGFI_ICON | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES;
                        DWORD attributes = FILE_ATTRIBUTE_NORMAL;
                        BOOL want_open_icon = FALSE;

                        ZeroMemory(&file_info, sizeof(file_info));
                        if (!show_icon) {
                            row_icon = NULL;
                        } else if (row->is_folder_row) {
                            const wchar_t* folder_path = commit_item_folder_path_param(state, i);
                            attributes = FILE_ATTRIBUTE_DIRECTORY;
                            if (folder_path && folder_path[0] && !is_folder_collapsed(state, folder_path)) {
                                want_open_icon = TRUE;
                            }
                            if (want_open_icon) {
                                flags |= SHGFI_OPENICON;
                            }
                            if (SHGetFileInfoW(L"folder", attributes, &file_info, sizeof(file_info), flags)) {
                                row_icon = file_info.hIcon;
                            }
                        } else {
                            const wchar_t* ext = path_extension(row->text[0]);
                            const wchar_t* icon_key = (ext && ext[0]) ? ext : row->text[0];
                            if (SHGetFileInfoW(icon_key, attributes, &file_info, sizeof(file_info), flags)) {
                                row_icon = file_info.hIcon;
                            }
                        }

                        if (row_icon) {
                            int icon_top = y + ((row_h - icon_size) / 2);
                            DrawIconEx(dc, icon_left, icon_top, row_icon, icon_size, icon_size, 0, NULL, DI_NORMAL);
                            DestroyIcon(row_icon);
                            tr.left += (icon_size + 6);
                        }
                    }

                    SetTextColor(dc, commit_row_is_placeholder(row) ? g_commit_tertiary_text_color : g_changes_path_text_color);
                    if (!row->is_folder_row) {
                        const wchar_t* file_name = row->text[0];
                        const wchar_t* slash = wcsrchr(file_name, L'/');
                        const wchar_t* backslash = wcsrchr(file_name, L'\\');
                        const wchar_t* last_sep = slash;
                        SIZE size = { 0, 0 };
                        int stem_chars;
                        int stem_px = 0;
                        int name_chars;
                        if (backslash && (!last_sep || backslash > last_sep)) {
                            last_sep = backslash;
                        }
                        if (last_sep) {
                            file_name = last_sep + 1;
                        }

                        name_chars = (int)wcslen(file_name);
                        stem_chars = commit_row_name_stem_chars(row, file_name);

                        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                        if (stem_chars > 0) {
                            GetTextExtentPoint32W(dc, file_name, stem_chars, &size);
                            stem_px = size.cx;
                            DrawTextW(dc, file_name, stem_chars, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        }

                        if (stem_chars < name_chars) {
                            RECT ext_rect = tr;
                            ext_rect.left += stem_px;
                            SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                            SetTextColor(dc, g_changes_detail_text_color);
                            DrawTextW(dc, file_name + stem_chars, -1, &ext_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        }
                    } else {
                        SetTextColor(dc, g_changes_detail_text_color);
                        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                        DrawTextW(dc, row->text[c], -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                    }
                } else {
                    RECT tr = { x + 8, y, x + widths[c] - 6, y + row_h - 1 };
                    if (c == 2) {
                        if (wcscmp(row->text[c], L"ADD") == 0) {
                            SetTextColor(dc, g_changes_add_color);
                        } else if (_wcsicmp(row->text[c], L"DEL") == 0) {
                            SetTextColor(dc, g_changes_delete_color);
                        } else if (_wcsicmp(row->text[c], L"rem") == 0) {
                            SetTextColor(dc, g_changes_delete_color);
                        } else if (wcscmp(row->text[c], L"EDIT") == 0) {
                            SetTextColor(dc, g_changes_edit_color);
                        } else if (wcscmp(row->text[c], L"edit") == 0) {
                            SetTextColor(dc, g_changes_edit_soft_color);
                        } else {
                            SetTextColor(dc, g_changes_detail_text_color);
                        }
                    } else {
                        if ((c == 3 || c == 4)
                            && wcscmp(row->text[2], L"EDIT") == 0
                            && row->text[c][0] != L'\0') {
                            SetTextColor(dc, g_changes_edit_color);
                        } else {
                            SetTextColor(dc, c == 3 ? g_changes_add_color : (c == 4 ? g_changes_delete_color : g_changes_detail_text_color));
                        }
                    }
                    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                    if ((c == 3 || c == 4) && is_size_preview_text(row->text[c])) {
                        wchar_t number_part[16];
                        wchar_t unit_part[8];
                        SIZE number_size = { 0, 0 };
                        SIZE unit_size = { 0, 0 };
                        RECT number_rect = tr;
                        RECT unit_rect = tr;
                        if (split_size_preview_text(row->text[c], number_part, ARRAYSIZE(number_part), unit_part, ARRAYSIZE(unit_part))) {
                            GetTextExtentPoint32W(dc, number_part, (int)wcslen(number_part), &number_size);
                            GetTextExtentPoint32W(dc, unit_part, (int)wcslen(unit_part), &unit_size);
                            number_rect.right = tr.right - unit_size.cx - 2;
                            unit_rect.left = tr.right - unit_size.cx;
                            SetTextColor(dc, g_changes_size_text_color);
                            DrawTextW(dc, number_part, -1, &number_rect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                            SetTextColor(dc, g_changes_size_unit_color);
                            DrawTextW(dc, unit_part, -1, &unit_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        } else {
                            DrawTextW(dc, row->text[c], -1, &tr, (c >= 3 ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                        }
                    } else {
                        DrawTextW(dc, row->text[c], -1, &tr, (c >= 3 ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                    }
                }
                x += widths[c];
            }
            if (divider_brush) {
                RECT separator = { 0, y + row_h - 1, client.right, y + row_h };
                FillRect(dc, &separator, divider_brush);
            }
        }
        y += row_h;
    }
    if (divider_brush) {
        DeleteObject(divider_brush);
    }
    if (state->drag_select_box_visible) {
        RECT box;
        HPEN pen = CreatePen(PS_DOT, 1, g_commit_drag_box_color);
        HGDIOBJ old_pen = pen ? SelectObject(dc, pen) : NULL;
        HGDIOBJ old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        box.left = min(state->drag_select_start.x, state->drag_select_end.x);
        box.right = max(state->drag_select_start.x, state->drag_select_end.x);
        box.top = min(state->drag_select_start.y, state->drag_select_end.y);
        box.bottom = max(state->drag_select_start.y, state->drag_select_end.y);
        Rectangle(dc, box.left, box.top, box.right, box.bottom);
        if (old_brush) {
            SelectObject(dc, old_brush);
        }
        if (old_pen) {
            SelectObject(dc, old_pen);
        }
        if (pen) {
            DeleteObject(pen);
        }
    }
}

static LRESULT CALLBACK commit_changes_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_LBUTTONDOWN:
        if (state) {
            SetFocus(hwnd);
            int row = commit_changes_view_hit_row(hwnd, GET_Y_LPARAM(l_param));
            if (row >= 0 && row < (int)state->row_count) {
                int x = GET_X_LPARAM(l_param) + state->horizontal_scroll;
                CommitListRow* clicked = commit_list_row_at(state, row);
                int old_selected = commit_list_next_selected(state, -1);
                BOOL full_redraw = FALSE;
                int indent = clicked ? (6 + (clicked->tree_depth * 14)) : 6;
                int box_size = commit_row_checkbox_size(clicked);
                int checkbox_hit = !state->read_only_history && (x >= indent && x <= (indent + box_size + 3));
                int folder_label_hit = 0;
                if (clicked && clicked->is_folder_row && !checkbox_hit) {
                    int path_width = 318;
                    if (state->changes_header) {
                        int header_width = (int)SendMessageW(state->changes_header, CHV_MSG_GET_COLUMN_WIDTH, (WPARAM)0, 0);
                        if (header_width > 0) {
                            path_width = header_width;
                        }
                    }
                    folder_label_hit = (x >= (indent + box_size + 7) && x <= (path_width - 6));
                }
                if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) {
                    int anchor = (state->selection_anchor >= 0) ? state->selection_anchor : row;
                    commit_list_select_range(state, anchor, row);
                    full_redraw = TRUE;
                } else if ((GetKeyState(VK_CONTROL) & 0x8000) != 0) {
                    commit_list_toggle_selected(state, row);
                    state->selection_anchor = row;
                    full_redraw = TRUE;
                } else {
                    commit_list_select_only(state, row);
                    state->selection_anchor = row;
                }
                if (checkbox_hit) {
                    commit_list_set_check(state, row, !commit_list_get_check(state, row));
                    full_redraw = TRUE;
                }
                if (!checkbox_hit && !folder_label_hit) {
                    state->drag_select_active = TRUE;
                    state->drag_select_box_visible = FALSE;
                    state->drag_select_start.x = GET_X_LPARAM(l_param);
                    state->drag_select_start.y = GET_Y_LPARAM(l_param);
                    state->drag_select_end = state->drag_select_start;
                    SetCapture(hwnd);
                }
                if (full_redraw) {
                    InvalidateRect(hwnd, NULL, FALSE);
                } else {
                    commit_changes_view_invalidate_selection_change(hwnd, state, old_selected, row);
                }
                SendMessageW(GetParent(hwnd), CHV_MSG_ROW_CLICKED, (WPARAM)row, (LPARAM)(checkbox_hit ? 1 : (folder_label_hit ? 2 : 0)));
            } else {
                int old_selected = commit_list_next_selected(state, -1);
                commit_list_clear_selection(state);
                state->selection_anchor = -1;
                state->drag_select_active = TRUE;
                state->drag_select_box_visible = FALSE;
                state->drag_select_start.x = GET_X_LPARAM(l_param);
                state->drag_select_start.y = GET_Y_LPARAM(l_param);
                state->drag_select_end = state->drag_select_start;
                SetCapture(hwnd);
                commit_changes_view_invalidate_selection_change(hwnd, state, old_selected, -1);
            }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (state && state->drag_select_active && GetCapture() == hwnd) {
            int dx = abs(GET_X_LPARAM(l_param) - state->drag_select_start.x);
            int dy = abs(GET_Y_LPARAM(l_param) - state->drag_select_start.y);
            state->drag_select_end.x = GET_X_LPARAM(l_param);
            state->drag_select_end.y = GET_Y_LPARAM(l_param);
            if (dx > 3 || dy > 3) {
                state->drag_select_box_visible = TRUE;
                commit_changes_view_apply_drag_selection(state, hwnd);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (state && state->drag_select_active) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            if (state->drag_select_box_visible) {
                commit_changes_view_apply_drag_selection(state, hwnd);
            }
            state->drag_select_active = FALSE;
            state->drag_select_box_visible = FALSE;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_RBUTTONDOWN:
        if (state) {
            int row = commit_changes_view_hit_row(hwnd, GET_Y_LPARAM(l_param));
            if (row >= 0 && row < (int)state->row_count && !state->rows[row].selected) {
                commit_list_select_only(state, row);
                state->selection_anchor = row;
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (row < 0 || row >= (int)state->row_count) {
                commit_list_clear_selection(state);
                state->selection_anchor = -1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            SetFocus(hwnd);
        }
        return 0;
    case WM_CONTEXTMENU:
        if (state) {
            POINT pt;
            int row;
            pt.x = GET_X_LPARAM(l_param);
            pt.y = GET_Y_LPARAM(l_param);
            if (pt.x == -1 && pt.y == -1) {
                RECT rect;
                GetWindowRect(hwnd, &rect);
                pt.x = rect.left + 24;
                pt.y = rect.top + 24;
            } else {
                ScreenToClient(hwnd, &pt);
                row = commit_changes_view_hit_row(hwnd, pt.y);
                if (row >= 0 && row < (int)state->row_count && !state->rows[row].selected) {
                    commit_list_select_only(state, row);
                    state->selection_anchor = row;
                    InvalidateRect(hwnd, NULL, FALSE);
                } else if (row < 0 || row >= (int)state->row_count) {
                    commit_list_clear_selection(state);
                    state->selection_anchor = -1;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                ClientToScreen(hwnd, &pt);
            }
            show_commit_list_context_menu(state, pt.x, pt.y);
            return 0;
        }
        break;
    case WM_LBUTTONDBLCLK:
        if (state) {
            int row = commit_changes_view_hit_row(hwnd, GET_Y_LPARAM(l_param));
            int checkbox_hit = 0;
            if (row >= 0 && row < (int)state->row_count) {
                int x = GET_X_LPARAM(l_param) + state->horizontal_scroll;
                CommitListRow* clicked = commit_list_row_at(state, row);
                int old_selected = commit_list_next_selected(state, -1);
                BOOL full_redraw = FALSE;
                int indent = clicked ? (6 + (clicked->tree_depth * 14)) : 6;
                int box_size = commit_row_checkbox_size(clicked);
                checkbox_hit = !state->read_only_history && (x >= indent && x <= (indent + box_size + 3));
            }
            SendMessageW(GetParent(hwnd), CHV_MSG_ROW_DBLCLICK, (WPARAM)row, (LPARAM)checkbox_hit);
        }
        return 0;
    case WM_KEYDOWN:
        if (w_param == VK_SPACE) SendMessageW(GetParent(hwnd), CHV_MSG_SPACE_TOGGLE, 0, 0);
        if (w_param == VK_RETURN) SendMessageW(GetParent(hwnd), CHV_MSG_ENTER_ACTIVATE, 0, 0);
        if (state && (w_param == VK_UP || w_param == VK_DOWN)) {
            commit_changes_view_move_selection(hwnd, state, w_param == VK_UP ? -1 : 1, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
        }
        return 0;
    case WM_MOUSEWHEEL:
    {
        int scroll = GetScrollPos(hwnd, SB_VERT) - (GET_WHEEL_DELTA_WPARAM(w_param) / 120) * (commit_changes_row_height(state) * 3);
        int max_scroll = commit_changes_view_sync_scrollbar(hwnd, state);
        if (scroll < 0) scroll = 0;
        if (scroll > max_scroll) scroll = max_scroll;
        SetScrollPos(hwnd, SB_VERT, scroll, TRUE);
        InvalidateRect(hwnd, NULL, FALSE);
        PostMessageW(hwnd, CHV_MSG_LOAD_VISIBLE_STATS, 0, 0);
        return 0;
    }
    case WM_VSCROLL:
        if (state) {
            SCROLLINFO si;
            int scroll;
            int line = commit_changes_row_height(state);
            int page;
            int max_scroll = commit_changes_view_sync_scrollbar(hwnd, state);
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_VERT, &si);
            scroll = si.nPos;
            page = (si.nPage > 0) ? (int)si.nPage : line * 3;
            switch (LOWORD(w_param)) {
            case SB_TOP: scroll = 0; break;
            case SB_BOTTOM: scroll = max_scroll; break;
            case SB_LINEUP: scroll -= line; break;
            case SB_LINEDOWN: scroll += line; break;
            case SB_PAGEUP: scroll -= page; break;
            case SB_PAGEDOWN: scroll += page; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                scroll = si.nTrackPos;
                break;
            default:
                return 0;
            }
            if (scroll < 0) scroll = 0;
            if (scroll > max_scroll) scroll = max_scroll;
            SetScrollPos(hwnd, SB_VERT, scroll, TRUE);
            InvalidateRect(hwnd, NULL, FALSE);
            PostMessageW(hwnd, CHV_MSG_LOAD_VISIBLE_STATS, 0, 0);
        }
        return 0;
    case CHV_MSG_LOAD_VISIBLE_STATS:
        if (state) {
            load_visible_history_numstats(state, hwnd);
        }
        return 0;
    case WM_HSCROLL:
        if (state) {
            SCROLLINFO si;
            int scroll;
            int line = 24;
            int page;
            int total_width = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_TOTAL_WIDTH, 0, 0) : 0;
            RECT client;
            int max_scroll;
            GetClientRect(hwnd, &client);
            max_scroll = max(0, total_width - (client.right - client.left));
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_HORZ, &si);
            scroll = si.nPos;
            page = (si.nPage > 0) ? (int)si.nPage : 120;
            switch (LOWORD(w_param)) {
            case SB_LEFT: scroll = 0; break;
            case SB_RIGHT: scroll = max_scroll; break;
            case SB_LINELEFT: scroll -= line; break;
            case SB_LINERIGHT: scroll += line; break;
            case SB_PAGELEFT: scroll -= page; break;
            case SB_PAGERIGHT: scroll += page; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                scroll = si.nTrackPos;
                break;
            default:
                return 0;
            }
            if (scroll < 0) scroll = 0;
            if (scroll > max_scroll) scroll = max_scroll;
            SetScrollPos(hwnd, SB_HORZ, scroll, TRUE);
            state->horizontal_scroll = scroll;
            if (state->changes_header) {
                SendMessageW(state->changes_header, CHV_MSG_SET_HOFFSET, (WPARAM)scroll, 0);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        RECT client;
        HDC dc = BeginPaint(hwnd, &ps);
        HDC mem_dc = CreateCompatibleDC(dc);
        int width;
        int height;
        GetClientRect(hwnd, &client);
        width = max(1, client.right - client.left);
        height = max(1, client.bottom - client.top);
        if (state && (!state->changes_back_bitmap || state->changes_back_width != width || state->changes_back_height != height)) {
            free_commit_changes_back_buffer(state);
            state->changes_back_bitmap = CreateCompatibleBitmap(dc, width, height);
            state->changes_back_width = state->changes_back_bitmap ? width : 0;
            state->changes_back_height = state->changes_back_bitmap ? height : 0;
        }
        if (mem_dc && state && state->changes_back_bitmap) {
            HGDIOBJ old_bmp = SelectObject(mem_dc, state->changes_back_bitmap);
            commit_changes_view_paint(hwnd, state, mem_dc);
            BitBlt(dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
            if (old_bmp) {
                SelectObject(mem_dc, old_bmp);
            }
            DeleteDC(mem_dc);
        } else {
            if (mem_dc) {
                commit_changes_view_paint(hwnd, state, mem_dc);
                BitBlt(dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
                DeleteDC(mem_dc);
            } else {
                commit_changes_view_paint(hwnd, state, dc);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static void apply_ui_font(HWND root) {
    ensure_ui_font();
    if (!g_ui_font) {
        return;
    }
    SendMessageW(root, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
    EnumChildWindows(root, apply_ui_font_to_child, (LPARAM)g_ui_font);
}

static void ensure_commit_checkbox_imagelist(HWND list_view) {
    int size;
    HDC dc;
    int dpi;
    HIMAGELIST image_list;
    int i;

    if (!list_view) {
        return;
    }

    dc = GetDC(list_view);
    dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) {
        ReleaseDC(list_view, dc);
    }
    size = MulDiv(24, dpi, 96);
    if (size < 16) {
        size = 16;
    }
    if (size > 40) {
        size = 40;
    }

    if (g_commit_checkbox_image_list && g_commit_checkbox_image_size == size) {
        ListView_SetImageList(list_view, g_commit_checkbox_image_list, LVSIL_STATE);
        return;
    }

    if (g_commit_checkbox_image_list) {
        ImageList_Destroy(g_commit_checkbox_image_list);
        g_commit_checkbox_image_list = NULL;
    }

    image_list = ImageList_Create(size, size, ILC_COLOR32 | ILC_MASK, 3, 0);
    if (!image_list) {
        return;
    }

    for (i = 0; i < 2; ++i) {
        HDC mem_dc = CreateCompatibleDC(NULL);
        HDC screen_dc = GetDC(NULL);
        HBITMAP bitmap = CreateCompatibleBitmap(screen_dc, size, size);
        HGDIOBJ old_bitmap;
        HBRUSH bg_brush = CreateSolidBrush(g_commit_panel_color);
        RECT rc;
        UINT state = DFCS_BUTTONCHECK | (i ? DFCS_CHECKED : 0);
        if (screen_dc) {
            ReleaseDC(NULL, screen_dc);
        }
        if (!mem_dc || !bitmap) {
            if (bg_brush) {
                DeleteObject(bg_brush);
            }
            if (bitmap) {
                DeleteObject(bitmap);
            }
            if (mem_dc) {
                DeleteDC(mem_dc);
            }
            continue;
        }
        old_bitmap = SelectObject(mem_dc, bitmap);
        rc.left = 0;
        rc.top = 0;
        rc.right = size;
        rc.bottom = size;
        FillRect(mem_dc, &rc, bg_brush ? bg_brush : (HBRUSH)(COLOR_WINDOW + 1));
        InflateRect(&rc, -2, -2);
        DrawFrameControl(mem_dc, &rc, DFC_BUTTON, state);
        SelectObject(mem_dc, old_bitmap);
        ImageList_AddMasked(image_list, bitmap, RGB(0, 0, 0));
        if (bg_brush) {
            DeleteObject(bg_brush);
        }
        DeleteObject(bitmap);
        DeleteDC(mem_dc);
    }

    g_commit_checkbox_image_list = image_list;
    g_commit_checkbox_image_size = size;
    ListView_SetImageList(list_view, g_commit_checkbox_image_list, LVSIL_STATE);
}

static void draw_dark_button(const DRAWITEMSTRUCT* dis) {
    int control_id;
    BOOL is_toggle;
    BOOL pressed;
    BOOL checked;
    BOOL disabled;
    COLORREF bg;
    COLORREF text_color;
    wchar_t text[128];
    RECT text_rect;
    HBRUSH brush;
    HPEN border_pen;
    HGDIOBJ old_pen;
    HGDIOBJ old_brush;

    if (!dis || dis->CtlType != ODT_BUTTON) {
        return;
    }

    control_id = GetDlgCtrlID(dis->hwndItem);
    is_toggle = (control_id == IDC_COMMIT_NEW_BRANCH_ON || control_id == IDC_COMMIT_AMEND_ON || control_id == IDC_COMMIT_SHOW_PROJECT_ON);
    pressed = ((dis->itemState & ODS_SELECTED) != 0);
    checked = (SendMessageW(dis->hwndItem, BM_GETCHECK, 0, 0) == BST_CHECKED);
    disabled = ((dis->itemState & ODS_DISABLED) != 0);
    if (control_id == IDC_COMMIT_SUBMIT || control_id == IDC_COMMIT_CANCEL) {
        bg = disabled ? g_commit_button_submit_disabled_color : (pressed ? g_commit_button_submit_pressed_color : g_commit_button_submit_normal_color);
    } else if (is_toggle) {
        bg = disabled ? g_commit_button_toggle_disabled_color : ((checked || pressed) ? g_commit_button_toggle_active_color : g_commit_button_toggle_normal_color);
    } else {
        bg = disabled ? g_commit_button_default_disabled_color : (pressed ? g_commit_button_default_pressed_color : g_commit_button_default_normal_color);
    }
    text_color = disabled ? g_commit_button_text_disabled_color : g_commit_button_text_normal_color;
    bg = night_button_surface(dis->hwndItem, bg, disabled);
    brush = CreateSolidBrush(bg);
    FillRect(dis->hDC, &dis->rcItem, brush);
    DeleteObject(brush);
    border_pen = CreatePen(PS_SOLID, 1, disabled ? bg : g_commit_group_border_color);
    if (border_pen) {
        old_pen = SelectObject(dis->hDC, border_pen);
        old_brush = SelectObject(dis->hDC, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom);
        if (old_brush) {
            SelectObject(dis->hDC, old_brush);
        }
        if (old_pen) {
            SelectObject(dis->hDC, old_pen);
        }
        DeleteObject(border_pen);
    }

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, text_color);
    GetWindowTextW(dis->hwndItem, text, ARRAYSIZE(text));
    text_rect = dis->rcItem;
    if (pressed || (is_toggle && checked)) {
        OffsetRect(&text_rect, 1, 1);
    }
    DrawTextW(dis->hDC, text, -1, &text_rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

}

static void draw_whole_project_button(const DRAWITEMSTRUCT* dis) {
    BOOL checked;
    BOOL disabled;
    COLORREF bg_color;
    COLORREF border_color;
    COLORREF text_color;
    RECT rc;
    RECT text_rect;
    wchar_t text[128];
    HBRUSH brush;
    HPEN border_pen;
    HGDIOBJ old_pen = NULL;
    HGDIOBJ old_brush = NULL;

    if (!dis || dis->CtlType != ODT_BUTTON) {
        return;
    }

    checked = (SendMessageW(dis->hwndItem, BM_GETCHECK, 0, 0) == BST_CHECKED);
    disabled = ((dis->itemState & ODS_DISABLED) != 0);
    /* Whole Project shares the checked New Branch / Amend Last tone: brighter fill and outline. */
    bg_color = checked ? g_commit_button_toggle_on_color : g_commit_button_project_off_color;
    border_color = checked ? g_commit_button_toggle_on_border_color : g_commit_button_project_off_border_color;
    text_color = disabled ? g_commit_button_text_disabled_color : (checked ? g_commit_button_toggle_on_text_color : g_commit_button_text_normal_color);
    if (disabled) {
        bg_color = g_commit_button_toggle_disabled_color;
        border_color = g_commit_group_border_color;
    }

    bg_color = night_button_surface(dis->hwndItem, bg_color, disabled);
    if (!disabled && checked) {
        /* Hover sits darker than the on fill and would dull the toggled-on tone. */
        bg_color = g_commit_button_toggle_on_color;
    }
    if (disabled) border_color = bg_color;
    rc = dis->rcItem;
    FillRect(dis->hDC, &rc, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
    InflateRect(&rc, -1, -1);

    brush = CreateSolidBrush(bg_color);
    FillRect(dis->hDC, &rc, brush);
    DeleteObject(brush);

    border_pen = CreatePen(PS_SOLID, 1, border_color);
    if (border_pen) {
        old_pen = SelectObject(dis->hDC, border_pen);
        old_brush = SelectObject(dis->hDC, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dis->hDC, rc.left, rc.top, rc.right, rc.bottom);
        if (old_brush) {
            SelectObject(dis->hDC, old_brush);
        }
        if (old_pen) {
            SelectObject(dis->hDC, old_pen);
        }
        DeleteObject(border_pen);
    }

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, text_color);
    GetWindowTextW(dis->hwndItem, text, ARRAYSIZE(text));
    text_rect = rc;
    if (checked) {
        OffsetRect(&text_rect, 1, 1);
    }
    DrawTextW(dis->hDC, text, -1, &text_rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void draw_commit_toggle_button(HWND hwnd, HDC dc) {
    RECT rc;
    RECT text_rect;
    wchar_t text[128];
    BOOL checked;
    BOOL disabled;
    COLORREF bg_color;
    COLORREF border_color;
    COLORREF text_color;
    HBRUSH brush;
    HPEN border_pen;
    HGDIOBJ old_pen = NULL;
    HGDIOBJ old_brush = NULL;
    HFONT font;
    HGDIOBJ old_font = NULL;

    GetClientRect(hwnd, &rc);
    checked = (SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED);
    disabled = !IsWindowEnabled(hwnd);
    /* Every commit toggle (New Branch / Amend Last / Whole Project) advertises its on state
       with a brighter fill and outline than the shared selected surface. */
    if (checked) {
        bg_color = g_commit_button_toggle_on_color;
        border_color = g_commit_button_toggle_on_border_color;
        text_color = g_commit_button_toggle_on_text_color;
    } else {
        bg_color = g_commit_button_toggle_normal_color;
        border_color = g_commit_button_project_off_border_color;
        text_color = g_commit_button_text_normal_color;
    }
    if (disabled) {
        bg_color = g_commit_button_toggle_disabled_color;
        border_color = g_commit_group_border_color;
        text_color = g_commit_button_text_disabled_color;
    }

    bg_color = night_toggle_surface(hwnd, bg_color, disabled);
    if (!disabled && checked) {
        /* Hover sits darker than the on fill and would dull the toggled-on tone. */
        bg_color = g_commit_button_toggle_on_color;
    }
    if (disabled) border_color = bg_color;
    FillRect(dc, &rc, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
    InflateRect(&rc, -1, -1);

    brush = CreateSolidBrush(bg_color);
    if (brush) {
        FillRect(dc, &rc, brush);
        DeleteObject(brush);
    }

    border_pen = CreatePen(PS_SOLID, 1, border_color);
    if (border_pen) {
        old_pen = SelectObject(dc, border_pen);
        old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
        if (old_brush) {
            SelectObject(dc, old_brush);
        }
        if (old_pen) {
            SelectObject(dc, old_pen);
        }
        DeleteObject(border_pen);
    }

    font = (HFONT)GetPropW(hwnd, L"gitPrimeToggleButtonFont");
    if (font) {
        old_font = SelectObject(dc, font);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, text_color);
    GetWindowTextW(hwnd, text, ARRAYSIZE(text));
    text_rect = rc;
    DrawTextW(dc, text, -1, &text_rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (old_font) {
        SelectObject(dc, old_font);
    }
}

static void commit_toggle_button_set_checked(HWND hwnd, LRESULT checked) {
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, checked == BST_CHECKED ? BST_CHECKED : BST_UNCHECKED);
    InvalidateRect(hwnd, NULL, TRUE);
}

static void commit_toggle_button_redraw_now(HWND hwnd) {
    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_FRAME);
}

static void commit_toggle_button_toggle(HWND hwnd) {
    LRESULT checked = SendMessageW(hwnd, BM_GETCHECK, 0, 0);
    commit_toggle_button_set_checked(hwnd, checked == BST_CHECKED ? BST_UNCHECKED : BST_CHECKED);
}

static LRESULT CALLBACK commit_toggle_button_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    switch (message) {
    case WM_CREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, BST_UNCHECKED);
        return 0;
    case WM_SETFONT:
        SetPropW(hwnd, L"gitPrimeToggleButtonFont", (HANDLE)w_param);
        if (LOWORD(l_param)) {
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    case WM_GETFONT:
        return (LRESULT)GetPropW(hwnd, L"gitPrimeToggleButtonFont");
    case BM_GETCHECK:
        return GetWindowLongPtrW(hwnd, GWLP_USERDATA) == BST_CHECKED ? BST_CHECKED : BST_UNCHECKED;
    case BM_SETCHECK:
        commit_toggle_button_set_checked(hwnd, (LRESULT)w_param);
        return 0;
    case WM_ENABLE:
    case WM_SETTEXT:
        {
            LRESULT result = DefWindowProcW(hwnd, message, w_param, l_param);
            InvalidateRect(hwnd, NULL, TRUE);
            return result;
        }
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(hwnd)) {
            HWND parent = GetParent(hwnd);
            SetFocus(hwnd);
            commit_toggle_button_toggle(hwnd);
            commit_toggle_button_redraw_now(hwnd);
            if (parent) {
                SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(hwnd), BN_CLICKED), (LPARAM)hwnd);
            }
        }
        return 0;
    case WM_KEYDOWN:
        if (IsWindowEnabled(hwnd) && (w_param == VK_SPACE || w_param == VK_RETURN)) {
            HWND parent = GetParent(hwnd);
            commit_toggle_button_toggle(hwnd);
            commit_toggle_button_redraw_now(hwnd);
            if (parent) {
                SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(hwnd), BN_CLICKED), (LPARAM)hwnd);
            }
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            draw_commit_toggle_button(hwnd, dc);
            EndPaint(hwnd, &ps);
        }
        return 0;
    case WM_DESTROY:
        RemovePropW(hwnd, L"gitPrimeToggleButtonFont");
        break;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL register_commit_toggle_button_class(void) {
    WNDCLASSW wc;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = commit_toggle_button_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitToggleButton";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);

    if (RegisterClassW(&wc)) {
        return TRUE;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

static LRESULT CALLBACK commit_group_box_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    switch (message) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        RECT text_rect;
        wchar_t caption[64];
        int text_left = 12;
        SIZE text_size = { 0, 0 };
        HPEN pen = CreatePen(PS_SOLID, 1, g_commit_group_border_color);
        HGDIOBJ old_pen = NULL;
        HGDIOBJ old_font;

        GetClientRect(hwnd, &rc);
        FillRect(dc, &rc, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));

        caption[0] = L'\0';
        GetWindowTextW(hwnd, caption, ARRAYSIZE(caption));
        old_font = SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, g_commit_label_tone_color);
        if (caption[0]) {
            GetTextExtentPoint32W(dc, caption, (int)wcslen(caption), &text_size);
        }
        text_rect.left = text_left;
        text_rect.top = 0;
        text_rect.right = text_left + text_size.cx;
        text_rect.bottom = max(text_size.cy, 1) + 2;
        DrawTextW(dc, caption, -1, &text_rect, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);

        if (pen) {
            int top = max((text_size.cy / 2) + 1, 7);
            int gap_right = text_left + text_size.cx + 10;
            old_pen = SelectObject(dc, pen);
            MoveToEx(dc, gap_right, top, NULL);
            LineTo(dc, rc.right - 1, top);
            if (old_pen) {
                SelectObject(dc, old_pen);
            }
            DeleteObject(pen);
        }

        if (old_font) {
            SelectObject(dc, old_font);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    }

    if (g_commit_group_box_prev_proc) {
        return CallWindowProcW(g_commit_group_box_prev_proc, hwnd, message, w_param, l_param);
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static COLORREF blend_color(COLORREF foreground, COLORREF background, int foreground_percent) {
    int background_percent = 100 - foreground_percent;
    int red = ((int)GetRValue(foreground) * foreground_percent + (int)GetRValue(background) * background_percent) / 100;
    int green = ((int)GetGValue(foreground) * foreground_percent + (int)GetGValue(background) * background_percent) / 100;
    int blue = ((int)GetBValue(foreground) * foreground_percent + (int)GetBValue(background) * background_percent) / 100;

    return RGB(red, green, blue);
}

/* Scales every channel of a colour by the requested percentage, clamped at white. */
static COLORREF brighten_color(COLORREF color, int percent) {
    int red;
    int green;
    int blue;

    if (percent < 0) {
        percent = 0;
    }
    red = (int)GetRValue(color) * percent / 100;
    green = (int)GetGValue(color) * percent / 100;
    blue = (int)GetBValue(color) * percent / 100;

    return RGB(min(red, 255), min(green, 255), min(blue, 255));
}

/* Show Log rows keep their time, date and author fields readable: the selected row
   renders that metadata at double brightness so it stands out on the highlighted surface. */
#define LOG_SELECTED_ROW_METADATA_PERCENT 200

static COLORREF log_metadata_text_color(COLORREF base, BOOL selected_row) {
    return selected_row ? brighten_color(base, LOG_SELECTED_ROW_METADATA_PERCENT) : base;
}

/* The day number in the date column and the hour plus AM/PM in the time column share
   this accent tone; the rest of those fields stays in the dim metadata tone. */
static COLORREF log_metadata_highlight_color(BOOL selected_row) {
    return log_metadata_text_color(g_log_date_day_text_color, selected_row);
}

static void draw_commit_filter_edit_border(HWND hwnd) {
    HDC dc;
    RECT rc;
    HPEN pen;
    HGDIOBJ old_pen;
    HGDIOBJ old_brush;
    COLORREF border_color;

    dc = GetWindowDC(hwnd);
    if (!dc) {
        return;
    }
    GetWindowRect(hwnd, &rc);
    OffsetRect(&rc, -rc.left, -rc.top);
    border_color = !IsWindowEnabled(hwnd) ? g_commit_panel_color : g_commit_filter_idle_border_color;
    pen = CreatePen(PS_SOLID, 1, border_color);
    if (pen) {
        old_pen = SelectObject(dc, pen);
        old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
        if (old_brush) {
            SelectObject(dc, old_brush);
        }
        if (old_pen) {
            SelectObject(dc, old_pen);
        }
        DeleteObject(pen);
    }
    ReleaseDC(hwnd, dc);
}

static LRESULT CALLBACK commit_filter_edit_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    LRESULT result;

    if (message == WM_CHAR && commit_message_consume_suppressed_char(hwnd, w_param)) {
        return 0;
    }

    if (message == WM_KEYDOWN && commit_text_edit_handle_control_key(hwnd, w_param)) {
        return 0;
    }

    if (message == WM_SETFOCUS || message == WM_KILLFOCUS || message == WM_SETTEXT) {
        HWND parent = GetParent(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_FRAME);
        if (parent) {
            HWND icon = GetDlgItem(parent, IDC_COMMIT_FILTER_ICON);
            if (icon) {
                InvalidateRect(icon, NULL, TRUE);
            }
        }
    }

    if (message == WM_NCDESTROY) {
        if (g_commit_filter_edit_prev_proc) {
            WNDPROC prev = g_commit_filter_edit_prev_proc;
            g_commit_filter_edit_prev_proc = NULL;
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);
            return CallWindowProcW(prev, hwnd, message, w_param, l_param);
        }
    }

    result = g_commit_filter_edit_prev_proc
        ? CallWindowProcW(g_commit_filter_edit_prev_proc, hwnd, message, w_param, l_param)
        : DefWindowProcW(hwnd, message, w_param, l_param);

    if (message == WM_NCPAINT || message == WM_PAINT || message == WM_SETFOCUS || message == WM_KILLFOCUS) {
        draw_commit_filter_edit_border(hwnd);
    }
    return result;
}

static void begin_commit_button_push_visual(CommitWindowState* state) {
    HWND submit;

    if (!state || !state->hwnd) {
        return;
    }

    submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
    if (!submit || !IsWindow(submit)) {
        return;
    }

    SendMessageW(submit, BM_SETSTATE, TRUE, 0);
    RedrawWindow(submit, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_FRAME);
}

static void end_commit_button_push_visual(CommitWindowState* state) {
    HWND submit;

    if (!state || !state->hwnd) {
        return;
    }

    submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
    if (!submit || !IsWindow(submit)) {
        return;
    }

    SendMessageW(submit, BM_SETSTATE, FALSE, 0);
    RedrawWindow(submit, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_FRAME);
}

static void begin_cancel_button_push_visual(CommitWindowState* state) {
    HWND cancel;

    if (!state || !state->hwnd) {
        return;
    }

    cancel = GetDlgItem(state->hwnd, IDC_COMMIT_CANCEL);
    if (!cancel || !IsWindow(cancel)) {
        return;
    }

    SendMessageW(cancel, BM_SETSTATE, TRUE, 0);
    RedrawWindow(cancel, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_FRAME);
}

static void end_cancel_button_push_visual(CommitWindowState* state) {
    HWND cancel;

    if (!state || !state->hwnd) {
        return;
    }

    cancel = GetDlgItem(state->hwnd, IDC_COMMIT_CANCEL);
    if (!cancel || !IsWindow(cancel)) {
        return;
    }

    SendMessageW(cancel, BM_SETSTATE, FALSE, 0);
    RedrawWindow(cancel, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_FRAME);
}

static LRESULT CALLBACK commit_progress_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    switch (message) {
    case WM_ERASEBKGND: {
        RECT rect;
        GetClientRect(hwnd, &rect);
        FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)w_param;
        SetTextColor(dc, g_commit_text_color);
        SetBkColor(dc, g_commit_background_color);
        return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)l_param;
        if (dis && dis->CtlID == IDC_COMMIT_PROGRESS_BAR) {
            RECT rc = dis->rcItem;
            RECT fill;
            wchar_t percent_text[16];
            int width = rc.right - rc.left;
            int pos = (int)(INT_PTR)GetPropW(hwnd, COMMIT_PROGRESS_POS_PROP);
            HBRUSH track = CreateSolidBrush(g_commit_filter_idle_color);
            HBRUSH fill_brush = CreateSolidBrush(g_commit_button_submit_normal_color);
            HPEN border = CreatePen(PS_SOLID, 1, g_commit_group_border_color);
            HPEN old_pen = (HPEN)SelectObject(dis->hDC, border);

            if (pos < 0) {
                pos = 0;
            } else if (pos > 100) {
                pos = 100;
            }

            FillRect(dis->hDC, &rc, track);
            SelectObject(dis->hDC, GetStockObject(NULL_BRUSH));
            Rectangle(dis->hDC, rc.left, rc.top, rc.right, rc.bottom);

            fill = rc;
            fill.left = rc.left + 2;
            fill.right = fill.left + max(0, ((width - 4) * pos) / 100);
            fill.top = rc.top + 2;
            fill.bottom = rc.bottom - 2;
            if (fill.right > fill.left && fill.bottom > fill.top) {
                FillRect(dis->hDC, &fill, fill_brush);
            }

            StringCchPrintfW(percent_text, ARRAYSIZE(percent_text), L"%d%%", pos);
            SetBkMode(dis->hDC, TRANSPARENT);
            SetTextColor(dis->hDC, g_commit_text_color);
            DrawTextW(dis->hDC, percent_text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

            SelectObject(dis->hDC, old_pen);
            DeleteObject(border);
            DeleteObject(track);
            DeleteObject(fill_brush);
            return TRUE;
        }
        break;
    }
    case WM_TIMER:
        if (w_param == IDT_COMMIT_PROGRESS_ANIMATE) {
            int pos = (int)(INT_PTR)GetPropW(hwnd, COMMIT_PROGRESS_POS_PROP);
            int target = (int)(INT_PTR)GetPropW(hwnd, COMMIT_PROGRESS_TARGET_PROP);
            HWND bar = GetDlgItem(hwnd, IDC_COMMIT_PROGRESS_BAR);
            HWND label = GetDlgItem(hwnd, IDC_COMMIT_PROGRESS_LABEL);
            if (target < 0) {
                target = 0;
            } else if (target > 100) {
                target = 100;
            }
            if (pos < target) {
                ++pos;
                SetPropW(hwnd, COMMIT_PROGRESS_POS_PROP, (HANDLE)(INT_PTR)pos);
            }
            if (bar) {
                InvalidateRect(bar, NULL, FALSE);
            }
            if (label) {
                InvalidateRect(label, NULL, FALSE);
            }
            return 0;
        }
        break;
    case WM_CLOSE:
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, IDT_COMMIT_PROGRESS_ANIMATE);
        RemovePropW(hwnd, COMMIT_PROGRESS_POS_PROP);
        RemovePropW(hwnd, COMMIT_PROGRESS_TARGET_PROP);
        return 0;
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static void ensure_commit_progress_class(void) {
    static BOOL registered;
    WNDCLASSW wc;

    if (registered) {
        return;
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = commit_progress_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitProgressWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);
    registered = TRUE;
}

static void pump_ui_messages(void) {
    MSG message;
    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

static void set_commit_progress_target(CommitWindowState* state, int target_percent) {
    HWND bar;
    if (!state || !state->progress_hwnd) {
        return;
    }
    if (target_percent < 0) {
        target_percent = 0;
    } else if (target_percent > 100) {
        target_percent = 100;
    }
    SetPropW(state->progress_hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)target_percent);
    bar = GetDlgItem(state->progress_hwnd, IDC_COMMIT_PROGRESS_BAR);
    if (bar) {
        InvalidateRect(bar, NULL, FALSE);
    }
}

static void show_commit_progress(CommitWindowState* state, const wchar_t* text, int target_percent) {
    RECT owner_rect;
    int width = 380;
    int height = 124;
    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;

    if (!state || !state->progress_visible_for_operation || state->progress_hwnd) {
        return;
    }

    ensure_commit_progress_class();
    if (state->hwnd && GetWindowRect(state->hwnd, &owner_rect)) {
        x = owner_rect.left + ((owner_rect.right - owner_rect.left) - width) / 2;
        y = owner_rect.top + ((owner_rect.bottom - owner_rect.top) - height) / 2;
    }

    state->progress_hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"gitPrimeCommitProgressWindow",
        L"Commit",
        WS_POPUP | WS_CAPTION,
        x,
        y,
        width,
        height,
        state->hwnd,
        NULL,
        g_instance,
        NULL);
    if (!state->progress_hwnd) {
        return;
    }
    apply_native_dark_mode(state->progress_hwnd);
    state->progress_started_tick = GetTickCount();

    state->progress_label = CreateWindowExW(0, WC_STATICW, text ? text : L"Working...",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 10, width - 32, 34,
        state->progress_hwnd, (HMENU)IDC_COMMIT_PROGRESS_LABEL, g_instance, NULL);
    state->progress_bar = CreateWindowExW(0, WC_STATICW, L"",
        WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 16, 54, width - 32, 18,
        state->progress_hwnd, (HMENU)IDC_COMMIT_PROGRESS_BAR, g_instance, NULL);
    if (state->progress_label) {
        SendMessageW(state->progress_label, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    }
    SetPropW(state->progress_hwnd, COMMIT_PROGRESS_POS_PROP, 0);
    SetPropW(state->progress_hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)0);
    set_commit_progress_target(state, target_percent);
    SetTimer(state->progress_hwnd, IDT_COMMIT_PROGRESS_ANIMATE, 120, NULL);
    ShowWindow(state->progress_hwnd, SW_SHOW);
    UpdateWindow(state->progress_hwnd);
    pump_ui_messages();
}

static void update_commit_progress(CommitWindowState* state, const wchar_t* text, int target_percent) {
    wchar_t label_text[256];
    DWORD elapsed_ms;
    if (!state || !state->progress_hwnd) {
        return;
    }
    if (state->progress_label && text) {
        elapsed_ms = state->progress_started_tick ? (GetTickCount() - state->progress_started_tick) : 0;
        StringCchPrintfW(label_text, ARRAYSIZE(label_text), L"%s  (%lus)", text, (unsigned long)(elapsed_ms / 1000));
        SetWindowTextW(state->progress_label, label_text);
    }
    set_commit_progress_target(state, target_percent);
    UpdateWindow(state->progress_hwnd);
    pump_ui_messages();
}

static void close_commit_progress(CommitWindowState* state) {
    if (!state || !state->progress_hwnd) {
        return;
    }
    DestroyWindow(state->progress_hwnd);
    state->progress_hwnd = NULL;
    state->progress_label = NULL;
    state->progress_bar = NULL;
    pump_ui_messages();
}

static void set_operation_progress_target(OperationProgressState* state, int target_percent) {
    HWND bar;
    if (!state || !state->hwnd) {
        return;
    }
    if (target_percent < 0) {
        target_percent = 0;
    } else if (target_percent > 100) {
        target_percent = 100;
    }
    SetPropW(state->hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)target_percent);
    bar = GetDlgItem(state->hwnd, IDC_COMMIT_PROGRESS_BAR);
    if (bar) {
        InvalidateRect(bar, NULL, FALSE);
    }
}

static void show_operation_progress(OperationProgressState* state, HWND owner, const wchar_t* title, const wchar_t* text, int target_percent) {
    RECT owner_rect;
    int width = 380;
    int height = 156;
    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;

    if (!state || state->hwnd) {
        return;
    }

    ensure_commit_progress_class();
    state->owner = owner;
    state->title = title ? title : APP_TITLE;
    if (owner && GetWindowRect(owner, &owner_rect)) {
        x = owner_rect.left + ((owner_rect.right - owner_rect.left) - width) / 2;
        y = owner_rect.top + ((owner_rect.bottom - owner_rect.top) - height) / 2;
    }

    state->hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        L"gitPrimeCommitProgressWindow",
        state->title,
        WS_POPUP | WS_CAPTION,
        x,
        y,
        width,
        height,
        owner,
        NULL,
        g_instance,
        NULL);
    if (!state->hwnd) {
        return;
    }
    apply_native_dark_mode(state->hwnd);
    state->started_tick = GetTickCount();
    state->label = CreateWindowExW(0, WC_STATICW, text ? text : L"Working...",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 10, width - 32, 34,
        state->hwnd, (HMENU)IDC_COMMIT_PROGRESS_LABEL, g_instance, NULL);
    state->bar = CreateWindowExW(0, WC_STATICW, L"",
        WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 16, 54, width - 32, 18,
        state->hwnd, (HMENU)IDC_COMMIT_PROGRESS_BAR, g_instance, NULL);
    state->rate_label = CreateWindowExW(0, WC_STATICW, L"Transfer: --",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 84, width - 32, 24,
        state->hwnd, NULL, g_instance, NULL);
    if (state->label) {
        SendMessageW(state->label, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    }
    if (state->rate_label) {
        SendMessageW(state->rate_label, WM_SETFONT, (WPARAM)(g_ui_small_font ? g_ui_small_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT))), TRUE);
    }
    SetPropW(state->hwnd, COMMIT_PROGRESS_POS_PROP, 0);
    SetPropW(state->hwnd, COMMIT_PROGRESS_TARGET_PROP, (HANDLE)(INT_PTR)0);
    set_operation_progress_target(state, target_percent);
    SetTimer(state->hwnd, IDT_COMMIT_PROGRESS_ANIMATE, 120, NULL);
    ShowWindow(state->hwnd, SW_SHOW);
    UpdateWindow(state->hwnd);
    pump_ui_messages();
}

static void update_operation_progress(OperationProgressState* state, const wchar_t* text, int target_percent) {
    wchar_t label_text[256];
    DWORD elapsed_ms;
    if (!state || !state->hwnd) {
        return;
    }
    if (state->label && text) {
        elapsed_ms = state->started_tick ? (GetTickCount() - state->started_tick) : 0;
        StringCchPrintfW(label_text, ARRAYSIZE(label_text), L"%s  (%lus)", text, (unsigned long)(elapsed_ms / 1000));
        SetWindowTextW(state->label, label_text);
    }
    set_operation_progress_target(state, target_percent);
    UpdateWindow(state->hwnd);
    pump_ui_messages();
}

static void update_operation_transfer_rate(OperationProgressState* state, const wchar_t* rate_text) {
    wchar_t text[128];
    if (!state || !state->rate_label || !rate_text || !rate_text[0]) {
        return;
    }
    StringCchPrintfW(text, ARRAYSIZE(text), L"Transfer: %s", rate_text);
    SetWindowTextW(state->rate_label, text);
    InvalidateRect(state->rate_label, NULL, FALSE);
    UpdateWindow(state->rate_label);
}

static void close_operation_progress(OperationProgressState* state) {
    if (!state || !state->hwnd) {
        return;
    }
    DestroyWindow(state->hwnd);
    ZeroMemory(state, sizeof(*state));
    pump_ui_messages();
}

static void set_commit_operation_active(CommitWindowState* state, BOOL active) {
    if (!state || !state->hwnd) {
        return;
    }
    state->commit_in_progress = active;
    EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), !active);
    EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_CANCEL), !active);
}

static void queue_commit_execution(CommitWindowState* state) {
    if (!state || !state->hwnd || !IsWindow(state->hwnd) || state->commit_in_progress) {
        return;
    }

    begin_commit_button_push_visual(state);
    PostMessageW(state->hwnd, COMMIT_MSG_EXECUTE, 0, 0);
}

static void queue_cancel_execution(CommitWindowState* state) {
    if (!state || !state->hwnd || !IsWindow(state->hwnd)) {
        return;
    }

    begin_cancel_button_push_visual(state);
    PostMessageW(state->hwnd, COMMIT_CANCEL_MSG_EXECUTE, 0, 0);
}

static wchar_t* duplicate_commit_path(const wchar_t* path) {
    return duplicate_wide(path);
}

static int commit_list_row_count(CommitWindowState* state) {
    return state ? (int)state->row_count : 0;
}

static CommitListRow* commit_list_row_at(CommitWindowState* state, int index) {
    if (!state || index < 0 || (size_t)index >= state->row_count) {
        return NULL;
    }
    return &state->rows[index];
}

static int commit_list_insert_row(CommitWindowState* state, const wchar_t* path, LPARAM l_param) {
    CommitListRow* row;
    size_t next_capacity;
    if (!state) {
        return -1;
    }
    if (state->row_count == state->row_capacity) {
        next_capacity = state->row_capacity ? state->row_capacity * 2 : 64;
        row = (CommitListRow*)realloc(state->rows, next_capacity * sizeof(CommitListRow));
        if (!row) {
            return -1;
        }
        state->rows = row;
        state->row_capacity = next_capacity;
    }
    row = &state->rows[state->row_count];
    ZeroMemory(row, sizeof(*row));
    if (path) {
        StringCchCopyW(row->text[0], ARRAYSIZE(row->text[0]), path);
    }
    row->l_param = l_param;
    row->checked = TRUE;
    row->tree_depth = 0;
    row->is_folder_row = FALSE;
    ++state->row_count;
    return (int)(state->row_count - 1);
}

static void commit_list_set_text(CommitWindowState* state, int index, int col, const wchar_t* text) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!row || col < 0 || col >= 5) {
        return;
    }
    StringCchCopyW(row->text[col], ARRAYSIZE(row->text[col]), text ? text : L"");
}

static void commit_list_get_text(CommitWindowState* state, int index, int col, wchar_t* out, size_t out_count) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    if (!row || col < 0 || col >= 5) {
        return;
    }
    StringCchCopyW(out, out_count, row->text[col]);
}

static BOOL commit_list_get_check(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    return row ? row->checked : FALSE;
}

static void commit_list_set_check(CommitWindowState* state, int index, BOOL checked) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (row) {
        row->checked = checked;
    }
}

static void commit_list_select_only(CommitWindowState* state, int index) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        state->rows[i].selected = (i == index);
    }
}

static int commit_list_next_selected(CommitWindowState* state, int after) {
    int i;
    if (!state) {
        return -1;
    }
    for (i = after + 1; i < (int)state->row_count; ++i) {
        if (state->rows[i].selected) {
            return i;
        }
    }
    return -1;
}

static const wchar_t* commit_item_path_param(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!row) {
        return NULL;
    }
    if ((row->l_param & 1) != 0) {
        return NULL;
    }
    return (const wchar_t*)row->l_param;
}

static const wchar_t* commit_item_folder_path_param(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (!row) {
        return NULL;
    }
    if ((row->l_param & 1) == 0) {
        return NULL;
    }
    return (const wchar_t*)(row->l_param & ~(LPARAM)1);
}

static void clear_commit_file_rows(CommitWindowState* state) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        if (state->rows[i].l_param) {
            void* row_path = (void*)(state->rows[i].l_param & ~(LPARAM)1);
            free(row_path);
        }
    }
    state->row_count = 0;
    state->selection_anchor = -1;
    state->drag_select_active = FALSE;
    state->drag_select_box_visible = FALSE;
    if (state->file_list && !state->suppress_file_list_invalidate) {
        InvalidateRect(state->file_list, NULL, TRUE);
    }
}

static void free_commit_changes_back_buffer(CommitWindowState* state) {
    if (!state) {
        return;
    }
    if (state->changes_back_bitmap) {
        DeleteObject(state->changes_back_bitmap);
        state->changes_back_bitmap = NULL;
    }
    state->changes_back_width = 0;
    state->changes_back_height = 0;
}

static int find_collapsed_folder_index(CommitWindowState* state, const wchar_t* folder_path) {
    size_t i;
    if (!state || !folder_path || !folder_path[0]) {
        return -1;
    }
    for (i = 0; i < state->collapsed_folder_count; ++i) {
        if (_wcsicmp(state->collapsed_folders[i].path, folder_path) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static BOOL is_folder_collapsed(CommitWindowState* state, const wchar_t* folder_path) {
    int i = find_collapsed_folder_index(state, folder_path);
    return (i >= 0) ? state->collapsed_folders[i].collapsed : FALSE;
}

static void toggle_folder_collapsed(CommitWindowState* state, const wchar_t* folder_path) {
    int i;
    CollapsedFolderState* next;
    size_t next_capacity;
    if (!state || !folder_path || !folder_path[0]) {
        return;
    }
    i = find_collapsed_folder_index(state, folder_path);
    if (i >= 0) {
        state->collapsed_folders[i].collapsed = !state->collapsed_folders[i].collapsed;
        return;
    }
    if (state->collapsed_folder_count == state->collapsed_folder_capacity) {
        next_capacity = state->collapsed_folder_capacity ? state->collapsed_folder_capacity * 2 : 16;
        next = (CollapsedFolderState*)realloc(state->collapsed_folders, next_capacity * sizeof(CollapsedFolderState));
        if (!next) {
            return;
        }
        state->collapsed_folders = next;
        state->collapsed_folder_capacity = next_capacity;
    }
    ZeroMemory(&state->collapsed_folders[state->collapsed_folder_count], sizeof(state->collapsed_folders[state->collapsed_folder_count]));
    StringCchCopyW(state->collapsed_folders[state->collapsed_folder_count].path, ARRAYSIZE(state->collapsed_folders[state->collapsed_folder_count].path), folder_path);
    state->collapsed_folders[state->collapsed_folder_count].collapsed = TRUE;
    ++state->collapsed_folder_count;
}

static void update_folder_row_marker(CommitWindowState* state, const wchar_t* folder_path) {
    int i;
    if (!state || !folder_path || !folder_path[0]) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        const wchar_t* row_folder = commit_item_folder_path_param(state, i);
        wchar_t* marker;
        if (!row_folder || _wcsicmp(row_folder, folder_path) != 0) {
            continue;
        }
        marker = wcsrchr(state->rows[i].text[0], L'[');
        if (marker) {
            if (is_folder_collapsed(state, folder_path)) {
                int file_count = 0;
                int row_index;
                for (row_index = 0; row_index < (int)state->row_count; ++row_index) {
                    const wchar_t* item_path;
                    if (state->rows[row_index].is_folder_row) {
                        continue;
                    }
                    item_path = commit_item_path_param(state, row_index);
                    if (path_is_within_folder(item_path, folder_path)) {
                        ++file_count;
                    }
                }
                StringCchPrintfW(marker,
                    ARRAYSIZE(state->rows[i].text[0]) - (size_t)(marker - state->rows[i].text[0]),
                    L"[+] (%dfiles)",
                    file_count);
            } else {
                StringCchCopyW(marker, ARRAYSIZE(state->rows[i].text[0]) - (size_t)(marker - state->rows[i].text[0]), L"[-]");
            }
        }
    }
}

static BOOL get_synthetic_header_folder_path(CommitWindowState* state, int row, wchar_t* folder_path, size_t folder_path_count) {
    const wchar_t* row_path;
    if (!state || !state->file_list || row < 0 || !folder_path || folder_path_count == 0) {
        return FALSE;
    }
    row_path = commit_item_folder_path_param(state, row);
    if (!row_path || !row_path[0]) {
        return FALSE;
    }
    StringCchCopyW(folder_path, folder_path_count, row_path);
    return folder_path[0] != L'\0';
}

static BOOL path_is_within_folder(const wchar_t* item_path, const wchar_t* folder_path) {
    size_t folder_len;
    if (!item_path || !item_path[0] || !folder_path || !folder_path[0]) {
        return FALSE;
    }
    folder_len = wcslen(folder_path);
    if (_wcsnicmp(item_path, folder_path, folder_len) != 0) {
        return FALSE;
    }
    return item_path[folder_len] == L'\0' || item_path[folder_len] == L'/' || item_path[folder_len] == L'\\';
}

static void set_folder_children_check_state(CommitWindowState* state, const wchar_t* folder_path, BOOL checked) {
    int row_count;
    int i;
    if (!state || !folder_path || !folder_path[0]) {
        return;
    }
    row_count = commit_list_row_count(state);
    state->suppress_check_events = TRUE;
    for (i = 0; i < row_count; ++i) {
        const wchar_t* file_path = commit_item_path_param(state, i);
        const wchar_t* header_path = commit_item_folder_path_param(state, i);
        const wchar_t* row_path = file_path ? file_path : header_path;
        if (row_path && path_is_within_folder(row_path, folder_path)) {
            commit_list_set_check(state, i, checked);
        }
    }
    state->suppress_check_events = FALSE;
}

static const wchar_t* commit_display_name(const wchar_t* full_path, BOOL shorten_parent_prefix) {
    const wchar_t* slash;
    const wchar_t* backslash;
    const wchar_t* cut;
    if (!full_path) {
        return L"";
    }
    if (!shorten_parent_prefix) {
        return full_path;
    }
    slash = wcsrchr(full_path, L'/');
    backslash = wcsrchr(full_path, L'\\');
    cut = slash;
    if (backslash && (!cut || backslash > cut)) {
        cut = backslash;
    }
    return cut ? (cut + 1) : full_path;
}

static void commit_parent_path(const wchar_t* full_path, wchar_t* parent, size_t parent_count) {
    const wchar_t* name = commit_display_name(full_path, TRUE);
    size_t prefix_len;
    if (!parent || parent_count == 0) {
        return;
    }
    parent[0] = L'\0';
    if (!full_path || !name || name <= full_path) {
        return;
    }
    prefix_len = (size_t)(name - full_path - 1);
    if (prefix_len > 0) {
        StringCchCopyNW(parent, parent_count, full_path, prefix_len);
    }
}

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

static void apply_default_commit_message(CommitWindowState* state) {
    wchar_t exe_path[MAX_PATH];
    wchar_t default_message_path[MAX_PATH];
    wchar_t* default_message;

    if (GetModuleFileNameW(NULL, exe_path, ARRAYSIZE(exe_path)) == 0) {
        return;
    }
    if (!build_install_path(exe_path, L"default\\commit_msg.txt", default_message_path, ARRAYSIZE(default_message_path))) {
        return;
    }

    default_message = NULL;
    if (!load_utf8_text_file_alloc(default_message_path, &default_message) || !default_message) {
        free(default_message);
        return;
    }

    SetWindowTextW(state->edit, default_message);
    free(default_message);
}

static BOOL run_process_capture(const wchar_t* command_line, wchar_t** output, DWORD* exit_code) {
    SECURITY_ATTRIBUTES security;
    PROCESS_INFORMATION process_info;
    STARTUPINFOW startup_info;
    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE local_read;
    HANDLE stdin_handle;
    HANDLE nul_input;
    BYTE chunk[65536];
    char* bytes;
    size_t size;
    size_t capacity;
    DWORD bytes_read;
    BOOL ok;
    wchar_t* converted;
    wchar_t* mutable_command;

    *output = NULL;
    if (exit_code) {
        *exit_code = 1;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        return FALSE;
    }

    if (!DuplicateHandle(GetCurrentProcess(), read_pipe, GetCurrentProcess(), &local_read, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return FALSE;
    }

    CloseHandle(read_pipe);

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    nul_input = NULL;
    if (!stdin_handle || stdin_handle == INVALID_HANDLE_VALUE) {
        nul_input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (nul_input != INVALID_HANDLE_VALUE) {
            stdin_handle = nul_input;
        } else {
            nul_input = NULL;
            stdin_handle = NULL;
        }
    }
    startup_info.hStdInput = stdin_handle;
    startup_info.hStdOutput = write_pipe;
    startup_info.hStdError = write_pipe;

    ZeroMemory(&process_info, sizeof(process_info));

    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        CloseHandle(local_read);
        CloseHandle(write_pipe);
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_input) {
        CloseHandle(nul_input);
    }
    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(local_read);
        return FALSE;
    }

    bytes = NULL;
    size = 0;
    capacity = 0;
    for (;;) {
        size_t needed;
        char* next;

        bytes_read = 0;
        if (!ReadFile(local_read, chunk, (DWORD)sizeof(chunk), &bytes_read, NULL) || bytes_read == 0) {
            break;
        }

        needed = size + bytes_read + 1;

        if (needed > capacity) {
            size_t next_capacity = capacity == 0 ? 8192 : capacity * 2;
            while (next_capacity < needed) {
                next_capacity *= 2;
            }

            next = (char*)realloc(bytes, next_capacity);
            if (!next) {
                free(bytes);
                bytes = NULL;
                break;
            }

            bytes = next;
            capacity = next_capacity;
        }

        memcpy(bytes + size, chunk, bytes_read);
        size += bytes_read;
    }

    if (bytes) {
        bytes[size] = '\0';
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);
    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    CloseHandle(local_read);

    if (!bytes) {
        bytes = (char*)calloc(1, 1);
        if (!bytes) {
            return FALSE;
        }
    }

    converted = NULL;
    if (!utf8_to_wide_alloc(bytes, &converted)) {
        free(bytes);
        return FALSE;
    }

    free(bytes);
    *output = converted;
    return TRUE;
}

static BOOL run_process_has_output(const wchar_t* command_line, BOOL* has_output, DWORD* exit_code) {
    SECURITY_ATTRIBUTES security;
    PROCESS_INFORMATION process_info;
    STARTUPINFOW startup_info;
    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE local_read;
    HANDLE stdin_handle;
    HANDLE nul_input;
    BYTE byte;
    DWORD bytes_read;
    BOOL ok;
    wchar_t* mutable_command;

    if (has_output) {
        *has_output = FALSE;
    }
    if (exit_code) {
        *exit_code = 1;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        return FALSE;
    }

    if (!DuplicateHandle(GetCurrentProcess(), read_pipe, GetCurrentProcess(), &local_read, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return FALSE;
    }

    CloseHandle(read_pipe);

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    nul_input = NULL;
    if (!stdin_handle || stdin_handle == INVALID_HANDLE_VALUE) {
        nul_input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (nul_input != INVALID_HANDLE_VALUE) {
            stdin_handle = nul_input;
        } else {
            nul_input = NULL;
            stdin_handle = NULL;
        }
    }
    startup_info.hStdInput = stdin_handle;
    startup_info.hStdOutput = write_pipe;
    startup_info.hStdError = write_pipe;

    ZeroMemory(&process_info, sizeof(process_info));

    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        CloseHandle(local_read);
        CloseHandle(write_pipe);
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_input) {
        CloseHandle(nul_input);
    }
    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(local_read);
        return FALSE;
    }

    bytes_read = 0;
    if (ReadFile(local_read, &byte, 1, &bytes_read, NULL) && bytes_read > 0) {
        if (has_output) {
            *has_output = TRUE;
        }
        TerminateProcess(process_info.hProcess, 0);
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);
    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    CloseHandle(local_read);
    return TRUE;
}

static BOOL run_git_capture(const wchar_t* repo_path, const wchar_t* arguments, wchar_t** output, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];

    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git))) {
        return FALSE;
    }

    if (repo_path && repo_path[0]) {
        if (!quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
            return FALSE;
        }

        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s %s", quoted_git, arguments))) {
            return FALSE;
        }
    }

    ++g_git_process_count;
    return run_process_capture(command, output, exit_code);
}

static BOOL run_git_has_output(const wchar_t* repo_path, const wchar_t* arguments, BOOL* has_output, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];

    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git))) {
        return FALSE;
    }

    if (repo_path && repo_path[0]) {
        if (!quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
            return FALSE;
        }

        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s %s", quoted_git, arguments))) {
            return FALSE;
        }
    }

    ++g_git_process_count;
    return run_process_has_output(command, has_output, exit_code);
}

static BOOL run_process_wait_silent(const wchar_t* command_line, DWORD* exit_code) {
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    SECURITY_ATTRIBUTES security;
    HANDLE nul_output;
    wchar_t* mutable_command;
    BOOL ok;

    if (exit_code) {
        *exit_code = 1;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    nul_output = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (nul_output == INVALID_HANDLE_VALUE) {
        nul_output = NULL;
    }

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup_info.hStdOutput = nul_output ? nul_output : GetStdHandle(STD_OUTPUT_HANDLE);
    startup_info.hStdError = nul_output ? nul_output : GetStdHandle(STD_ERROR_HANDLE);

    ZeroMemory(&process_info, sizeof(process_info));
    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        if (nul_output) {
            CloseHandle(nul_output);
        }
        return FALSE;
    }

    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_output) {
        CloseHandle(nul_output);
    }
    if (!ok) {
        return FALSE;
    }

    while (WaitForSingleObject(process_info.hProcess, 20) == WAIT_TIMEOUT) {
        pump_ui_messages();
    }
    pump_ui_messages();

    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return TRUE;
}

static BOOL run_git_wait_silent(const wchar_t* repo_path, const wchar_t* arguments, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];

    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git))) {
        return FALSE;
    }

    if (repo_path && repo_path[0]) {
        if (!quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
            return FALSE;
        }
        if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
            return FALSE;
        }
    } else if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s %s", quoted_git, arguments))) {
        return FALSE;
    }

    ++g_git_process_count;
    return run_process_wait_silent(command, exit_code);
}

static BOOL append_process_output_bytes(char** bytes, size_t* size, size_t* capacity, const BYTE* chunk, DWORD chunk_size) {
    size_t needed;
    char* next;

    if (!bytes || !size || !capacity || !chunk || chunk_size == 0) {
        return TRUE;
    }

    needed = *size + (size_t)chunk_size + 1;
    if (needed > *capacity) {
        size_t next_capacity = *capacity == 0 ? 8192 : *capacity * 2;
        while (next_capacity < needed) {
            next_capacity *= 2;
        }
        next = (char*)realloc(*bytes, next_capacity);
        if (!next) {
            return FALSE;
        }
        *bytes = next;
        *capacity = next_capacity;
    }

    memcpy(*bytes + *size, chunk, chunk_size);
    *size += chunk_size;
    (*bytes)[*size] = '\0';
    return TRUE;
}

static BOOL find_latest_substring(const char* text, const char* needle, const char** match) {
    const char* cursor;
    const char* found = NULL;

    if (!text || !needle || !needle[0] || !match) {
        return FALSE;
    }

    cursor = text;
    while ((cursor = strstr(cursor, needle)) != NULL) {
        found = cursor;
        ++cursor;
    }

    if (!found) {
        return FALSE;
    }
    *match = found;
    return TRUE;
}

static BOOL parse_git_transfer_progress_from_bytes(const char* text, int* percent, const wchar_t** label, BOOL clone_progress_map) {
    static const char* phases[] = {
        "Enumerating objects:",
        "Counting objects:",
        "Compressing objects:",
        "Writing objects:",
        "Receiving objects:",
        "Resolving deltas:",
        "Checking out files:"
    };
    static const wchar_t* labels[] = {
        L"Enumerating objects...",
        L"Counting objects...",
        L"Compressing objects...",
        L"Writing objects...",
        L"Receiving objects...",
        L"Resolving deltas...",
        L"Checking out files..."
    };
    static const int phase_start[] = { 2, 5, 10, 15, 20, 88, 95 };
    static const int phase_end[] = { 5, 10, 15, 20, 88, 95, 99 };
    static const int clone_phase_start[] = { 2, 5, 10, 15, 20, 95, 98 };
    static const int clone_phase_end[] = { 5, 10, 15, 20, 95, 98, 99 };
    const int* starts = clone_progress_map ? clone_phase_start : phase_start;
    const int* ends = clone_progress_map ? clone_phase_end : phase_end;
    const char* latest = NULL;
    const wchar_t* latest_label = NULL;
    size_t latest_phase_index = 0;
    size_t i;
    int phase_percent;

    if (!text || !percent || !label) {
        return FALSE;
    }

    for (i = 0; i < ARRAYSIZE(phases); ++i) {
        const char* match = NULL;
        if (find_latest_substring(text, phases[i], &match) && (!latest || match > latest)) {
            latest = match;
            latest_label = labels[i];
            latest_phase_index = i;
        }
    }

    if (!latest) {
        return FALSE;
    }

    latest += strlen(phases[latest_phase_index]);
    while (*latest == ' ' || *latest == '\t') {
        ++latest;
    }
    if (*latest < '0' || *latest > '9') {
        return FALSE;
    }
    phase_percent = atoi(latest);
    if (phase_percent < 0) {
        phase_percent = 0;
    } else if (phase_percent > 100) {
        phase_percent = 100;
    }
    *percent = starts[latest_phase_index] + ((ends[latest_phase_index] - starts[latest_phase_index]) * phase_percent) / 100;
    *label = latest_label;
    return TRUE;
}

static BOOL parse_git_transfer_rate_from_bytes(const char* text, wchar_t* rate, size_t rate_count) {
    const char* cursor;
    const char* latest = NULL;

    if (!text || !rate || rate_count == 0) {
        return FALSE;
    }
    rate[0] = L'\0';

    cursor = text;
    while ((cursor = strstr(cursor, "/s")) != NULL) {
        latest = cursor;
        cursor += 2;
    }
    if (!latest) {
        return FALSE;
    }

    {
        const char* start = latest;
        const char* end = latest + 2;
        char ascii_rate[64];
        size_t length;
        size_t i;

        while (start > text && start[-1] != '\r' && start[-1] != '\n' && start[-1] != '|' && start[-1] != ',') {
            --start;
        }
        while (*start == ' ' || *start == '\t') {
            ++start;
        }
        while (*end == ' ' || *end == '\t') {
            ++end;
        }
        length = (size_t)(end - start);
        if (length == 0 || length >= ARRAYSIZE(ascii_rate)) {
            return FALSE;
        }
        memcpy(ascii_rate, start, length);
        ascii_rate[length] = '\0';
        while (length > 0 && (ascii_rate[length - 1] == '\r' || ascii_rate[length - 1] == '\n' || ascii_rate[length - 1] == ' ' || ascii_rate[length - 1] == '\t')) {
            ascii_rate[--length] = '\0';
        }
        if (length == 0) {
            return FALSE;
        }
        for (i = 0; i < length && i + 1 < rate_count; ++i) {
            rate[i] = (wchar_t)(unsigned char)ascii_rate[i];
        }
        rate[i] = L'\0';
    }
    return rate[0] != L'\0';
}

static BOOL run_process_with_delayed_progress(HWND owner, const wchar_t* command_line, const wchar_t* title, const wchar_t* idle_text, DWORD delay_ms, BOOL clone_progress_map, wchar_t** output, DWORD* exit_code) {
    SECURITY_ATTRIBUTES security;
    PROCESS_INFORMATION process_info;
    STARTUPINFOW startup_info;
    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE local_read;
    HANDLE stdin_handle;
    HANDLE nul_input;
    BYTE chunk[65536];
    char* bytes = NULL;
    size_t size = 0;
    size_t capacity = 0;
    wchar_t* mutable_command;
    BOOL ok;
    BOOL process_done = FALSE;
    BOOL progress_shown = FALSE;
    DWORD started_tick;
    DWORD last_idle_progress_tick = 0;
    int idle_target = 8;
    int last_percent = -1;
    wchar_t last_rate[64];
    OperationProgressState progress;

    if (output) {
        *output = NULL;
    }
    if (exit_code) {
        *exit_code = 1;
    }
    last_rate[0] = L'\0';
    ZeroMemory(&progress, sizeof(progress));
    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) {
        return FALSE;
    }
    if (!DuplicateHandle(GetCurrentProcess(), read_pipe, GetCurrentProcess(), &local_read, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return FALSE;
    }
    CloseHandle(read_pipe);

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
    nul_input = NULL;
    if (!stdin_handle || stdin_handle == INVALID_HANDLE_VALUE) {
        nul_input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (nul_input != INVALID_HANDLE_VALUE) {
            stdin_handle = nul_input;
        } else {
            nul_input = NULL;
            stdin_handle = NULL;
        }
    }
    startup_info.hStdInput = stdin_handle;
    startup_info.hStdOutput = write_pipe;
    startup_info.hStdError = write_pipe;

    mutable_command = duplicate_wide(command_line);
    if (!mutable_command) {
        if (nul_input) {
            CloseHandle(nul_input);
        }
        CloseHandle(local_read);
        CloseHandle(write_pipe);
        return FALSE;
    }
    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    if (nul_input) {
        CloseHandle(nul_input);
    }
    CloseHandle(write_pipe);
    if (!ok) {
        CloseHandle(local_read);
        return FALSE;
    }

    started_tick = GetTickCount();
    while (!process_done) {
        DWORD available = 0;
        DWORD bytes_read = 0;

        while (PeekNamedPipe(local_read, NULL, 0, NULL, &available, NULL) && available > 0) {
            DWORD to_read = min((DWORD)sizeof(chunk), available);
            bytes_read = 0;
            if (!ReadFile(local_read, chunk, to_read, &bytes_read, NULL) || bytes_read == 0) {
                break;
            }
            if (!append_process_output_bytes(&bytes, &size, &capacity, chunk, bytes_read)) {
                TerminateProcess(process_info.hProcess, 1);
                process_done = TRUE;
                break;
            }
            if (progress_shown && bytes) {
                int percent;
                const wchar_t* label;
                wchar_t rate[64];
                if (parse_git_transfer_progress_from_bytes(bytes, &percent, &label, clone_progress_map) && (percent != last_percent || last_idle_progress_tick == 0)) {
                    last_percent = percent;
                    update_operation_progress(&progress, label, percent);
                    last_idle_progress_tick = GetTickCount();
                }
                if (parse_git_transfer_rate_from_bytes(bytes, rate, ARRAYSIZE(rate)) && wcscmp(rate, last_rate) != 0) {
                    StringCchCopyW(last_rate, ARRAYSIZE(last_rate), rate);
                    update_operation_transfer_rate(&progress, last_rate);
                }
            }
        }

        if (!progress_shown && GetTickCount() - started_tick >= delay_ms) {
            int percent;
            const wchar_t* label;
            progress_shown = TRUE;
            if (bytes && parse_git_transfer_progress_from_bytes(bytes, &percent, &label, clone_progress_map)) {
                last_percent = percent;
                show_operation_progress(&progress, owner, title, label, percent);
            } else {
                show_operation_progress(&progress, owner, title, idle_text, idle_target);
            }
            if (bytes && parse_git_transfer_rate_from_bytes(bytes, last_rate, ARRAYSIZE(last_rate))) {
                update_operation_transfer_rate(&progress, last_rate);
            }
            last_idle_progress_tick = GetTickCount();
        } else if (progress_shown && last_percent < 0 && GetTickCount() - last_idle_progress_tick >= 300) {
            idle_target += 3;
            if (idle_target > 92) {
                idle_target = 92;
            }
            update_operation_progress(&progress, idle_text, idle_target);
            last_idle_progress_tick = GetTickCount();
        }

        if (WaitForSingleObject(process_info.hProcess, 20) != WAIT_TIMEOUT) {
            process_done = TRUE;
        }
        pump_ui_messages();
    }

    for (;;) {
        DWORD available = 0;
        DWORD bytes_read = 0;
        if (!PeekNamedPipe(local_read, NULL, 0, NULL, &available, NULL) || available == 0) {
            break;
        }
        if (!ReadFile(local_read, chunk, min((DWORD)sizeof(chunk), available), &bytes_read, NULL) || bytes_read == 0) {
            break;
        }
        if (!append_process_output_bytes(&bytes, &size, &capacity, chunk, bytes_read)) {
            break;
        }
    }

    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }
    close_operation_progress(&progress);
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    CloseHandle(local_read);

    if (!bytes) {
        bytes = (char*)calloc(1, 1);
        if (!bytes) {
            return FALSE;
        }
    }
    if (output) {
        wchar_t* converted = NULL;
        if (!utf8_to_wide_alloc(bytes, &converted)) {
            free(bytes);
            return FALSE;
        }
        *output = converted;
    }
    free(bytes);
    return TRUE;
}

static BOOL run_git_push_advanced(HWND owner, const wchar_t* repo_path) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];
    wchar_t* output = NULL;
    DWORD exit_code;
    BOOL ok;

    if (!repo_path || !repo_path[0]) {
        return FALSE;
    }
    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git)) || !quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s push --progress", quoted_git, quoted_repo))) {
        return FALSE;
    }

    ok = run_process_with_delayed_progress(owner, command, L"Push", L"Pushing...", PUSH_PROGRESS_DELAY_MS, FALSE, &output, &exit_code);
    if (!ok || exit_code != 0) {
        show_error_message(owner, L"Push", output && output[0] ? output : L"Git push failed.");
        free(output);
        return FALSE;
    }
    free(output);
    return TRUE;
}

static BOOL run_git_clone_advanced(HWND owner, const wchar_t* url, const wchar_t* target, wchar_t** output, DWORD* exit_code) {
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_target[MAX_PATH * 2];
    wchar_t command[8192];

    if (output) {
        *output = NULL;
    }
    if (exit_code) {
        *exit_code = 1;
    }
    if (!url || !url[0] || !target || !target[0]) {
        return FALSE;
    }
    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git)) || !quote_argument(target, quoted_target, ARRAYSIZE(quoted_target))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s clone --progress \"%s\" %s", quoted_git, url, quoted_target))) {
        return FALSE;
    }
    return run_process_with_delayed_progress(owner, command, L"Clone", L"Cloning...", CLONE_PROGRESS_DELAY_MS, TRUE, output, exit_code);
}

static void trim_git_output_line(wchar_t* text) {
    wchar_t* start;
    wchar_t* end;

    if (!text) {
        return;
    }

    start = text;
    while (*start == L'\r' || *start == L'\n' || *start == L' ' || *start == L'\t') {
        ++start;
    }
    if (start != text) {
        MoveMemory(text, start, (wcslen(start) + 1) * sizeof(wchar_t));
    }

    end = text + wcslen(text);
    while (end > text && (end[-1] == L'\r' || end[-1] == L'\n' || end[-1] == L' ' || end[-1] == L'\t')) {
        --end;
    }
    *end = L'\0';
}

static BOOL launch_tortoisegit_diff_window(const wchar_t* repo_path, const wchar_t* pathspec) {
    wchar_t resolved_path[2048];
    wchar_t absolute_path[4096];
    wchar_t tortoise_proc[MAX_PATH];
    wchar_t cmdline[9000];
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t* mutable_command;
    BOOL ok;

    if (!repo_path || !repo_path[0] || !pathspec || !pathspec[0]) {
        return FALSE;
    }

    StringCchCopyW(resolved_path, ARRAYSIZE(resolved_path), pathspec);
    normalize_commit_pathspec(resolved_path, ARRAYSIZE(resolved_path));
    if (!PathCombineW(absolute_path, repo_path, resolved_path)) {
        StringCchCopyW(absolute_path, ARRAYSIZE(absolute_path), resolved_path);
    }

    if (!find_tortoisegit_proc_path(tortoise_proc, ARRAYSIZE(tortoise_proc))) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        cmdline,
        ARRAYSIZE(cmdline),
        L"\"%s\" /command:diff /path:\"%s\" /notempfile /closeonend:0",
        tortoise_proc,
        absolute_path))) {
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

static BOOL launch_tortoisegitmerge_patch(HWND owner, const wchar_t* repo_path, const wchar_t* patch_file) {
    wchar_t merge_proc[MAX_PATH];
    wchar_t cmdline[9000];
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t* mutable_command;
    BOOL ok;
    (void)owner;

    if (!repo_path || !repo_path[0] || !patch_file || !patch_file[0]) {
        return FALSE;
    }

    if (!find_tortoisegit_merge_path(merge_proc, ARRAYSIZE(merge_proc))) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        cmdline,
        ARRAYSIZE(cmdline),
        L"\"%s\" /diff:\"%s\" /patchpath:\"%s\" /readonly",
        merge_proc,
        patch_file,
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

static BOOL launch_tortoisegitmerge_files(
    HWND owner,
    const wchar_t* base_file,
    const wchar_t* base_name,
    const wchar_t* mine_file,
    const wchar_t* mine_name) {
    wchar_t merge_proc[MAX_PATH];
    wchar_t cmdline[16000];
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t* mutable_command;
    BOOL ok;
    (void)owner;

    if (!base_file || !base_file[0] || !mine_file || !mine_file[0]) {
        return FALSE;
    }

    if (!find_tortoisegit_merge_path(merge_proc, ARRAYSIZE(merge_proc))) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        cmdline,
        ARRAYSIZE(cmdline),
        L"\"%s\" /base:\"%s\" /basename:\"%s\" /mine:\"%s\" /minename:\"%s\" /readonly",
        merge_proc,
        base_file,
        base_name ? base_name : L"Base",
        mine_file,
        mine_name ? mine_name : L"Working Tree"))) {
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

/* TortoiseGitMerge cannot render pictures, so image pairs go to TortoiseGitIDiff. */
static BOOL launch_tortoisegiti_diff_files(
    HWND owner,
    const wchar_t* left_file,
    const wchar_t* left_name,
    const wchar_t* right_file,
    const wchar_t* right_name) {
    wchar_t idiff_proc[MAX_PATH];
    wchar_t cmdline[16000];
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t* mutable_command;
    BOOL ok;
    (void)owner;

    if (!left_file || !left_file[0] || !right_file || !right_file[0]) {
        return FALSE;
    }

    if (!find_tortoisegiti_diff_path(idiff_proc, ARRAYSIZE(idiff_proc))) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        cmdline,
        ARRAYSIZE(cmdline),
        L"\"%s\" /left:\"%s\" /lefttitle:\"%s\" /right:\"%s\" /righttitle:\"%s\"",
        idiff_proc,
        left_file,
        left_name ? left_name : L"Base",
        right_file,
        right_name ? right_name : L"Working Tree"))) {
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

    /* Pictures open in TortoiseGitIDiff; text and binary files keep TortoiseGitMerge. */
    if (is_image_file_path(resolved_path)
        && launch_tortoisegiti_diff_files(owner, base_file, base_name, mine_file, mine_name)) {
        return TRUE;
    }

    if (!launch_tortoisegitmerge_files(owner, base_file, base_name, mine_file, mine_name)) {
        DeleteFileW(base_file);
        if (mine_is_temp) {
            DeleteFileW(missing_mine_file);
        }
        return FALSE;
    }

    return TRUE;
}

static void commit_list_clear_selection(CommitWindowState* state) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < (int)state->row_count; ++i) {
        state->rows[i].selected = FALSE;
    }
}

static void commit_list_select_range(CommitWindowState* state, int a, int b) {
    int i;
    int lo;
    int hi;
    if (!state) {
        return;
    }
    if (a > b) {
        lo = b;
        hi = a;
    } else {
        lo = a;
        hi = b;
    }
    if (lo < 0) {
        lo = 0;
    }
    if (hi >= (int)state->row_count) {
        hi = (int)state->row_count - 1;
    }
    commit_list_clear_selection(state);
    for (i = lo; i <= hi; ++i) {
        state->rows[i].selected = TRUE;
    }
}

static void commit_list_toggle_selected(CommitWindowState* state, int index) {
    CommitListRow* row = commit_list_row_at(state, index);
    if (row) {
        row->selected = !row->selected;
    }
}

static void update_commit_counts_from_state(CommitWindowState* state) {
    int i;
    int selected = 0;

    if (!state || !state->counts) {
        return;
    }

    for (i = 0; i < (int)state->row_count; ++i) {
        if (commit_item_path_param(state, i) && commit_list_get_check(state, i)) {
            ++selected;
        }
    }

    update_commit_counts(state->counts, selected, state->modified_count, state->unversioned_count);
}

static BOOL is_commit_message_word_char(wchar_t ch) {
    return iswalnum((wint_t)ch) || ch == L'_';
}

static BOOL commit_message_delete_range(HWND hwnd, int start, int end) {
    int length;
    wchar_t* text;
    wchar_t* updated;

    if (!hwnd || start < 0 || end < start) {
        return FALSE;
    }

    length = GetWindowTextLengthW(hwnd);
    if (start > length) {
        start = length;
    }
    if (end > length) {
        end = length;
    }
    if (start == end) {
        SendMessageW(hwnd, EM_SETSEL, start, start);
        return TRUE;
    }

    text = (wchar_t*)calloc((size_t)length + 1, sizeof(wchar_t));
    updated = (wchar_t*)calloc((size_t)(length - (end - start)) + 1, sizeof(wchar_t));
    if (!text || !updated) {
        free(text);
        free(updated);
        return FALSE;
    }

    GetWindowTextW(hwnd, text, length + 1);
    if (start > 0) {
        memcpy(updated, text, (size_t)start * sizeof(wchar_t));
    }
    if (end < length) {
        memcpy(updated + start, text + end, (size_t)(length - end + 1) * sizeof(wchar_t));
    } else {
        updated[start] = L'\0';
    }

    SetWindowTextW(hwnd, updated);
    SendMessageW(hwnd, EM_SETSEL, start, start);

    free(text);
    free(updated);
    return TRUE;
}

static void commit_message_request_char_suppression(HWND hwnd) {
    SetPropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP, (HANDLE)1);
}

static BOOL commit_message_consume_suppressed_char(HWND hwnd, WPARAM w_param) {
    UINT_PTR suppressed = (UINT_PTR)GetPropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
    if (suppressed != 0 && (w_param == 0x7f || (w_param < 0x20 && w_param != L'\r' && w_param != L'\n' && w_param != L'\t'))) {
        RemovePropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
        return TRUE;
    }
    if (suppressed != 0) {
        RemovePropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
    }
    return FALSE;
}

static BOOL commit_text_edit_handle_control_key(HWND hwnd, WPARAM w_param) {
    BOOL ctrl_down = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

    if (ctrl_down && (w_param == 'A' || w_param == 'a')) {
        commit_message_request_char_suppression(hwnd);
        SendMessageW(hwnd, EM_SETSEL, 0, -1);
        return TRUE;
    }

    if (ctrl_down && w_param == VK_DELETE) {
        DWORD start = 0;
        DWORD end = 0;
        int length;
        wchar_t* text;

        SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
        if (end > start) {
            commit_message_request_char_suppression(hwnd);
            commit_message_delete_range(hwnd, (int)start, (int)end);
            return TRUE;
        }

        length = GetWindowTextLengthW(hwnd);
        if (length <= 0 || (int)start >= length) {
            commit_message_request_char_suppression(hwnd);
            return TRUE;
        }

        text = (wchar_t*)calloc((size_t)length + 1, sizeof(wchar_t));
        if (!text) {
            return TRUE;
        }

        GetWindowTextW(hwnd, text, length + 1);
        end = start;

        if (is_commit_message_word_char(text[end])) {
            while ((int)end < length && is_commit_message_word_char(text[end])) {
                ++end;
            }
        } else {
            while ((int)end < length && !is_commit_message_word_char(text[end])) {
                ++end;
            }
        }

        commit_message_request_char_suppression(hwnd);
        commit_message_delete_range(hwnd, (int)start, (int)end);
        free(text);
        return TRUE;
    }

    if (ctrl_down && w_param == VK_BACK) {
        DWORD start = 0;
        DWORD end = 0;
        int length;
        wchar_t* text;
        int scan;
        int delete_from;

        SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
        if (end > start) {
            commit_message_request_char_suppression(hwnd);
            commit_message_delete_range(hwnd, (int)start, (int)end);
            return TRUE;
        }

        length = GetWindowTextLengthW(hwnd);
        if (length <= 0 || start == 0) {
            commit_message_request_char_suppression(hwnd);
            return TRUE;
        }

        text = (wchar_t*)calloc((size_t)length + 1, sizeof(wchar_t));
        if (!text) {
            return TRUE;
        }

        GetWindowTextW(hwnd, text, length + 1);
        scan = (int)start - 1;
        while (scan >= 0 && (text[scan] == L'\r' || text[scan] == L'\n')) {
            --scan;
        }

        if (scan >= 0 && is_commit_message_word_char(text[scan])) {
            while (scan >= 0 && is_commit_message_word_char(text[scan])) {
                --scan;
            }
        } else {
            while (scan >= 0 &&
                   !is_commit_message_word_char(text[scan]) &&
                   text[scan] != L'\r' &&
                   text[scan] != L'\n') {
                --scan;
            }
            while (scan >= 0 && is_commit_message_word_char(text[scan])) {
                --scan;
            }
        }

        delete_from = scan + 1;
        while (delete_from < (int)start && (text[delete_from] == L'\r' || text[delete_from] == L'\n')) {
            ++delete_from;
        }

        commit_message_request_char_suppression(hwnd);
        commit_message_delete_range(hwnd, delete_from, (int)start);
        free(text);
        return TRUE;
    }

    return FALSE;
}

static LRESULT CALLBACK commit_message_edit_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitWindowState* state;

    if (message == WM_CHAR && commit_message_consume_suppressed_char(hwnd, w_param)) {
        return 0;
    }

    if (message == WM_KEYDOWN) {
        if (commit_text_edit_handle_control_key(hwnd, w_param)) {
            return 0;
        }

        state = (CommitWindowState*)GetPropW(hwnd, L"gitPrimeCommitState");
        if (state && w_param == VK_RETURN) {
            HWND submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
            if (submit && IsWindowEnabled(submit)) {
                queue_commit_execution(state);
            } else {
                queue_cancel_execution(state);
            }
            return 0;
        }
        if (state && w_param == VK_ESCAPE) {
            DestroyWindow(state->hwnd);
            return 0;
        }
        if (state && w_param == VK_F5) {
            state->refresh_flash_pending = TRUE;
            refresh_commit_status(state);
            return 0;
        }
    }

    if (g_commit_message_edit_prev_proc) {
        return CallWindowProcW(g_commit_message_edit_prev_proc, hwnd, message, w_param, l_param);
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL test_assert_true(BOOL condition, const wchar_t* message) {
    if (!condition) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), message ? message : L"Test failure.");
        return FALSE;
    }
    return TRUE;
}

static void write_test_message_to_stdout(const wchar_t* message) {
    HANDLE handle;
    char buffer[4096];
    int length;
    DWORD written;

    if (!message || !message[0]) {
        return;
    }
    handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!handle || handle == INVALID_HANDLE_VALUE) {
        return;
    }
    length = WideCharToMultiByte(CP_UTF8, 0, message, -1, buffer, (int)sizeof(buffer) - 1, NULL, NULL);
    if (length <= 1) {
        return;
    }
    buffer[length - 1] = '\n';
    WriteFile(handle, buffer, (DWORD)length, &written, NULL);
}

static int report_test_failure(void) {
    if (g_test_failure_message[0]) {
        OutputDebugStringW(g_test_failure_message);
        OutputDebugStringW(L"\r\n");
        write_test_message_to_stdout(g_test_failure_message);
    }
    return 1;
}

static BOOL test_commit_message_ctrl_backspace_char_variant(WPARAM follow_up_char) {
    HWND hwnd;
    WNDPROC original_proc;
    BYTE keyboard_state[256];
    BYTE clear_keyboard_state[256];
    wchar_t text[64];
    DWORD start = 0;
    DWORD end = 0;
    BOOL ok = FALSE;

    hwnd = CreateWindowExW(0, WC_EDITW, L"", ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL,
                           0, 0, 0, 0, NULL, NULL, g_instance, NULL);
    if (!test_assert_true(hwnd != NULL, L"Unable to create test edit control.")) {
        return FALSE;
    }

    original_proc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)commit_message_edit_proc);
    g_commit_message_edit_prev_proc = original_proc;

    ZeroMemory(keyboard_state, sizeof(keyboard_state));
    ZeroMemory(clear_keyboard_state, sizeof(clear_keyboard_state));
    keyboard_state[VK_CONTROL] = 0x80;

    if (!test_assert_true(SetWindowTextW(hwnd, L"Alpha Beta") != 0, L"Unable to seed test text.")) {
        goto cleanup;
    }

    SendMessageW(hwnd, EM_SETSEL, 10, 10);
    if (!test_assert_true(SetKeyboardState(keyboard_state) != 0, L"Unable to set keyboard state for test.")) {
        goto cleanup;
    }

    SendMessageW(hwnd, WM_KEYDOWN, VK_BACK, 0);
    SendMessageW(hwnd, WM_CHAR, follow_up_char, 0);
    SetKeyboardState(clear_keyboard_state);

    GetWindowTextW(hwnd, text, ARRAYSIZE(text));
    SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    if (!test_assert_true(wcscmp(text, L"Alpha ") == 0, L"Ctrl+Backspace regression: unexpected text after deletion.")) {
        goto cleanup;
    }
    if (!test_assert_true(start == 6 && end == 6, L"Ctrl+Backspace regression: caret was not restored to the expected position.")) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    RemovePropW(hwnd, COMMIT_MESSAGE_SUPPRESS_NEXT_CTRL_CHAR_PROP);
    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)original_proc);
    DestroyWindow(hwnd);
    return ok;
}

static BOOL test_commit_message_ctrl_backspace_repro_and_fix(void) {
    return test_commit_message_ctrl_backspace_char_variant(0x17)
        && test_commit_message_ctrl_backspace_char_variant(L'\b')
        && test_commit_message_ctrl_backspace_char_variant(0x7f);
}

typedef struct {
    HWND button;
    int command_count;
    int last_notify_code;
} CommitToggleButtonTestState;

static LRESULT CALLBACK whole_project_button_test_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitToggleButtonTestState* state = (CommitToggleButtonTestState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_COMMAND:
        if (state) {
            state->command_count += 1;
            state->last_notify_code = HIWORD(w_param);
        }
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL test_commit_toggle_button_click_notifications(void) {
    WNDCLASSW wc;
    HWND hwnd;
    CommitToggleButtonTestState state;
    HWND button;

    ZeroMemory(&state, sizeof(state));
    register_commit_toggle_button_class();

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = whole_project_button_test_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeWholeProjectButtonTest";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, wc.lpszClassName, L"gitPrime Whole Project Test", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 320, 200, NULL, NULL, g_instance, &state);
    if (!hwnd) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: failed to create host window.");
        return FALSE;
    }

    button = CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"Whole Project", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 10, 140, 28, hwnd, (HMENU)IDC_COMMIT_SHOW_PROJECT_ON, g_instance, NULL);
    if (!button) {
        DestroyWindow(hwnd);
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: failed to create button.");
        return FALSE;
    }

    state.button = button;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SendMessageW(button, BM_SETCHECK, BST_UNCHECKED, 0);
    SendMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 10));

    if (SendMessageW(button, BM_GETCHECK, 0, 0) != BST_CHECKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: mouse down did not toggle the check state on.");
        DestroyWindow(hwnd);
        return FALSE;
    }
    SendMessageW(button, WM_LBUTTONUP, 0, MAKELPARAM(300, 300));
    if (SendMessageW(button, BM_GETCHECK, 0, 0) != BST_CHECKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: mouse up outside changed the toggle state.");
        DestroyWindow(hwnd);
        return FALSE;
    }
    SendMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 10));

    if (SendMessageW(button, BM_GETCHECK, 0, 0) != BST_UNCHECKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: second mouse down did not toggle the check state off.");
        DestroyWindow(hwnd);
        return FALSE;
    }

    if (state.command_count < 2 || state.last_notify_code != BN_CLICKED) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle test: toggle did not notify the parent.");
        DestroyWindow(hwnd);
        return FALSE;
    }

    DestroyWindow(hwnd);
    return TRUE;
}

static int color_brightness(COLORREF color) {
    return (int)GetRValue(color) + (int)GetGValue(color) + (int)GetBValue(color);
}

static COLORREF sample_commit_toggle_pixel(HWND button, BOOL checked, int x, int y) {
    HDC screen_dc;
    HDC mem_dc;
    HBITMAP bitmap;
    HGDIOBJ old_bitmap;
    RECT rc;
    COLORREF color;

    GetClientRect(button, &rc);
    if (x < 0 || y < 0 || x >= rc.right || y >= rc.bottom) {
        return CLR_INVALID;
    }

    screen_dc = GetDC(NULL);
    if (!screen_dc) {
        return CLR_INVALID;
    }
    mem_dc = CreateCompatibleDC(screen_dc);
    bitmap = mem_dc ? CreateCompatibleBitmap(screen_dc, rc.right, rc.bottom) : NULL;
    ReleaseDC(NULL, screen_dc);
    if (!mem_dc || !bitmap) {
        if (bitmap) {
            DeleteObject(bitmap);
        }
        if (mem_dc) {
            DeleteDC(mem_dc);
        }
        return CLR_INVALID;
    }

    old_bitmap = SelectObject(mem_dc, bitmap);
    SendMessageW(button, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    draw_commit_toggle_button(button, mem_dc);
    color = GetPixel(mem_dc, x, y);
    SelectObject(mem_dc, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(mem_dc);
    return color;
}

static BOOL test_commit_toggle_on_state_brightness(void) {
    typedef struct {
        int control_id;
        const wchar_t* label;
    } ToggleBrightnessCase;
    static const ToggleBrightnessCase cases[] = {
        { IDC_COMMIT_NEW_BRANCH_ON, L"New Branch" },
        { IDC_COMMIT_AMEND_ON, L"Amend Last" },
        { IDC_COMMIT_SHOW_PROJECT_ON, L"Whole Project" }
    };
    wchar_t report[512];
    WNDCLASSW wc;
    HWND host = NULL;
    BOOL ok = FALSE;
    size_t i;

    register_commit_toggle_button_class();

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitToggleBrightnessTest";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: failed to register host class.");
        return FALSE;
    }

    host = CreateWindowExW(0, wc.lpszClassName, L"gitPrime Commit Toggle Brightness Test", WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT, 320, 200, NULL, NULL, g_instance, NULL);
    if (!host) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: failed to create host window.");
        return FALSE;
    }

    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        HWND button;
        RECT rc;
        COLORREF off_fill;
        COLORREF off_border;
        COLORREF on_fill;
        COLORREF on_border;
        COLORREF hover_fill;
        COLORREF focused_fill;
        COLORREF focused_off_fill;
        BOOL focus_applied;
        int fill_delta;
        int border_delta;
        int sample_y;

        button = CreateWindowExW(0, L"gitPrimeCommitToggleButton", cases[i].label, WS_CHILD | WS_TABSTOP,
                                 0, 0, 120, 28, host, (HMENU)(INT_PTR)cases[i].control_id, g_instance, NULL);
        if (!button) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: failed to create toggle button.");
            goto cleanup;
        }

        GetClientRect(button, &rc);
        sample_y = rc.bottom / 2;
        off_fill = sample_commit_toggle_pixel(button, BST_UNCHECKED, 4, sample_y);
        off_border = sample_commit_toggle_pixel(button, BST_UNCHECKED, 1, sample_y);
        on_fill = sample_commit_toggle_pixel(button, BST_CHECKED, 4, sample_y);
        on_border = sample_commit_toggle_pixel(button, BST_CHECKED, 1, sample_y);
        SetPropW(button, L"gitPrimeNightHover", (HANDLE)1);
        hover_fill = sample_commit_toggle_pixel(button, BST_CHECKED, 4, sample_y);
        RemovePropW(button, L"gitPrimeNightHover");
        SetFocus(button);
        focus_applied = (GetFocus() == button);
        focused_off_fill = sample_commit_toggle_pixel(button, BST_UNCHECKED, 4, sample_y);
        focused_fill = sample_commit_toggle_pixel(button, BST_CHECKED, 4, sample_y);
        DestroyWindow(button);

        if (off_fill == CLR_INVALID || off_border == CLR_INVALID || on_fill == CLR_INVALID || on_border == CLR_INVALID
            || hover_fill == CLR_INVALID || focused_fill == CLR_INVALID || focused_off_fill == CLR_INVALID) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: unable to sample rendered button pixels.");
            goto cleanup;
        }

        fill_delta = color_brightness(on_fill) - color_brightness(off_fill);
        border_delta = color_brightness(on_border) - color_brightness(off_border);

        StringCchPrintfW(report, ARRAYSIZE(report),
                         L"Toggle render: %s off fill %u/%u/%u border %u/%u/%u -> on fill %u/%u/%u border %u/%u/%u (fill +%d, border +%d) hover-on fill %u/%u/%u focus-on fill %u/%u/%u focus-off fill %u/%u/%u focus applied %d\n",
                         cases[i].label,
                         (unsigned)GetRValue(off_fill), (unsigned)GetGValue(off_fill), (unsigned)GetBValue(off_fill),
                         (unsigned)GetRValue(off_border), (unsigned)GetGValue(off_border), (unsigned)GetBValue(off_border),
                         (unsigned)GetRValue(on_fill), (unsigned)GetGValue(on_fill), (unsigned)GetBValue(on_fill),
                         (unsigned)GetRValue(on_border), (unsigned)GetGValue(on_border), (unsigned)GetBValue(on_border),
                         fill_delta, border_delta,
                         (unsigned)GetRValue(hover_fill), (unsigned)GetGValue(hover_fill), (unsigned)GetBValue(hover_fill),
                         (unsigned)GetRValue(focused_fill), (unsigned)GetGValue(focused_fill), (unsigned)GetBValue(focused_fill),
                         (unsigned)GetRValue(focused_off_fill), (unsigned)GetGValue(focused_off_fill), (unsigned)GetBValue(focused_off_fill),
                         focus_applied ? 1 : 0);
        write_test_message_to_stdout(report);

        if (!focus_applied) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: unable to give the test toggle keyboard focus.");
            goto cleanup;
        }
        if (focused_off_fill != off_fill) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: a focused, toggled-off toggle kept a brighter fill than its idle tone.");
            goto cleanup;
        }

        if (fill_delta < 48) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: toggled-on fill is not clearly brighter than the toggled-off fill.");
            goto cleanup;
        }
        if (border_delta < 200) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: toggled-on outline is not clearly brighter than the toggled-off outline.");
            goto cleanup;
        }
        if (hover_fill != on_fill) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: hovering a toggled-on toggle dulled its fill.");
            goto cleanup;
        }
        if (focused_fill != on_fill) {
            StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Commit toggle brightness test: focusing a toggled-on toggle dulled its fill.");
            goto cleanup;
        }
    }

    ok = TRUE;

cleanup:
    DestroyWindow(host);
    return ok;
}

static BOOL test_log_message_text_tone(void) {
    LogWindowState state;
    CommitEntry tip;
    CommitEntry other;
    int tip_brightness;
    int other_brightness;
    int previous_brightness;

    ZeroMemory(&state, sizeof(state));
    ZeroMemory(&tip, sizeof(tip));
    ZeroMemory(&other, sizeof(other));
    StringCchCopyW(state.current_branch, ARRAYSIZE(state.current_branch), L"main");
    StringCchCopyW(tip.refs, ARRAYSIZE(tip.refs), L"HEAD -> main, origin/main");
    StringCchCopyW(other.refs, ARRAYSIZE(other.refs), L"origin/feature");

    if (log_entry_message_color(&state, &tip) != g_commit_tip_subject_color) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: current-branch tip lost its bright message tone.");
        return FALSE;
    }
    if (log_entry_message_color(&state, &other) != g_log_message_text_color) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: non-tip message did not use the dimmed tone.");
        return FALSE;
    }

    tip_brightness = color_brightness(g_commit_tip_subject_color);
    other_brightness = color_brightness(g_log_message_text_color);
    previous_brightness = color_brightness(NIGHT_PRIMARY);
    if (other_brightness >= previous_brightness) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: message tone was not dimmed below the previous primary tone.");
        return FALSE;
    }
    if (other_brightness >= tip_brightness) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log message tone test: message tone is not dimmer than the brightened current-branch tip.");
        return FALSE;
    }

    {
        wchar_t report[256];
        StringCchPrintfW(report, ARRAYSIZE(report),
                         L"Log message tone: tip %u/%u/%u, other %u/%u/%u (previous %u/%u/%u)\n",
                         (unsigned)GetRValue(g_commit_tip_subject_color), (unsigned)GetGValue(g_commit_tip_subject_color), (unsigned)GetBValue(g_commit_tip_subject_color),
                         (unsigned)GetRValue(g_log_message_text_color), (unsigned)GetGValue(g_log_message_text_color), (unsigned)GetBValue(g_log_message_text_color),
                         (unsigned)GetRValue(NIGHT_PRIMARY), (unsigned)GetGValue(NIGHT_PRIMARY), (unsigned)GetBValue(NIGHT_PRIMARY));
        write_test_message_to_stdout(report);
    }
    return TRUE;
}

static BOOL test_log_date_field(void) {
    wchar_t formatted[32];

    format_log_date_day_month_year(L"2026-09-17", formatted, ARRAYSIZE(formatted));
    if (wcscmp(formatted, L"17-09-2026") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log date test: date was not formatted as day-month-year.");
        return FALSE;
    }
    if (color_brightness(g_log_date_day_text_color) <= color_brightness(g_commit_tertiary_text_color)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log date test: the day number is not brighter than the rest of the date.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_log_time_field(void) {
    wchar_t formatted[32];

    format_log_time_ampm(L"2026-09-17T15:04:05+08:00", formatted, ARRAYSIZE(formatted));
    if (wcscmp(formatted, L"3:04 PM") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: afternoon time was not formatted as hour:minute PM.");
        return FALSE;
    }
    format_log_time_ampm(L"2026-09-17T00:05:00+08:00", formatted, ARRAYSIZE(formatted));
    if (wcscmp(formatted, L"12:05 AM") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: midnight hour was not formatted as 12 AM.");
        return FALSE;
    }
    if (log_metadata_highlight_color(FALSE) != g_log_date_day_text_color) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: the hour and AM/PM tone no longer matches the date day-number accent.");
        return FALSE;
    }
    if (color_brightness(log_metadata_highlight_color(FALSE)) <= color_brightness(log_metadata_text_color(g_commit_tertiary_text_color, FALSE))) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log time test: the hour and AM/PM tone is not brighter than the dimmed minutes.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_commit_placeholder_name_split(void) {
    CommitListRow row;

    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"Loading...");
    if (!commit_row_is_placeholder(&row)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a Loading row is not recognised as a placeholder.");
        return FALSE;
    }
    if (commit_row_name_stem_chars(&row, row.text[0]) != (int)wcslen(L"Loading...")) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the trailing dot of a Loading row is still split off as a file extension.");
        return FALSE;
    }

    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"Loading working tree...");
    if (!commit_row_is_placeholder(&row) || commit_row_name_stem_chars(&row, row.text[0]) != (int)wcslen(row.text[0])) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the loading working tree row is still split as a file name.");
        return FALSE;
    }

    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"No file changes.");
    if (!commit_row_is_placeholder(&row) || commit_row_name_stem_chars(&row, row.text[0]) != (int)wcslen(row.text[0])) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the no file changes row is still split as a file name.");
        return FALSE;
    }

    /* Real file rows keep their two-tone stem and extension. */
    ZeroMemory(&row, sizeof(row));
    StringCchCopyW(row.text[0], ARRAYSIZE(row.text[0]), L"src/main.c");
    row.l_param = (LPARAM)L"src/main.c";
    if (commit_row_is_placeholder(&row)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a real file row is treated as a placeholder.");
        return FALSE;
    }
    if (commit_row_name_stem_chars(&row, L"main.c") != 4) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: the file extension split for real rows changed.");
        return FALSE;
    }
    /* A dot with nothing after it is punctuation, not an extension. */
    if (commit_row_name_stem_chars(&row, L"notes.") != (int)wcslen(L"notes.")) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a trailing dot is still split off as a file extension.");
        return FALSE;
    }
    if (commit_row_name_stem_chars(&row, L".gitignore") != (int)wcslen(L".gitignore")) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Placeholder row test: a leading dot is treated as a file extension.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_log_selected_row_metadata_brightness(void) {
    struct {
        const wchar_t* field;
        COLORREF base;
    } cases[] = {
        { L"time", g_commit_tertiary_text_color },
        { L"time hour and AM/PM", g_log_date_day_text_color },
        { L"date", g_commit_tertiary_text_color },
        { L"date day number", g_log_date_day_text_color },
        { L"author", g_commit_tertiary_text_color }
    };
    int normal_brightness;
    int selected_brightness;
    int surface_brightness = color_brightness(g_commit_row_selected_color);
    size_t i;

    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        COLORREF normal = log_metadata_text_color(cases[i].base, FALSE);
        COLORREF selected = log_metadata_text_color(cases[i].base, TRUE);

        if (normal != cases[i].base) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Log selected row test: the unselected %s tone no longer matches its base colour.", cases[i].field);
            return FALSE;
        }
        normal_brightness = color_brightness(normal);
        selected_brightness = color_brightness(selected);
        if (selected_brightness != normal_brightness * LOG_SELECTED_ROW_METADATA_PERCENT / 100) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Log selected row test: the selected %s tone is not %d%% of its normal brightness.", cases[i].field, LOG_SELECTED_ROW_METADATA_PERCENT);
            return FALSE;
        }
        if (selected_brightness <= surface_brightness) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Log selected row test: the selected %s tone does not stand out from the selected row surface.", cases[i].field);
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL test_dark_surface_hierarchy(void) {
    int window_brightness = color_brightness(g_commit_background_color);

    if (color_brightness(g_commit_panel_color) >= window_brightness
        || color_brightness(g_commit_header_bg_color) >= window_brightness
        || color_brightness(g_commit_filter_idle_color) >= window_brightness
        || color_brightness(g_commit_button_submit_normal_color) >= window_brightness
        || color_brightness(g_commit_button_toggle_normal_color) >= window_brightness
        || color_brightness(g_commit_button_default_normal_color) >= window_brightness) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Dark surface hierarchy test: a box or control background is not darker than the page background.");
        return FALSE;
    }
    if (color_brightness(g_commit_row_selected_color) <= color_brightness(g_commit_panel_color)) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Dark surface hierarchy test: selected rows no longer stand out from the dark panel background.");
        return FALSE;
    }
    return TRUE;
}

static BOOL test_repo_window_titles(void) {
    struct {
        const wchar_t* repo_root;
        const wchar_t* page;
        const wchar_t* expected;
    } cases[] = {
        { L"C:\\Luke\\Src\\OC", L"Log", L"OC - Log" },
        { L"C:\\Luke\\Src\\OC", L"Commit", L"OC - Commit" },
        { L"C:\\Luke\\Src\\OC\\", L"Log", L"OC - Log" },
        { L"C:\\Luke\\Src\\OC\\Nested", L"Log", L"Nested - Log" }
    };
    wchar_t title[MAX_PATH + 32];
    size_t i;

    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        title[0] = L'\0';
        build_repo_window_title(cases[i].repo_root, cases[i].page, title, ARRAYSIZE(title));
        if (wcscmp(title, cases[i].expected) != 0) {
            StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                             L"Window title test: expected '%s' for '%s' but got '%s'.",
                             cases[i].expected, cases[i].repo_root, title);
            return FALSE;
        }
    }
    return TRUE;
}

static LRESULT CALLBACK creation_title_test_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    if (message == WM_NCCREATE) {
        return apply_creation_window_title(hwnd, l_param);
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL test_window_caption_from_creation(void) {
    WNDCLASSW wc;
    HWND hwnd;
    wchar_t title[MAX_PATH + 32];
    wchar_t actual[256];
    wchar_t report[512];

    title[0] = L'\0';
    build_repo_window_title(L"C:\\Luke\\Src\\OC", L"Log", title, ARRAYSIZE(title));

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = creation_title_test_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCreationTitleTest";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Window caption test: failed to register the test class.");
        return FALSE;
    }

    hwnd = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 300, 200, NULL, NULL, g_instance, NULL);
    if (!hwnd) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Window caption test: failed to create the test window.");
        return FALSE;
    }

    actual[0] = L'\0';
    GetWindowTextW(hwnd, actual, ARRAYSIZE(actual));
    DestroyWindow(hwnd);

    if (wcscmp(actual, title) != 0) {
        StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message),
                         L"Window caption test: requested '%s' but the frame reported '%s'.", title, actual);
        return FALSE;
    }

    StringCchPrintfW(report, ARRAYSIZE(report), L"Window caption: frame reports '%s'\n", actual);
    write_test_message_to_stdout(report);
    return TRUE;
}

static BOOL test_unquote_git_status_paths(void) {
    wchar_t output[512];

    if (!unquote_git_status_path(L"plain/path.txt", output, ARRAYSIZE(output))
        || wcscmp(output, L"plain/path.txt") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Git status path test: plain path changed.");
        return FALSE;
    }

    if (!unquote_git_status_path(L"\"folder/space name.txt\"", output, ARRAYSIZE(output))
        || wcscmp(output, L"folder/space name.txt") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Git status path test: quoted path kept quotes.");
        return FALSE;
    }

    if (!unquote_git_status_path(L"\"folder/Adori \\342\\200\\234Dec\\342\\200\\235.txt\"", output, ARRAYSIZE(output))
        || wcscmp(output, L"folder/Adori \x201c" L"Dec\x201d" L".txt") != 0) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Git status path test: UTF-8 octal escapes were not decoded.");
        return FALSE;
    }

    return TRUE;
}

static BOOL register_log_window_test_classes(void) {
    WNDCLASSW wc;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = commit_changes_header_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitChangesHeader";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return FALSE;
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = commit_changes_view_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitChangesView";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return FALSE;
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = log_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeLogWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return FALSE;
    }

    return TRUE;
}

/* Height of a child inside the log window, in the parent's coordinates. */
static int log_test_child_height(HWND parent, HWND child) {
    RECT rect;

    if (!parent || !child || !GetWindowRect(child, &rect)) {
        return -1;
    }
    MapWindowPoints(NULL, parent, (POINT*)&rect, 2);
    return rect.bottom - rect.top;
}

static void test_fill_log_change_rows(LogWindowState* state, int row_count) {
    CommitWindowState* changes = state ? state->changes_state : NULL;
    int i;

    if (!changes) {
        return;
    }
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    changes->suppress_file_list_invalidate = FALSE;
    for (i = 0; i < row_count; ++i) {
        commit_list_insert_row(changes, L"src/example_file.c", 0);
    }
}

static void test_set_log_changes_message(LogWindowState* state, const wchar_t* text) {
    CommitWindowState* changes = state ? state->changes_state : NULL;
    int row;

    if (!changes) {
        return;
    }
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    changes->suppress_file_list_invalidate = FALSE;
    row = commit_list_insert_row(changes, text, 0);
    if (row >= 0) {
        commit_list_set_text(changes, row, 2, L"");
    }
}

/* The Show Log changes pane always keeps the height the user gave it. A log entry that is
   still loading used to look like "this commit has no changes" and collapse the pane, and an
   entry that really had no changes still collapsed it; both left the file list a sliver you
   had to scroll through one row at a time. The pane must never resize under the pointer. */
static BOOL test_log_changes_pane_keeps_height(void) {
    HWND hwnd;
    LogWindowState* state;
    CommitWindowState* changes;
    int loaded_pane;
    int loaded_view;
    int pane;
    int view;
    BOOL ok = FALSE;

    if (!test_assert_true(register_log_window_test_classes(), L"Log changes pane test: failed to register the log window classes.")) {
        return FALSE;
    }

    state = (LogWindowState*)calloc(1, sizeof(LogWindowState));
    if (!test_assert_true(state != NULL, L"Log changes pane test: out of memory.")) {
        return FALSE;
    }
    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), L"C:\\gitPrime\\log-changes-pane-test");

    hwnd = CreateWindowExW(0, L"gitPrimeLogWindow", L"gitPrime Log Changes Pane Test", WS_OVERLAPPEDWINDOW,
                           0, 0, 1100, 720, NULL, NULL, g_instance, state);
    if (!hwnd || !state->changes_state || !state->changes_state->file_list) {
        StringCchCopyW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Log changes pane test: failed to create the log window.");
        if (hwnd) {
            DestroyWindow(hwnd);
        }
        return FALSE;
    }

    changes = state->changes_state;
    state->changes_height = 300;
    layout_log_window(state);

    test_fill_log_change_rows(state, 40);
    finish_log_changes_load(state);
    loaded_pane = log_test_child_height(hwnd, state->changes_group);
    loaded_view = log_test_child_height(hwnd, changes->file_list);
    if (!test_assert_true(loaded_pane == 300, L"Log changes pane test: the pane did not take the requested height.")) {
        goto cleanup;
    }
    if (!test_assert_true(loaded_view > 100, L"Log changes pane test: the changes list was left as a strip while rows were loaded.")) {
        goto cleanup;
    }

    SetScrollPos(changes->file_list, SB_VERT, 40, TRUE);
    show_log_changes_loading(state, 1, L"Loading...");
    layout_log_window(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: the pane shrank while the next log entry was loading.")) {
        goto cleanup;
    }
    if (!test_assert_true(log_test_child_height(hwnd, changes->file_list) == loaded_view,
                          L"Log changes pane test: the changes list shrank while the next log entry was loading.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetScrollPos(changes->file_list, SB_VERT) == 0,
                          L"Log changes pane test: the changes list kept the previous log entry's scroll offset.")) {
        goto cleanup;
    }

    test_fill_log_change_rows(state, 6);
    finish_log_changes_load(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: loaded rows resized the pane.")) {
        goto cleanup;
    }
    if (!test_assert_true((GetWindowLongPtrW(state->changes_header, GWL_STYLE) & WS_VISIBLE) != 0,
                          L"Log changes pane test: the changes header stayed hidden after rows loaded.")) {
        goto cleanup;
    }

    test_set_log_changes_message(state, L"No file changes.");
    finish_log_changes_load(state);
    pane = log_test_child_height(hwnd, state->changes_group);
    view = log_test_child_height(hwnd, changes->file_list);
    if (!test_assert_true(pane == loaded_pane, L"Log changes pane test: an empty commit resized the pane.")) {
        goto cleanup;
    }
    if (!test_assert_true(view == loaded_view, L"Log changes pane test: an empty commit resized the changes list.")) {
        goto cleanup;
    }
    if (!test_assert_true((GetWindowLongPtrW(state->changes_header, GWL_STYLE) & WS_VISIBLE) != 0,
                          L"Log changes pane test: the changes header was hidden for an empty commit.")) {
        goto cleanup;
    }

    show_log_changes_loading(state, 2, L"Loading...");
    layout_log_window(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: the pane resized after an empty commit.")) {
        goto cleanup;
    }
    if (!test_assert_true(log_test_child_height(hwnd, changes->file_list) == loaded_view,
                          L"Log changes pane test: the changes list resized after an empty commit.")) {
        goto cleanup;
    }

    test_fill_log_change_rows(state, 40);
    finish_log_changes_load(state);
    if (!test_assert_true(log_test_child_height(hwnd, state->changes_group) == loaded_pane,
                          L"Log changes pane test: the pane did not keep its height across a second log entry.")) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    DestroyWindow(hwnd);
    return ok;
}

/* The working tree row's context menu is the only place the log window offers its commit
   action, and that action leads the menu. The working tree commit icon has to read green
   (the TortoiseGit commit tone) instead of the old orange, and a working Fetch entry has to
   sit directly under it carrying the TortoiseGit fetch arrow. */
static BOOL test_log_worktree_context_menu(void) {
    LogWindowState state;
    HMENU menu;
    MENUITEMINFOW item;
    DIBSECTION dib;
    wchar_t text[64];
    int green_pixels = 0;
    int orange_pixels = 0;
    int pixel_count;
    int i;
    BOOL ok = FALSE;

    ZeroMemory(&state, sizeof(state));
    state.selected_index = -2;

    menu = CreatePopupMenu();
    if (!test_assert_true(menu != NULL, L"Log working tree menu test: unable to create the context menu.")) {
        return FALSE;
    }
    build_log_context_menu(&state, menu);

    if (!test_assert_true(GetMenuItemCount(menu) == 4,
                          L"Log working tree menu test: the working tree menu is not Commit, Fetch, a separator and Refresh.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuStringW(menu, 0, text, ARRAYSIZE(text), MF_BYPOSITION) > 0 && wcscmp(text, L"Commit") == 0,
                          L"Log working tree menu test: the working tree menu does not lead with Commit.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuStringW(menu, 1, text, ARRAYSIZE(text), MF_BYPOSITION) > 0 && wcscmp(text, L"Fetch") == 0,
                          L"Log working tree menu test: Fetch is not sitting directly under Commit.")) {
        goto cleanup;
    }
    if (!test_assert_true((GetMenuState(menu, 2, MF_BYPOSITION) & MF_SEPARATOR) != 0,
                          L"Log working tree menu test: the separator under Fetch went missing.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuStringW(menu, 3, text, ARRAYSIZE(text), MF_BYPOSITION) > 0 && wcscmp(text, L"Refresh") == 0,
                          L"Log working tree menu test: Refresh no longer closes the working tree menu.")) {
        goto cleanup;
    }
    if (!test_assert_true(GetMenuItemID(menu, 0) == ID_LOG_CONTEXT_COMMIT && GetMenuItemID(menu, 1) == ID_LOG_CONTEXT_FETCH,
                          L"Log working tree menu test: the working tree menu commands are not wired to Commit and Fetch.")) {
        goto cleanup;
    }

    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_BITMAP;
    if (!test_assert_true(GetMenuItemInfoW(menu, 1, TRUE, &item) && item.hbmpItem != NULL,
                          L"Log working tree menu test: Fetch has no icon.")) {
        goto cleanup;
    }
    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_BITMAP;
    if (!test_assert_true(GetMenuItemInfoW(menu, 0, TRUE, &item) && item.hbmpItem != NULL,
                          L"Log working tree menu test: Commit has no icon.")) {
        goto cleanup;
    }

    ZeroMemory(&dib, sizeof(dib));
    if (!test_assert_true(GetObjectW(item.hbmpItem, sizeof(dib), &dib) == (int)sizeof(dib) && dib.dsBm.bmBits != NULL,
                          L"Log working tree menu test: unable to read the commit menu icon pixels.")) {
        goto cleanup;
    }
    pixel_count = dib.dsBm.bmWidth * dib.dsBm.bmHeight;
    for (i = 0; i < pixel_count; ++i) {
        DWORD pixel = ((DWORD*)dib.dsBm.bmBits)[i];
        int alpha = (int)(pixel >> 24);
        int red = (int)((pixel >> 16) & 0xFF);
        int green = (int)((pixel >> 8) & 0xFF);
        int blue = (int)(pixel & 0xFF);

        if (alpha < 40) {
            continue;
        }
        if (green > red + 20 && green > blue + 20) {
            ++green_pixels;
        } else if (red > green + 20 && red > blue + 20) {
            ++orange_pixels;
        }
    }
    if (!test_assert_true(green_pixels > 0 && green_pixels > orange_pixels * 4,
                          L"Log working tree menu test: the commit icon is not the green TortoiseGit tone.")) {
        goto cleanup;
    }

    ok = TRUE;

cleanup:
    DestroyMenu(menu);
    return ok;
}

static int run_tests(void) {
    g_test_failure_message[0] = L'\0';
    if (!test_commit_message_ctrl_backspace_repro_and_fix()) {
        return report_test_failure();
    }
    if (!test_commit_toggle_button_click_notifications()) {
        return report_test_failure();
    }
    if (!test_commit_toggle_on_state_brightness()) {
        return report_test_failure();
    }
    if (!test_log_message_text_tone()) {
        return report_test_failure();
    }
    if (!test_log_date_field()) {
        return report_test_failure();
    }
    if (!test_log_time_field()) {
        return report_test_failure();
    }
    if (!test_commit_placeholder_name_split()) {
        return report_test_failure();
    }
    if (!test_log_selected_row_metadata_brightness()) {
        return report_test_failure();
    }
    if (!test_dark_surface_hierarchy()) {
        return report_test_failure();
    }
    if (!test_repo_window_titles()) {
        return report_test_failure();
    }
    if (!test_window_caption_from_creation()) {
        return report_test_failure();
    }
    if (!test_unquote_git_status_paths()) {
        return report_test_failure();
    }
    if (!test_log_changes_pane_keeps_height()) {
        return report_test_failure();
    }
    if (!test_log_worktree_context_menu()) {
        return report_test_failure();
    }
    return 0;
}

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

static void free_log_state(LogWindowState* state) {
    if (state && state->changes_state) {
        clear_commit_file_rows(state->changes_state);
        free_commit_changes_back_buffer(state->changes_state);
        free(state->changes_state->rows);
        free(state->changes_state->collapsed_folders);
        free(state->changes_state);
        state->changes_state = NULL;
    }
    if (state && state->back_bitmap) {
        DeleteObject(state->back_bitmap);
        state->back_bitmap = NULL;
        state->back_width = 0;
        state->back_height = 0;
    }
    free(state->commits);
    state->commits = NULL;
    state->commit_count = 0;
    if (state && state->back_bitmap) {
        DeleteObject(state->back_bitmap);
        state->back_bitmap = NULL;
        state->back_width = 0;
        state->back_height = 0;
    }
}

static void format_log_time_ampm(const wchar_t* field_time, wchar_t* out, size_t out_count) {
    int hour;
    int minute;
    int display_hour;
    const wchar_t* time_part;
    const wchar_t* suffix;

    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    if (!field_time || !field_time[0]) {
        return;
    }

    time_part = field_time;
    if (wcslen(field_time) >= 16 && (field_time[10] == L'T' || field_time[10] == L' ')) {
        time_part = field_time + 11;
    }

    if (swscanf(time_part, L"%2d:%2d", &hour, &minute) != 2 || hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        StringCchCopyW(out, out_count, field_time);
        return;
    }

    suffix = hour >= 12 ? L"PM" : L"AM";
    display_hour = hour % 12;
    if (display_hour == 0) {
        display_hour = 12;
    }
    StringCchPrintfW(out, out_count, L"%d:%02d %s", display_hour, minute, suffix);
}

static void format_log_date_day_month_year(const wchar_t* field_date, wchar_t* out, size_t out_count) {
    int year;
    int month;
    int day;

    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    if (!field_date || !field_date[0]) {
        return;
    }

    if (swscanf(field_date, L"%4d-%2d-%2d", &year, &month, &day) == 3
        && year >= 0 && month >= 1 && month <= 12 && day >= 1 && day <= 31) {
        StringCchPrintfW(out, out_count, L"%02d-%02d-%04d", day, month, year);
        return;
    }

    StringCchCopyW(out, out_count, field_date);
}

static BOOL parse_log_output(LogWindowState* state, wchar_t* output) {
    wchar_t* line;
    wchar_t* context;
    CommitEntry* commits;
    size_t count;
    size_t capacity;

    commits = NULL;
    count = 0;
    capacity = 0;

    line = wcstok_s(output, L"\r\n", &context);
    while (line) {
        wchar_t* field_context;
        wchar_t* field_hash;
        wchar_t* field_parents;
        wchar_t* field_author;
        wchar_t* field_date;
        wchar_t* field_time;
        wchar_t* field_refs;
        wchar_t* field_subject;

        field_hash = wcstok_s(line, L"\x1f", &field_context);
        field_parents = wcstok_s(NULL, L"\x1f", &field_context);
        field_author = wcstok_s(NULL, L"\x1f", &field_context);
        field_date = wcstok_s(NULL, L"\x1f", &field_context);
        field_time = wcstok_s(NULL, L"\x1f", &field_context);
        field_refs = wcstok_s(NULL, L"\x1f", &field_context);
        field_subject = wcstok_s(NULL, L"\x1f", &field_context);

        if (field_hash && field_parents && field_author && field_date && field_time && field_refs && field_subject) {
            if (wcsncmp(field_parents, L"p:", 2) == 0) {
                field_parents += 2;
            }
            if (wcsncmp(field_refs, L"r:", 2) == 0) {
                field_refs += 2;
            }
            if (count == capacity) {
                size_t next_capacity = capacity == 0 ? 64 : capacity * 2;
                CommitEntry* next = (CommitEntry*)realloc(commits, next_capacity * sizeof(CommitEntry));
                if (!next) {
                    free(commits);
                    return FALSE;
                }

                commits = next;
                capacity = next_capacity;
            }

            ZeroMemory(&commits[count], sizeof(commits[count]));
            StringCchCopyW(commits[count].hash, ARRAYSIZE(commits[count].hash), field_hash);
            {
                wchar_t parents_copy[320];
                wchar_t* parent_context;
                wchar_t* parent;
                StringCchCopyW(parents_copy, ARRAYSIZE(parents_copy), field_parents);
                parent = wcstok_s(parents_copy, L" ", &parent_context);
                while (parent && commits[count].parent_count < 4) {
                    StringCchCopyW(commits[count].parents[commits[count].parent_count], ARRAYSIZE(commits[count].parents[0]), parent);
                    ++commits[count].parent_count;
                    parent = wcstok_s(NULL, L" ", &parent_context);
                }
            }
            StringCchCopyW(commits[count].author, ARRAYSIZE(commits[count].author), field_author);
            format_log_date_day_month_year(field_date, commits[count].date, ARRAYSIZE(commits[count].date));
            format_log_time_ampm(field_time, commits[count].time, ARRAYSIZE(commits[count].time));
            StringCchCopyW(commits[count].refs, ARRAYSIZE(commits[count].refs), field_refs);
            StringCchCopyW(commits[count].subject, ARRAYSIZE(commits[count].subject), field_subject);
            ++count;
        }

        line = wcstok_s(NULL, L"\r\n", &context);
    }

    free(state->commits);
    state->commits = commits;
    state->commit_count = count;
    return TRUE;
}

static void assign_log_graph_lanes(LogWindowState* state) {
    wchar_t active[16][65];
    int active_count = 0;
    size_t i;

    if (!state) {
        return;
    }
    state->max_lane = 0;
    ZeroMemory(active, sizeof(active));
    for (i = 0; i < state->commit_count; ++i) {
        int lane = -1;
        int j;
        for (j = 0; j < active_count; ++j) {
            if (_wcsicmp(active[j], state->commits[i].hash) == 0) {
                lane = j;
                break;
            }
        }
        if (lane < 0) {
            lane = active_count < 16 ? active_count++ : 15;
        }
        state->commits[i].graph_lane = lane;
        state->commits[i].active_lanes = 0;
        state->commits[i].merge_lanes = 0;
        for (j = 0; j < active_count && j < 16; ++j) {
            state->commits[i].active_lanes |= (1u << j);
            if (j != lane && _wcsicmp(active[j], state->commits[i].hash) == 0) {
                state->commits[i].merge_lanes |= (1u << j);
            }
        }
        if (lane > state->max_lane) {
            state->max_lane = lane;
        }
        if (lane < 16) {
            if (state->commits[i].parent_count > 0) {
                StringCchCopyW(active[lane], ARRAYSIZE(active[lane]), state->commits[i].parents[0]);
            } else {
                int k;
                for (k = lane; k < active_count - 1; ++k) {
                    StringCchCopyW(active[k], ARRAYSIZE(active[k]), active[k + 1]);
                }
                if (active_count > 0) {
                    --active_count;
                }
            }
            for (j = 1; j < state->commits[i].parent_count && active_count < 16; ++j) {
                StringCchCopyW(active[active_count], ARRAYSIZE(active[active_count]), state->commits[i].parents[j]);
                if (active_count > state->max_lane) {
                    state->max_lane = active_count;
                }
                ++active_count;
            }
            for (j = active_count - 1; j >= 0; --j) {
                if (j != lane && _wcsicmp(active[j], state->commits[i].hash) == 0) {
                    int k;
                    for (k = j; k < active_count - 1; ++k) {
                        StringCchCopyW(active[k], ARRAYSIZE(active[k]), active[k + 1]);
                    }
                    --active_count;
                }
            }
        }
    }
}

static void refresh_log_current_branch(LogWindowState* state) {
    wchar_t* output = NULL;
    DWORD exit_code;

    if (!state) {
        return;
    }
    state->current_branch[0] = L'\0';
    if (run_git_capture(state->repo_path, L"branch --show-current", &output, &exit_code) && exit_code == 0 && output) {
        trim_git_output_line(output);
        StringCchCopyW(state->current_branch, ARRAYSIZE(state->current_branch), output);
    }
    free(output);
}

static void refresh_log_working_tree_state(LogWindowState* state) {
    DWORD exit_code;
    BOOL has_output;

    if (!state) {
        return;
    }
    state->has_working_tree_changes = FALSE;
    has_output = FALSE;
    if (run_git_has_output(state->repo_path, L"status --short -uno", &has_output, &exit_code) && has_output) {
        state->has_working_tree_changes = TRUE;
        return;
    }
    has_output = FALSE;
    if (run_git_has_output(state->repo_path, L"ls-files --others --exclude-standard --directory --no-empty-directory", &has_output, &exit_code) && has_output) {
        state->has_working_tree_changes = TRUE;
    }
}

/* The log history is a long, mostly single-line list, so its rows are tighter than the
   commit window's 30px rows: same font, less vertical padding. */
#define LOG_ROW_HEIGHT 24

static int log_row_height(void) {
    return LOG_ROW_HEIGHT;
}

static int log_working_tree_row_height(void) {
    return log_row_height();
}

static int log_header_height(void) {
    return 28;
}

static void get_log_filter_text(LogWindowState* state, wchar_t* text, size_t text_count) {
    if (!text || text_count == 0) {
        return;
    }
    text[0] = L'\0';
    if (state && state->filters) {
        GetWindowTextW(state->filters, text, (int)text_count);
    }
}

static BOOL wide_contains_case_insensitive(const wchar_t* text, const wchar_t* needle) {
    size_t needle_len;
    const wchar_t* p;
    if (!text || !needle) {
        return FALSE;
    }
    needle_len = wcslen(needle);
    if (needle_len == 0) {
        return TRUE;
    }
    for (p = text; *p; ++p) {
        size_t i;
        for (i = 0; i < needle_len; ++i) {
            if (!p[i] || towlower(p[i]) != towlower(needle[i])) {
                break;
            }
        }
        if (i == needle_len) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL log_commit_matches_filter(LogWindowState* state, const CommitEntry* entry) {
    wchar_t filter[256];
    wchar_t haystack[1400];

    if (!entry) {
        return FALSE;
    }
    get_log_filter_text(state, filter, ARRAYSIZE(filter));
    if (!filter[0]) {
        return TRUE;
    }
    StringCchPrintfW(haystack, ARRAYSIZE(haystack), L"%s %s %s %s %s %s", entry->author, entry->date, entry->time, entry->refs, entry->subject, entry->hash);
    return wide_contains_case_insensitive(haystack, filter);
}

static BOOL log_working_tree_row_matches_filter(LogWindowState* state) {
    wchar_t filter[256];
    get_log_filter_text(state, filter, ARRAYSIZE(filter));
    if (!filter[0]) {
        return TRUE;
    }
    return wide_contains_case_insensitive(L"Working Tree Changes", filter);
}

static BOOL log_working_tree_row_visible(LogWindowState* state) {
    return state && log_working_tree_row_matches_filter(state);
}

static int log_visible_commit_count(LogWindowState* state) {
    int count = 0;
    size_t i;
    if (!state) {
        return 0;
    }
    if (log_working_tree_row_visible(state)) {
        ++count;
    }
    for (i = 0; i < state->commit_count; ++i) {
        if (log_commit_matches_filter(state, &state->commits[i])) {
            ++count;
        }
    }
    return count;
}

static int log_visible_to_commit_index(LogWindowState* state, int visible_index) {
    int seen = 0;
    size_t i;
    if (!state || visible_index < 0) {
        return -1;
    }
    if (state->has_working_tree_changes && log_working_tree_row_matches_filter(state)) {
        if (visible_index == 0) {
            return -2;
        }
        seen = 1;
    }
    for (i = 0; i < state->commit_count; ++i) {
        if (!log_commit_matches_filter(state, &state->commits[i])) {
            continue;
        }
        if (seen == visible_index) {
            return (int)i;
        }
        ++seen;
    }
    return -1;
}

static int log_commit_to_visible_index(LogWindowState* state, int commit_index) {
    int seen = 0;
    int i;
    if (!state) {
        return -1;
    }
    if (state->has_working_tree_changes && log_working_tree_row_matches_filter(state)) {
        if (commit_index == -2) {
            return 0;
        }
        seen = 1;
    }
    if (commit_index < 0 || (size_t)commit_index >= state->commit_count) {
        return -1;
    }
    for (i = 0; i <= commit_index; ++i) {
        if (!log_commit_matches_filter(state, &state->commits[i])) {
            continue;
        }
        if (i == commit_index) {
            return seen;
        }
        ++seen;
    }
    return -1;
}

static int log_visible_content_height(LogWindowState* state) {
    int height = log_visible_commit_count(state) * log_row_height();
    if (log_working_tree_row_visible(state)) {
        height += log_working_tree_row_height() - log_row_height();
    }
    return height;
}

static int log_visible_bottom_padding(int viewport_height) {
    return max(0, viewport_height - log_row_height());
}

static int log_total_column_width(LogWindowState* state);

static int log_sync_scrollbar(HWND hwnd, LogWindowState* state) {
    RECT client;
    SCROLLINFO si;
    int content_height;
    int viewport_height;
    int content_width;
    int viewport_width;
    int max_scroll;
    int max_hscroll;
    int hscroll;

    GetClientRect(hwnd, &client);
    viewport_height = max(0, (client.bottom - client.top) - log_header_height());
    viewport_width = max(0, client.right - client.left);
    content_height = log_visible_content_height(state) + log_visible_bottom_padding(viewport_height);
    content_width = state ? log_total_column_width(state) : 0;
    max_scroll = max(0, content_height - viewport_height);
    max_hscroll = max(0, content_width - viewport_width);
    if (state && state->log_scroll > max_scroll) {
        state->log_scroll = max_scroll;
    }
    hscroll = state ? state->horizontal_scroll : 0;
    if (hscroll < 0) {
        hscroll = 0;
    }
    if (hscroll > max_hscroll) {
        hscroll = max_hscroll;
    }
    if (state) {
        state->horizontal_scroll = hscroll;
    }
    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_height - 1);
    si.nPage = (UINT)viewport_height;
    si.nPos = state ? state->log_scroll : 0;
    SetScrollInfo(hwnd, SB_VERT, &si, FALSE);

    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = max(0, content_width - 1);
    si.nPage = (UINT)viewport_width;
    si.nPos = hscroll;
    SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
    ShowScrollBar(hwnd, SB_HORZ, max_hscroll > 0);
    return max_scroll;
}

static COLORREF log_lane_color(int lane) {
    return lane % (int)(sizeof(g_log_lane_colors) / sizeof(g_log_lane_colors[0])) == 0
        ? g_commit_graph_color
        : g_log_lane_colors[lane % (int)(sizeof(g_log_lane_colors) / sizeof(g_log_lane_colors[0]))];
}

static void ensure_log_column_widths(LogWindowState* state) {
    if (!state) {
        return;
    }
    if (state->graph_width <= 0) state->graph_width = 92;
    if (state->message_width <= 0) state->message_width = 650;
    if (state->author_width <= 0) state->author_width = 150;
    if (state->date_width <= 0) state->date_width = 132;
    if (state->time_width <= 0) state->time_width = 104;
}

static int log_total_column_width(LogWindowState* state) {
    ensure_log_column_widths(state);
    return state ? state->graph_width + state->message_width + state->author_width + state->date_width + state->time_width : 0;
}

static BOOL log_ref_matches_current_branch(const wchar_t* ref, const wchar_t* current_branch);

static int log_header_hit_divider(LogWindowState* state, int x, int y) {
    int edges[5];
    int i;
    if (!state || y < 0 || y > log_header_height()) {
        return -1;
    }
    ensure_log_column_widths(state);
    x += state->horizontal_scroll;
    edges[0] = state->graph_width;
    edges[1] = state->graph_width + state->message_width;
    edges[2] = state->graph_width + state->message_width + state->time_width;
    edges[3] = state->graph_width + state->message_width + state->time_width + state->date_width;
    edges[4] = state->graph_width + state->message_width + state->time_width + state->date_width + state->author_width;
    for (i = 0; i < 5; ++i) {
        if (abs(x - edges[i]) <= 4) {
            return i;
        }
    }
    return -1;
}

static int log_current_branch_lane(LogWindowState* state) {
    size_t i;
    if (!state || !state->current_branch[0]) {
        return 0;
    }
    for (i = 0; i < state->commit_count; ++i) {
        wchar_t refs_copy[512];
        wchar_t* context;
        wchar_t* token;
        StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), state->commits[i].refs);
        token = wcstok_s(refs_copy, L",", &context);
        while (token) {
            while (*token == L' ') {
                ++token;
            }
            if (log_ref_matches_current_branch(token, state->current_branch)) {
                return state->commits[i].graph_lane;
            }
            token = wcstok_s(NULL, L",", &context);
        }
    }
    return 0;
}

static BOOL log_ref_matches_current_branch(const wchar_t* ref, const wchar_t* current_branch) {
    wchar_t expected[256];
    const wchar_t* normalized_ref;
    if (!ref || !current_branch || !current_branch[0]) {
        return FALSE;
    }
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    if (wcsncmp(normalized_ref, L"HEAD -> ", 8) == 0) {
        normalized_ref += 8;
    }
    if (_wcsicmp(normalized_ref, current_branch) == 0) {
        return TRUE;
    }
    StringCchPrintfW(expected, ARRAYSIZE(expected), L"HEAD -> %s", current_branch);
    if (_wcsicmp(normalized_ref, expected) == 0) {
        return TRUE;
    }
    StringCchPrintfW(expected, ARRAYSIZE(expected), L"refs/heads/%s", current_branch);
    return _wcsicmp(normalized_ref, expected) == 0;
}

static BOOL log_ref_is_local_branch(const wchar_t* ref) {
    const wchar_t* normalized_ref;

    if (!ref || !ref[0]) {
        return FALSE;
    }
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    if (wcsncmp(normalized_ref, L"HEAD -> ", 8) == 0) {
        return TRUE;
    }
    return wcsncmp(normalized_ref, L"refs/heads/", 11) == 0;
}

static BOOL log_ref_is_remote_branch(const wchar_t* ref) {
    const wchar_t* normalized_ref;

    if (!ref || !ref[0]) {
        return FALSE;
    }
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    return wcsncmp(normalized_ref, L"refs/remotes/", 13) == 0;
}

static BOOL log_ref_local_branch_name(const wchar_t* ref, wchar_t* branch, size_t branch_count) {
    const wchar_t* normalized_ref;

    if (!ref || !branch || branch_count == 0) {
        return FALSE;
    }
    branch[0] = L'\0';
    normalized_ref = ref;
    while (*normalized_ref == L' ') {
        ++normalized_ref;
    }
    if (wcsncmp(normalized_ref, L"HEAD -> ", 8) == 0) {
        normalized_ref += 8;
        while (*normalized_ref == L' ') {
            ++normalized_ref;
        }
    } else if (wcsncmp(normalized_ref, L"refs/heads/", 11) != 0) {
        return FALSE;
    }
    if (wcsncmp(normalized_ref, L"refs/heads/", 11) == 0) {
        normalized_ref += 11;
    }
    if (!normalized_ref[0]) {
        return FALSE;
    }
    StringCchCopyW(branch, branch_count, normalized_ref);
    return TRUE;
}

static BOOL log_commit_has_local_branch(const CommitEntry* entry) {
    wchar_t refs_copy[512];
    wchar_t* context;
    wchar_t* token;

    if (!entry || !entry->refs[0]) {
        return FALSE;
    }

    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), entry->refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token) {
        if (log_ref_is_local_branch(token)) {
            return TRUE;
        }
        token = wcstok_s(NULL, L",", &context);
    }
    return FALSE;
}

static BOOL log_commit_local_branch_name(LogWindowState* state, const CommitEntry* entry, wchar_t* branch, size_t branch_count) {
    wchar_t refs_copy[512];
    wchar_t first_branch[256];
    wchar_t* context;
    wchar_t* token;

    if (!entry || !branch || branch_count == 0 || !entry->refs[0]) {
        return FALSE;
    }
    branch[0] = L'\0';
    first_branch[0] = L'\0';

    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), entry->refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token) {
        wchar_t candidate[256];
        if (log_ref_local_branch_name(token, candidate, ARRAYSIZE(candidate))) {
            if (!first_branch[0]) {
                StringCchCopyW(first_branch, ARRAYSIZE(first_branch), candidate);
            }
            if (state && state->current_branch[0] && _wcsicmp(candidate, state->current_branch) == 0) {
                StringCchCopyW(branch, branch_count, candidate);
                return TRUE;
            }
        }
        token = wcstok_s(NULL, L",", &context);
    }

    if (!first_branch[0]) {
        return FALSE;
    }
    StringCchCopyW(branch, branch_count, first_branch);
    return TRUE;
}

static BOOL log_commit_is_current_branch_tip(LogWindowState* state, const CommitEntry* entry) {
    wchar_t refs_copy[512];
    wchar_t* context;
    wchar_t* token;

    if (!state || !entry || !state->current_branch[0] || !entry->refs[0]) {
        return FALSE;
    }

    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), entry->refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token) {
        if (log_ref_matches_current_branch(token, state->current_branch)) {
            return TRUE;
        }
        token = wcstok_s(NULL, L",", &context);
    }
    return FALSE;
}

/* Show Log subjects: the current-branch tip keeps its bright tone, every other message steps down. */
static COLORREF log_entry_message_color(LogWindowState* state, const CommitEntry* entry) {
    return log_commit_is_current_branch_tip(state, entry) ? g_commit_tip_subject_color : g_log_message_text_color;
}

static BOOL normalize_log_ref_label(const wchar_t* ref, wchar_t* label, size_t label_count) {
    const wchar_t* normalized;

    if (!ref || !label || label_count == 0) {
        return FALSE;
    }

    normalized = ref;
    while (*normalized == L' ') {
        ++normalized;
    }
    if (wcsncmp(normalized, L"HEAD -> ", 8) == 0) {
        normalized += 8;
        while (*normalized == L' ') {
            ++normalized;
        }
    } else if (_wcsicmp(normalized, L"HEAD") == 0) {
        return FALSE;
    }

    if (wcsncmp(normalized, L"refs/heads/", 11) == 0) {
        normalized += 11;
    } else if (wcsncmp(normalized, L"refs/remotes/", 13) == 0) {
        normalized += 13;
    }

    StringCchCopyW(label, label_count, normalized);
    return label[0] != L'\0';
}

static void draw_log_ref_pills(LogWindowState* state, HDC dc, const wchar_t* refs, RECT* rect) {
    wchar_t refs_copy[512];
    wchar_t* context;
    wchar_t* token;
    HGDIOBJ old_font;

    if (!refs || !refs[0] || !rect) {
        return;
    }

    old_font = SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    StringCchCopyW(refs_copy, ARRAYSIZE(refs_copy), refs);
    token = wcstok_s(refs_copy, L",", &context);
    while (token && rect->left < rect->right - 20) {
        wchar_t label[256];
        SIZE size = { 0, 0 };
        RECT pill;
        HBRUSH brush;
        HPEN pen;
        HGDIOBJ old_pen;
        HGDIOBJ old_brush;
        COLORREF fill;
        COLORREF text_color;
        int pill_right;
        BOOL is_current_branch;
        if (!normalize_log_ref_label(token, label, ARRAYSIZE(label))) {
            token = wcstok_s(NULL, L",", &context);
            continue;
        }
        is_current_branch = log_ref_matches_current_branch(label, state->current_branch);
        SelectObject(dc, is_current_branch && g_ui_bold_font ? g_ui_bold_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)));
        GetTextExtentPoint32W(dc, label, (int)wcslen(label), &size);
        pill.left = rect->left;
        pill.top = rect->top + 3;
        pill.right = min(rect->right, pill.left + size.cx + 16);
        pill.bottom = rect->bottom - 3;
        if (is_current_branch) {
            fill = NIGHT_BRANCH_FILL;
            text_color = NIGHT_BRANCH_TEXT;
        } else {
            fill = NIGHT_REF_FILL;
            text_color = NIGHT_REF_TEXT;
        }
        brush = CreateSolidBrush(fill);
        pen = CreatePen(PS_SOLID, 1, blend_color(text_color, fill, 6));
        if (pen) {
            old_pen = SelectObject(dc, pen);
            old_brush = SelectObject(dc, brush ? brush : GetStockObject(NULL_BRUSH));
            RoundRect(dc, pill.left, pill.top, pill.right, pill.bottom, 10, 10);
            if (old_brush) SelectObject(dc, old_brush);
            if (old_pen) SelectObject(dc, old_pen);
            DeleteObject(pen);
        }
        if (brush) DeleteObject(brush);
        pill_right = pill.right;
        InflateRect(&pill, -8, 0);
        SetTextColor(dc, text_color);
        DrawTextW(dc, label, -1, &pill, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        rect->left = pill_right + 6;
        token = wcstok_s(NULL, L",", &context);
    }
    if (old_font) {
        SelectObject(dc, old_font);
    }
}

static void draw_log_date_text(HDC dc, const wchar_t* date, const RECT* rect, BOOL selected_row) {
    const wchar_t* rest;
    int day_length;
    SIZE day_size = { 0, 0 };
    RECT day_rect;
    RECT rest_rect;

    if (!dc || !date || !rect) {
        return;
    }

    rest = wcschr(date, L'-');
    if (!rest || rest == date) {
        rest_rect = *rect;
        SetTextColor(dc, log_metadata_text_color(g_commit_tertiary_text_color, selected_row));
        DrawTextW(dc, date, -1, &rest_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        return;
    }

    day_length = (int)(rest - date);
    day_rect = *rect;
    SetTextColor(dc, log_metadata_highlight_color(selected_row));
    DrawTextW(dc, date, day_length, &day_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GetTextExtentPoint32W(dc, date, day_length, &day_size);

    rest_rect = *rect;
    rest_rect.left += day_size.cx;
    SetTextColor(dc, log_metadata_text_color(g_commit_tertiary_text_color, selected_row));
    DrawTextW(dc, rest, -1, &rest_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

/* Mirrors the date column: the hour and the AM/PM suffix carry the accent tone while the
   minutes stay in the dim metadata tone. */
static void draw_log_time_text(HDC dc, const wchar_t* time, const RECT* rect, BOOL selected_row) {
    const wchar_t* colon;
    const wchar_t* suffix;
    int hour_length;
    int minute_length;
    SIZE segment_size = { 0, 0 };
    RECT segment;
    COLORREF highlight = log_metadata_highlight_color(selected_row);
    COLORREF dim = log_metadata_text_color(g_commit_tertiary_text_color, selected_row);

    if (!dc || !time || !rect) {
        return;
    }

    colon = wcschr(time, L':');
    if (!colon || colon == time) {
        segment = *rect;
        SetTextColor(dc, dim);
        DrawTextW(dc, time, -1, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        return;
    }

    hour_length = (int)(colon - time);
    segment = *rect;
    SetTextColor(dc, highlight);
    DrawTextW(dc, time, hour_length, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    GetTextExtentPoint32W(dc, time, hour_length, &segment_size);
    segment.left += segment_size.cx;

    suffix = wcschr(colon, L' ');
    minute_length = suffix ? (int)(suffix - colon) : -1;
    SetTextColor(dc, dim);
    DrawTextW(dc, colon, minute_length, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (suffix) {
        GetTextExtentPoint32W(dc, colon, (int)(suffix - colon), &segment_size);
        segment.left += segment_size.cx;
        ++suffix;
        SetTextColor(dc, highlight);
        DrawTextW(dc, suffix, -1, &segment, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
}

static int log_next_visible_commit_index(LogWindowState* state, int start_index) {
    int i;

    if (!state) {
        return -1;
    }
    for (i = start_index + 1; i < (int)state->commit_count; ++i) {
        if (log_commit_matches_filter(state, &state->commits[i])) {
            return i;
        }
    }
    return -1;
}

static void paint_log_graph_view(HWND hwnd, LogWindowState* state, HDC dc) {
    RECT client;
    int row_h = log_row_height();
    int header_h = log_header_height();
    int graph_width;
    int y;
    int content_y;
    int i;
    int visible_index = 0;
    int previous_visible_commit = -1;
    int total_width;
    int hscroll;
    int content_left;
    HBRUSH divider = CreateSolidBrush(g_commit_header_divider_color);
    HBRUSH header_brush = CreateSolidBrush(g_commit_header_bg_color);

    GetClientRect(hwnd, &client);
    FillRect(dc, &client, g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1));
    if (!state) {
        if (divider) DeleteObject(divider);
        return;
    }
    log_sync_scrollbar(hwnd, state);
    ensure_log_column_widths(state);
    if (state->graph_width < 52 + (max(state->max_lane, 0) + 1) * 18) {
        state->graph_width = 52 + (max(state->max_lane, 0) + 1) * 18;
    }
    graph_width = state->graph_width;
    total_width = log_total_column_width(state);
    hscroll = state->horizontal_scroll;
    content_left = -hscroll;
    y = header_h - state->log_scroll;
    content_y = y;
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));

    {
        RECT header = { 0, 0, client.right, header_h };
        RECT graph_header = { content_left + 8, 0, content_left + state->graph_width - 8, header_h };
        RECT message_header = { content_left + state->graph_width + 8, 0, content_left + state->graph_width + state->message_width - 8, header_h };
        RECT time_header = { content_left + state->graph_width + state->message_width + 8, 0, content_left + state->graph_width + state->message_width + state->time_width - 8, header_h };
        RECT date_header = { content_left + state->graph_width + state->message_width + state->time_width + 8, 0, content_left + state->graph_width + state->message_width + state->time_width + state->date_width - 8, header_h };
        RECT author_header = { content_left + state->graph_width + state->message_width + state->time_width + state->date_width + 8, 0, min(client.right - 8, content_left + total_width - 8), header_h };
        FillRect(dc, &header, header_brush ? header_brush : (g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1)));
        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(dc, g_commit_header_text_color);
        DrawTextW(dc, L"Graph", -1, &graph_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        DrawTextW(dc, L"Message", -1, &message_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DrawTextW(dc, L"Author", -1, &author_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DrawTextW(dc, L"Date", -1, &date_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DrawTextW(dc, L"Time", -1, &time_header, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (divider) {
            RECT line = { 0, header_h - 1, client.right, header_h };
            FillRect(dc, &line, divider);
        }
        SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    }

    if (log_working_tree_row_visible(state)) {
        RECT rr;
        rr.left = 0;
        rr.top = content_y;
        rr.right = client.right;
        rr.bottom = rr.top + log_working_tree_row_height();
        if (rr.bottom >= 0 && rr.top <= client.bottom) {
            HBRUSH row_brush = CreateSolidBrush(state->selected_index == -2 ? g_commit_row_selected_color : g_commit_panel_color);
            RECT message_rect = { content_left + state->graph_width + 8, rr.top, content_left + state->graph_width + state->message_width - 8, rr.bottom };
            FillRect(dc, &rr, row_brush ? row_brush : (HBRUSH)(COLOR_WINDOW + 1));
            if (row_brush) {
                DeleteObject(row_brush);
            }
            SetTextColor(dc, g_commit_text_color);
            SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
            DrawTextW(dc, L"Working Tree Changes", -1, &message_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
            SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
            if (divider) {
                RECT line = { 0, rr.bottom - 1, client.right, rr.bottom };
                FillRect(dc, &line, divider);
            }
        }
        content_y += log_working_tree_row_height();
        ++visible_index;
    }

    for (i = 0; i < (int)state->commit_count; ++i) {
        CommitEntry* entry = &state->commits[i];
        RECT rr;
        int lane;

        if (!log_commit_matches_filter(state, entry)) {
            continue;
        }

        rr.left = 0;
        rr.top = content_y;
        rr.right = client.right;
        rr.bottom = rr.top + row_h;
        y = rr.top;

        if (rr.bottom >= 0 && rr.top <= client.bottom) {
            BOOL row_selected = (i == state->selected_index);
            COLORREF row_surface = row_selected ? g_commit_row_selected_color : g_commit_panel_color;
            HBRUSH row_brush = CreateSolidBrush(row_surface);
            FillRect(dc, &rr, row_brush);
            DeleteObject(row_brush);

            for (lane = 0; lane <= state->max_lane && lane < 16; ++lane) {
                int x = content_left + 18 + lane * 18;
                int mid_y = rr.top + (row_h / 2);
                int next_visible_commit = log_next_visible_commit_index(state, i);
                BOOL lane_active = ((entry->active_lanes & (1u << lane)) != 0 || lane == entry->graph_lane);
                BOOL connects_from_previous = previous_visible_commit >= 0 && ((state->commits[previous_visible_commit].active_lanes & (1u << lane)) != 0);
                BOOL connects_to_next = next_visible_commit >= 0 && ((state->commits[next_visible_commit].active_lanes & (1u << lane)) != 0);
                HPEN pen = CreatePen(PS_SOLID, 2, log_lane_color(lane));
                HGDIOBJ old_pen = pen ? SelectObject(dc, pen) : NULL;
                if (lane_active) {
                    if ((entry->merge_lanes & (1u << lane)) != 0) {
                        int graph_x = content_left + 18 + entry->graph_lane * 18;
                        if (connects_from_previous) {
                            MoveToEx(dc, x, rr.top, NULL);
                            LineTo(dc, x, mid_y);
                        }
                        MoveToEx(dc, x, mid_y, NULL);
                        LineTo(dc, graph_x, mid_y);
                    } else {
                        if (connects_from_previous) {
                            MoveToEx(dc, x, rr.top, NULL);
                            LineTo(dc, x, mid_y);
                        }
                        if (connects_to_next) {
                            MoveToEx(dc, x, mid_y, NULL);
                            LineTo(dc, x, rr.bottom);
                        }
                    }
                }
                if (old_pen) SelectObject(dc, old_pen);
                if (pen) DeleteObject(pen);
            }
            {
                int x = content_left + 18 + entry->graph_lane * 18;
                int node_y = rr.top + (row_h / 2);
                HBRUSH circle = CreateSolidBrush(log_lane_color(entry->graph_lane));
                HPEN circle_pen = CreatePen(PS_SOLID, 1, log_lane_color(entry->graph_lane));
                HGDIOBJ old_brush = circle ? SelectObject(dc, circle) : NULL;
                HGDIOBJ old_circle_pen = circle_pen ? SelectObject(dc, circle_pen) : NULL;
                Ellipse(dc, x - 4, node_y - 4, x + 5, node_y + 5);
                if (old_circle_pen) SelectObject(dc, old_circle_pen);
                if (old_brush) SelectObject(dc, old_brush);
                if (circle_pen) DeleteObject(circle_pen);
                if (circle) DeleteObject(circle);
            }

            {
                RECT message_rect = { content_left + state->graph_width + 8, rr.top, content_left + state->graph_width + state->message_width - 8, rr.bottom };
                RECT time_rect = { content_left + state->graph_width + state->message_width + 8, rr.top, content_left + state->graph_width + state->message_width + state->time_width - 8, rr.bottom };
                RECT date_rect = { content_left + state->graph_width + state->message_width + state->time_width + 8, rr.top, content_left + state->graph_width + state->message_width + state->time_width + state->date_width - 8, rr.bottom };
                RECT author_rect = { content_left + state->graph_width + state->message_width + state->time_width + state->date_width + 8, rr.top, min(client.right - 8, content_left + total_width - 8), rr.bottom };
                SetTextColor(dc, g_commit_muted_text_color);
                draw_log_ref_pills(state, dc, entry->refs, &message_rect);
                SetTextColor(dc, log_entry_message_color(state, entry));
                SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
                DrawTextW(dc, entry->subject, -1, &message_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                SetTextColor(dc, g_commit_muted_text_color);
                SelectObject(dc, g_ui_small_font ? g_ui_small_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)));
                SetTextColor(dc, row_selected
                                     ? log_metadata_text_color(g_commit_tertiary_text_color, TRUE)
                                     : blend_color(g_commit_tertiary_text_color, row_surface, 60));
                DrawTextW(dc, entry->author, -1, &author_rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                draw_log_date_text(dc, entry->date, &date_rect, row_selected);
                draw_log_time_text(dc, entry->time, &time_rect, row_selected);
            }

            if (divider) {
                RECT line = { 0, rr.bottom - 1, client.right, rr.bottom };
                FillRect(dc, &line, divider);
            }
        }
        previous_visible_commit = i;
        content_y += row_h;
        ++visible_index;
    }
    if (divider) {
        DeleteObject(divider);
    }
    if (header_brush) {
        DeleteObject(header_brush);
    }
}

/* Every commit brings its own file list, so the changes view starts at the top instead of
   inheriting the scroll offset left behind by the commit that was selected before. */
static void log_changes_view_reset_scroll(LogWindowState* state) {
    HWND list;

    if (!state || !state->changes_state) {
        return;
    }
    list = state->changes_state->file_list;
    if (!list) {
        return;
    }
    SetScrollPos(list, SB_VERT, 0, TRUE);
    SetScrollPos(list, SB_HORZ, 0, TRUE);
    state->changes_state->horizontal_scroll = 0;
}

/* Once the file rows are in place the changes pane can settle back to the height the user
   chose. This runs for every finished load, including a commit with nothing to show, so the
   pane never keeps whatever size the loading step happened to leave behind. */
static void finish_log_changes_load(LogWindowState* state) {
    if (!state) {
        return;
    }
    layout_log_window(state);
    if (state->changes_state && state->changes_state->file_list) {
        commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
        InvalidateRect(state->changes_state->file_list, NULL, TRUE);
    }
}

static void show_log_changes_loading(LogWindowState* state, int index, const wchar_t* text) {
    CommitWindowState* changes;
    int row;

    if (!state || !state->changes_state) {
        return;
    }

    changes = state->changes_state;
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    log_changes_view_reset_scroll(state);
    changes->has_synthetic_headers = FALSE;
    if (index >= 0 && state->commits && (size_t)index < state->commit_count) {
        StringCchCopyW(changes->history_commit_hash, ARRAYSIZE(changes->history_commit_hash), state->commits[index].hash);
    } else {
        changes->history_commit_hash[0] = L'\0';
    }

    row = commit_list_insert_row(changes, text ? text : L"Loading...", 0);
    if (row >= 0) {
        commit_list_set_text(changes, row, 2, L"");
    }
    changes->suppress_file_list_invalidate = FALSE;
    if (changes->file_list) {
        commit_changes_view_sync_scrollbar(changes->file_list, changes);
        InvalidateRect(changes->file_list, NULL, TRUE);
    }
}

static void set_log_selected_index(LogWindowState* state, int index) {
    if (!state || (index != -2 && (index < 0 || (size_t)index >= state->commit_count))) {
        return;
    }
    state->selected_index = index;
    state->pending_log_changes_index = index;
    if (index == -2) {
        if (state->changes_state) {
            state->changes_state->read_only_history = FALSE;
            state->changes_state->history_commit_hash[0] = L'\0';
        }
    } else {
        if (state->changes_state) {
            state->changes_state->read_only_history = TRUE;
        }
    }
    show_log_changes_loading(state, index, index == -2 ? L"Loading working tree..." : L"Loading...");
    layout_log_window(state);
    if (state->list) {
        InvalidateRect(state->list, NULL, FALSE);
        UpdateWindow(state->list);
    }
    if (state->changes_state && state->changes_state->file_list) {
        UpdateWindow(state->changes_state->file_list);
    }
    PostMessageW(state->hwnd, LOG_MSG_LOAD_CHANGES, (WPARAM)index, 0);
}

static void set_log_selected_index_lightweight(LogWindowState* state, int index) {
    if (!state || (index != -2 && (index < 0 || (size_t)index >= state->commit_count))) {
        return;
    }
    if (state->selected_index == index) {
        return;
    }
    if (index == -2) {
        state->selected_index = index;
        if (state->changes_state) {
            state->changes_state->read_only_history = FALSE;
            state->changes_state->history_commit_hash[0] = L'\0';
        }
    } else {
        state->selected_index = index;
        if (state->changes_state) {
            state->changes_state->read_only_history = TRUE;
            if (index >= 0 && (size_t)index < state->commit_count) {
                StringCchCopyW(state->changes_state->history_commit_hash, ARRAYSIZE(state->changes_state->history_commit_hash), state->commits[index].hash);
            }
        }
    }
    if (state->list) {
        InvalidateRect(state->list, NULL, FALSE);
    }
}

static int log_hit_test(HWND hwnd, LogWindowState* state, int x, int y) {
    int content_y;
    (void)hwnd;
    if (!state) {
        return -1;
    }
    if (y < log_header_height()) {
        return -1;
    }
    x += state->horizontal_scroll;
    content_y = y - log_header_height() + state->log_scroll;
    if (log_working_tree_row_visible(state)) {
        if (content_y < log_working_tree_row_height()) {
            return -2;
        }
        content_y -= log_working_tree_row_height();
    }

    {
        size_t i;
        int row_top = 0;
        int row_h = log_row_height();
        BOOL graph_hit = (x >= 0 && x < state->graph_width);
        int best_index = -1;
        int best_distance = 0x7fffffff;

        for (i = 0; i < state->commit_count; ++i) {
            int distance;
            if (!log_commit_matches_filter(state, &state->commits[i])) {
                continue;
            }
            if (!graph_hit && content_y >= row_top && content_y < row_top + row_h) {
                return (int)i;
            }
            if (graph_hit) {
                int center_y = row_top + (row_h / 2);
                distance = abs(content_y - center_y);
                if (distance < best_distance) {
                    best_distance = distance;
                    best_index = (int)i;
                }
            }
            row_top += row_h;
        }

        if (graph_hit && best_index >= 0 && best_distance <= row_h / 2) {
            return best_index;
        }
    }

    return -1;
}

static LRESULT CALLBACK log_graph_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    LogWindowState* state = (LogWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            RECT client;
            HDC mem_dc;
            HGDIOBJ old_bitmap;
            int width;
            int height;
            GetClientRect(hwnd, &client);
            width = max(1, client.right - client.left);
            height = max(1, client.bottom - client.top);
            mem_dc = CreateCompatibleDC(dc);
            if (state && (!state->back_bitmap || state->back_width != width || state->back_height != height)) {
                if (state->back_bitmap) {
                    DeleteObject(state->back_bitmap);
                    state->back_bitmap = NULL;
                }
                state->back_bitmap = CreateCompatibleBitmap(dc, width, height);
                state->back_width = state->back_bitmap ? width : 0;
                state->back_height = state->back_bitmap ? height : 0;
            }
            if (mem_dc && state && state->back_bitmap) {
                old_bitmap = SelectObject(mem_dc, state->back_bitmap);
                paint_log_graph_view(hwnd, state, mem_dc);
                BitBlt(dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
                if (old_bitmap) {
                    SelectObject(mem_dc, old_bitmap);
                }
            } else {
                paint_log_graph_view(hwnd, state, dc);
            }
            if (mem_dc) {
                DeleteDC(mem_dc);
            }
            EndPaint(hwnd, &ps);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->resizing_column >= 0 || log_header_hit_divider(state, pt.x, pt.y) >= 0) {
                SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state) {
            int divider = log_header_hit_divider(state, GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param));
            int row;
            SetFocus(hwnd);
            if (divider >= 0) {
                ensure_log_column_widths(state);
                state->resizing_column = divider;
                state->resize_origin_x = GET_X_LPARAM(l_param);
                if (divider == 0) state->resize_origin_width = state->graph_width;
                else if (divider == 1) state->resize_origin_width = state->message_width;
                else if (divider == 2) state->resize_origin_width = state->time_width;
                else if (divider == 3) state->resize_origin_width = state->date_width;
                else state->resize_origin_width = state->author_width;
                SetCapture(hwnd);
                return 0;
            }
            row = log_hit_test(hwnd, state, GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param));
            if (row == -2 || row >= 0) {
                set_log_selected_index(state, row);
            }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (state && state->resizing_column >= 0 && GetCapture() == hwnd) {
            int dx = GET_X_LPARAM(l_param) - state->resize_origin_x;
            int width = state->resize_origin_width + dx;
            if (width < 60) {
                width = 60;
            }
            if (state->resizing_column == 1 && width < 160) {
                width = 160;
            }
            if (state->resizing_column == 3 && width < 96) {
                width = 96;
            }
            if (state->resizing_column == 2 && width < 56) {
                width = 56;
            }
            if (state->resizing_column == 0) {
                state->graph_width = width;
            } else if (state->resizing_column == 1) {
                state->message_width = width;
            } else if (state->resizing_column == 2) {
                state->time_width = width;
            } else if (state->resizing_column == 3) {
                state->date_width = width;
            } else {
                state->author_width = width;
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (state && log_header_hit_divider(state, GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param)) >= 0) {
            SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
        }
        return 0;
    case WM_LBUTTONUP:
        if (state && state->resizing_column >= 0) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            state->resizing_column = -1;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        break;
    case WM_CONTEXTMENU:
        if (state) {
            POINT pt;
            pt.x = GET_X_LPARAM(l_param);
            pt.y = GET_Y_LPARAM(l_param);
            if (pt.x == -1 && pt.y == -1) {
                RECT rect;
                GetWindowRect(hwnd, &rect);
                pt.x = rect.left + 24;
                pt.y = rect.top + 24;
            } else {
                int row;
                ScreenToClient(hwnd, &pt);
                row = log_hit_test(hwnd, state, pt.x, pt.y);
                if (row == -2 || row >= 0) {
                    set_log_selected_index_lightweight(state, row);
                }
                ClientToScreen(hwnd, &pt);
            }
            show_log_context_menu(state, pt.x, pt.y);
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (state) {
            int max_scroll = log_sync_scrollbar(hwnd, state);
            state->log_scroll -= (GET_WHEEL_DELTA_WPARAM(w_param) / 120) * log_row_height() * 3;
            if (state->log_scroll < 0) state->log_scroll = 0;
            if (state->log_scroll > max_scroll) state->log_scroll = max_scroll;
            SetScrollPos(hwnd, SB_VERT, state->log_scroll, FALSE);
            RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_NOERASE | RDW_UPDATENOW);
        }
        return 0;
    case WM_VSCROLL:
        if (state) {
            SCROLLINFO si;
            int max_scroll = log_sync_scrollbar(hwnd, state);
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_VERT, &si);
            switch (LOWORD(w_param)) {
            case SB_LINEUP: state->log_scroll -= log_row_height(); break;
            case SB_LINEDOWN: state->log_scroll += log_row_height(); break;
            case SB_PAGEUP: state->log_scroll -= (int)si.nPage; break;
            case SB_PAGEDOWN: state->log_scroll += (int)si.nPage; break;
            case SB_THUMBTRACK: state->log_scroll = si.nTrackPos; break;
            case SB_TOP: state->log_scroll = 0; break;
            case SB_BOTTOM: state->log_scroll = max_scroll; break;
            }
            if (state->log_scroll < 0) state->log_scroll = 0;
            if (state->log_scroll > max_scroll) state->log_scroll = max_scroll;
            SetScrollPos(hwnd, SB_VERT, state->log_scroll, FALSE);
            RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_NOERASE | RDW_UPDATENOW);
        }
        return 0;
    case WM_HSCROLL:
        if (state) {
            SCROLLINFO si;
            RECT client;
            int total_width;
            int max_hscroll;
            int scroll;
            int line = 24;
            int page;
            log_sync_scrollbar(hwnd, state);
            GetClientRect(hwnd, &client);
            total_width = log_total_column_width(state);
            max_hscroll = max(0, total_width - (client.right - client.left));
            ZeroMemory(&si, sizeof(si));
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hwnd, SB_HORZ, &si);
            scroll = si.nPos;
            page = (si.nPage > 0) ? (int)si.nPage : 120;
            switch (LOWORD(w_param)) {
            case SB_LEFT: scroll = 0; break;
            case SB_RIGHT: scroll = max_hscroll; break;
            case SB_LINELEFT: scroll -= line; break;
            case SB_LINERIGHT: scroll += line; break;
            case SB_PAGELEFT: scroll -= page; break;
            case SB_PAGERIGHT: scroll += page; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                scroll = si.nTrackPos;
                break;
            default:
                return 0;
            }
            if (scroll < 0) scroll = 0;
            if (scroll > max_hscroll) scroll = max_hscroll;
            state->horizontal_scroll = scroll;
            SetScrollPos(hwnd, SB_HORZ, scroll, TRUE);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (state && w_param == VK_ESCAPE) {
            DestroyWindow(state->hwnd);
            return 0;
        }
        if (state && w_param == VK_F5) {
            load_log_entries(state);
            return 0;
        }
        if (state && log_visible_commit_count(state) > 0) {
            int visible = log_commit_to_visible_index(state, state->selected_index);
            int visible_count = log_visible_commit_count(state);
            int next_visible;
            if (visible < 0) {
                visible = 0;
            }
            next_visible = visible;
            if (w_param == VK_UP) --next_visible;
            else if (w_param == VK_DOWN) ++next_visible;
            else if (w_param == VK_HOME) next_visible = 0;
            else if (w_param == VK_END) next_visible = visible_count - 1;
            else return 0;
            if (next_visible < 0) next_visible = 0;
            if (next_visible >= visible_count) next_visible = visible_count - 1;
            set_log_selected_index(state, log_visible_to_commit_index(state, next_visible));
        }
        return 0;
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL register_log_graph_view_class(void) {
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = log_graph_view_proc;
    wc.style = CS_OWNDC;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeLogGraphView";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    if (RegisterClassW(&wc)) {
        return TRUE;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

static const wchar_t* history_change_status_text(const wchar_t* code) {
    if (!code || !code[0]) return L"EDIT";
    if (code[0] == L'A') return L"ADD";
    if (code[0] == L'D') return L"DEL";
    if (code[0] == L'R') return L"EDIT";
    if (code[0] == L'C') return L"ADD";
    return L"EDIT";
}

static int __cdecl history_numstat_entry_compare_qsort(const void* left_ptr, const void* right_ptr) {
    const HistoryNumstatEntry* left = (const HistoryNumstatEntry*)left_ptr;
    const HistoryNumstatEntry* right = (const HistoryNumstatEntry*)right_ptr;
    return _wcsicmp(left->path, right->path);
}

static BOOL parse_history_numstat_entries(wchar_t* numstat_output, HistoryNumstatEntry** entries_out, size_t* count_out) {
    HistoryNumstatEntry* entries = NULL;
    size_t count = 0;
    size_t capacity = 0;
    wchar_t* line;
    wchar_t* context;

    if (entries_out) {
        *entries_out = NULL;
    }
    if (count_out) {
        *count_out = 0;
    }
    if (!numstat_output || !entries_out || !count_out) {
        return FALSE;
    }

    line = wcstok_s(numstat_output, L"\r\n", &context);
    while (line) {
        wchar_t* first_tab = wcschr(line, L'\t');
        wchar_t* second_tab = first_tab ? wcschr(first_tab + 1, L'\t') : NULL;
        if (first_tab && second_tab) {
            HistoryNumstatEntry* next;
            if (count == capacity) {
                size_t next_capacity = capacity ? capacity * 2 : 128;
                next = (HistoryNumstatEntry*)realloc(entries, next_capacity * sizeof(HistoryNumstatEntry));
                if (!next) {
                    free(entries);
                    return FALSE;
                }
                entries = next;
                capacity = next_capacity;
            }
            *first_tab = L'\0';
            *second_tab = L'\0';
            StringCchCopyW(entries[count].added, ARRAYSIZE(entries[count].added), line);
            StringCchCopyW(entries[count].removed, ARRAYSIZE(entries[count].removed), first_tab + 1);
            StringCchCopyW(entries[count].path, ARRAYSIZE(entries[count].path), second_tab + 1);
            ++count;
        }
        line = wcstok_s(NULL, L"\r\n", &context);
    }

    if (count > 1) {
        qsort(entries, count, sizeof(HistoryNumstatEntry), history_numstat_entry_compare_qsort);
    }
    *entries_out = entries;
    *count_out = count;
    return TRUE;
}

static BOOL find_history_numstat_entry(const HistoryNumstatEntry* entries, size_t count, const wchar_t* path, wchar_t* added, size_t added_count, wchar_t* removed, size_t removed_count) {
    size_t lo = 0;
    size_t hi = count;
    size_t i;

    StringCchCopyW(added, added_count, L"");
    StringCchCopyW(removed, removed_count, L"");
    if (!entries || !path || !path[0]) {
        return FALSE;
    }

    while (lo < hi) {
        size_t mid = lo + ((hi - lo) / 2);
        int cmp = _wcsicmp(entries[mid].path, path);
        if (cmp == 0) {
            StringCchCopyW(added, added_count, entries[mid].added);
            StringCchCopyW(removed, removed_count, wcscmp(entries[mid].removed, L"0") == 0 ? L"" : entries[mid].removed);
            return TRUE;
        }
        if (cmp < 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    for (i = 0; i < count; ++i) {
        if (wcsstr(entries[i].path, path) != NULL) {
            StringCchCopyW(added, added_count, entries[i].added);
            StringCchCopyW(removed, removed_count, wcscmp(entries[i].removed, L"0") == 0 ? L"" : entries[i].removed);
            return TRUE;
        }
    }
    return FALSE;
}

static void load_visible_history_numstats(CommitWindowState* state, HWND hwnd) {
    RECT client;
    int row_h;
    int scroll;
    int y;
    int i;
    int row_indices[96];
    int row_count = 0;
    wchar_t args[8192];
    wchar_t quoted_path[4096];
    wchar_t* output = NULL;
    HistoryNumstatEntry* entries = NULL;
    size_t entry_count = 0;
    DWORD exit_code = 0;

    if (!state || !hwnd || !state->read_only_history || !state->history_commit_hash[0]) {
        return;
    }

    GetClientRect(hwnd, &client);
    row_h = commit_changes_row_height(state);
    scroll = GetScrollPos(hwnd, SB_VERT);
    y = -scroll;

    for (i = 0; i < (int)state->row_count && row_count < (int)ARRAYSIZE(row_indices); ++i) {
        CommitListRow* row = &state->rows[i];
        RECT rr;
        const wchar_t* path;
        if (commit_row_hidden_by_collapse(state, i)) {
            continue;
        }
        rr.left = 0;
        rr.top = y;
        rr.right = client.right;
        rr.bottom = y + row_h;
        if (rr.bottom >= -row_h && rr.top <= client.bottom + row_h
            && !row->history_stats_loaded
            && !row->is_folder_row
            && (path = commit_item_path_param(state, i)) != NULL
            && path[0]) {
            row_indices[row_count++] = i;
        }
        y += row_h;
    }

    if (row_count == 0) {
        return;
    }

    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show --pretty=format: --numstat --find-renames %s --", state->history_commit_hash))) {
        return;
    }

    for (i = 0; i < row_count; ++i) {
        const wchar_t* path = commit_item_path_param(state, row_indices[i]);
        size_t current_len;
        size_t quoted_len;
        if (!path || !quote_argument(path, quoted_path, ARRAYSIZE(quoted_path))) {
            continue;
        }
        current_len = wcslen(args);
        quoted_len = wcslen(quoted_path);
        if (current_len + quoted_len + 2 >= ARRAYSIZE(args)) {
            row_count = i;
            break;
        }
        StringCchCatW(args, ARRAYSIZE(args), L" ");
        StringCchCatW(args, ARRAYSIZE(args), quoted_path);
    }

    if (row_count == 0) {
        return;
    }

    if (run_git_capture(state->repo_path, args, &output, &exit_code) && exit_code == 0 && output) {
        parse_history_numstat_entries(output, &entries, &entry_count);
    }

    for (i = 0; i < row_count; ++i) {
        int row_index = row_indices[i];
        CommitListRow* row = commit_list_row_at(state, row_index);
        const wchar_t* path = commit_item_path_param(state, row_index);
        wchar_t added[32];
        wchar_t removed[32];
        if (!row || !path) {
            continue;
        }
        if (find_history_numstat_entry(entries, entry_count, path, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed))) {
            commit_list_set_text(state, row_index, 3, added);
            commit_list_set_text(state, row_index, 4, removed);
        } else {
            commit_list_set_text(state, row_index, 3, L"");
            commit_list_set_text(state, row_index, 4, L"");
        }
        row->history_stats_loaded = TRUE;
        commit_changes_view_invalidate_actual_row(hwnd, state, row_index);
    }

    free(entries);
    free(output);
    UpdateWindow(hwnd);
}

/* Collects the file list and per-file stats for one commit exactly the way the
   Show Log changes pane does, so the benchmark harness measures the real path. */
static BOOL collect_commit_history_entries(
    const wchar_t* repo_path,
    const wchar_t* commit_hash,
    BOOL include_numstats,
    CommitStatusEntry** entries_out,
    size_t* entry_count_out) {
    wchar_t args[512];
    wchar_t* status_output = NULL;
    wchar_t* line;
    wchar_t* context;
    DWORD exit_code;
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;
    size_t entry_capacity = 0;
    size_t entry_index;

    if (entries_out) {
        *entries_out = NULL;
    }
    if (entry_count_out) {
        *entry_count_out = 0;
    }
    if (!repo_path || !commit_hash || !commit_hash[0] || !entries_out || !entry_count_out) {
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show --pretty=format: --name-status --find-renames %s", commit_hash))) {
        return FALSE;
    }
    if (!run_git_capture(repo_path, args, &status_output, &exit_code) || exit_code != 0 || !status_output) {
        free(status_output);
        return FALSE;
    }

    line = wcstok_s(status_output, L"\r\n", &context);
    while (line) {
        wchar_t* first_tab = wcschr(line, L'\t');
        if (first_tab) {
            wchar_t code[16];
            wchar_t* path;
            wchar_t normalized_path[2048];
            *first_tab = L'\0';
            StringCchCopyW(code, ARRAYSIZE(code), line);
            path = first_tab + 1;
            if (code[0] == L'R' || code[0] == L'C') {
                wchar_t* second_tab = wcschr(path, L'\t');
                if (second_tab) {
                    path = second_tab + 1;
                }
            }
            if (!unquote_git_status_path(path, normalized_path, ARRAYSIZE(normalized_path))) {
                line = wcstok_s(NULL, L"\r\n", &context);
                continue;
            }
            normalize_commit_pathspec(normalized_path, ARRAYSIZE(normalized_path));
            if (normalized_path[0]) {
                if (entry_count == entry_capacity) {
                    size_t next_capacity = entry_capacity ? entry_capacity * 2 : 128;
                    CommitStatusEntry* next_entries = (CommitStatusEntry*)realloc(entries, next_capacity * sizeof(CommitStatusEntry));
                    if (!next_entries) {
                        break;
                    }
                    entries = next_entries;
                    entry_capacity = next_capacity;
                }
                ZeroMemory(&entries[entry_count], sizeof(entries[entry_count]));
                entries[entry_count].code[0] = code[0];
                entries[entry_count].code[1] = L'\0';
                StringCchCopyW(entries[entry_count].path, ARRAYSIZE(entries[entry_count].path), normalized_path);
                ++entry_count;
            }
        }
        line = wcstok_s(NULL, L"\r\n", &context);
    }
    free(status_output);

    if (entry_count > 1) {
        qsort(entries, entry_count, sizeof(CommitStatusEntry), commit_status_entry_compare_qsort);
    }

    if (include_numstats && entry_count > 0 && entry_count <= 1000) {
        wchar_t numstat_args[512];
        wchar_t* numstat_output = NULL;
        HistoryNumstatEntry* stat_entries = NULL;
        size_t stat_count = 0;
        DWORD numstat_exit_code = 0;
        if (SUCCEEDED(StringCchPrintfW(numstat_args, ARRAYSIZE(numstat_args), L"show --pretty=format: --numstat --find-renames %s", commit_hash))
            && run_git_capture(repo_path, numstat_args, &numstat_output, &numstat_exit_code)
            && numstat_exit_code == 0
            && numstat_output) {
            parse_history_numstat_entries(numstat_output, &stat_entries, &stat_count);
        }
        for (entry_index = 0; entry_index < entry_count; ++entry_index) {
            wchar_t added[32];
            wchar_t removed[32];
            if (find_history_numstat_entry(stat_entries, stat_count, entries[entry_index].path, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed))) {
                if (wcscmp(added, L"0") == 0) {
                    StringCchCopyW(added, ARRAYSIZE(added), L"");
                }
                if (wcscmp(removed, L"0") == 0) {
                    StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                }
                StringCchCopyW(entries[entry_index].added_text, ARRAYSIZE(entries[entry_index].added_text), added);
                StringCchCopyW(entries[entry_index].removed_text, ARRAYSIZE(entries[entry_index].removed_text), removed);
                entries[entry_index].added_lines = parse_commit_stat_cell(added);
                entries[entry_index].removed_lines = parse_commit_stat_cell(removed);
                entries[entry_index].binary = (wcscmp(added, L"-") == 0 || wcscmp(removed, L"-") == 0);
            }
        }
        free(stat_entries);
        free(numstat_output);
    }

    *entries_out = entries;
    *entry_count_out = entry_count;
    return TRUE;
}

static void load_log_commit_changes(LogWindowState* state, int index) {
    CommitWindowState* changes;
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;

    if (!state || !state->changes_state || index < 0 || (size_t)index >= state->commit_count) {
        return;
    }
    changes = state->changes_state;
    changes->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(changes);
    log_changes_view_reset_scroll(state);
    changes->has_synthetic_headers = FALSE;
    StringCchCopyW(changes->history_commit_hash, ARRAYSIZE(changes->history_commit_hash), state->commits[index].hash);

    if (!collect_commit_history_entries(state->repo_path, state->commits[index].hash, FALSE, &entries, &entry_count)) {
        int row = commit_list_insert_row(changes, L"Unable to load commit changes.", 0);
        if (row >= 0) {
            commit_list_set_text(changes, row, 2, L"");
        }
        changes->suppress_file_list_invalidate = FALSE;
        finish_log_changes_load(state);
        return;
    }

    render_commit_entries(changes, entries, entry_count, COMMIT_ENTRY_RENDER_HISTORY, FALSE, NULL, NULL, NULL);

    if (entry_count == 0) {
        int row = commit_list_insert_row(changes, L"No file changes.", 0);
        if (row >= 0) {
            commit_list_set_text(changes, row, 2, L"");
        }
    }
    free(entries);
    changes->suppress_file_list_invalidate = FALSE;
    finish_log_changes_load(state);
    if (entry_count > 0) {
        PostMessageW(changes->file_list, CHV_MSG_LOAD_VISIBLE_STATS, 0, 0);
    }
}

static void load_log_entries(LogWindowState* state) {
    wchar_t* output;
    DWORD exit_code;
    BOOL has_log_output;

    if (!state) {
        return;
    }

    SetWindowTextW(state->path_label, L"Loading...");
    if (state->changes_state) {
        clear_commit_file_rows(state->changes_state);
    }

    output = NULL;
    exit_code = 0;
    has_log_output = FALSE;
    refresh_log_current_branch(state);
    refresh_log_working_tree_state(state);
    if (!run_git_capture(state->repo_path, L"log --all --date=short --decorate=full --parents --pretty=format:%H%x1fp:%P%x1f%an%x1f%ad%x1f%aI%x1fr:%D%x1f%s -n 300", &output, &exit_code)) {
        SetWindowTextW(state->path_label, L"Unable to run git log.");
        return;
    }

    if (exit_code != 0 && !state->has_working_tree_changes) {
        SetWindowTextW(state->path_label, output ? output : L"git log failed.");
        free(output);
        return;
    }

    if (exit_code == 0 && output && output[0]) {
        if (!parse_log_output(state, output)) {
            free(output);
            SetWindowTextW(state->path_label, L"Unable to parse log output.");
            return;
        }
        has_log_output = TRUE;
    }

    free(output);
    if (has_log_output) {
        assign_log_graph_lanes(state);
    }
    SetWindowTextW(state->path_label, state->repo_path);

    if (state->has_working_tree_changes) {
        set_log_selected_index(state, -2);
    } else if (state->commit_count > 0) {
        set_log_selected_index(state, 0);
    } else {
        SetWindowTextW(state->path_label, L"No commits found.");
    }
    log_sync_scrollbar(state->list, state);
    InvalidateRect(state->list, NULL, TRUE);
}

#define GITPRIME_LAYOUT_REG_KEY L"Software\\gitPrime\\Layout"
#define GITPRIME_COMMIT_MESSAGE_HEIGHT_VALUE L"CommitMessageHeight"
#define GITPRIME_LOG_CHANGES_HEIGHT_VALUE L"ShowLogChangesHeight"

static int clamp_commit_message_height_for_window(int requested, int window_height) {
    int minimum = 120;
    int maximum;

    if (window_height < 550) {
        window_height = 550;
    }
    maximum = window_height - 300;
    if (maximum < minimum) {
        maximum = minimum;
    }
    if (requested < minimum) {
        return minimum;
    }
    if (requested > maximum) {
        return maximum;
    }
    return requested;
}

static int clamp_log_changes_height_for_window(int requested, int window_height) {
    int minimum = 180;
    int maximum = window_height - 220;

    if (maximum < minimum) {
        maximum = minimum;
    }
    if (requested < minimum) {
        return minimum;
    }
    if (requested > maximum) {
        return maximum;
    }
    return requested;
}

static int read_layout_int(const wchar_t* name, int fallback, int minimum, int maximum) {
    DWORD value;
    int result;

    if (!read_registry_dword(HKEY_CURRENT_USER, GITPRIME_LAYOUT_REG_KEY, name, &value)) {
        result = fallback;
    } else if (value > (DWORD)INT_MAX) {
        result = fallback;
    } else {
        result = (int)value;
    }
    if (result < minimum) {
        return minimum;
    }
    if (result > maximum) {
        return maximum;
    }
    return result;
}

static void write_layout_int(const wchar_t* name, int value) {
    if (value < 0) {
        value = 0;
    }
    write_registry_dword(HKEY_CURRENT_USER, GITPRIME_LAYOUT_REG_KEY, name, (DWORD)value);
}

static BOOL map_child_rect_to_parent(HWND parent, HWND child, RECT* rect) {
    if (!parent || !child || !rect || !GetWindowRect(child, rect)) {
        return FALSE;
    }
    MapWindowPoints(NULL, parent, (POINT*)rect, 2);
    return TRUE;
}

static BOOL log_splitter_hit_test(LogWindowState* state, int y) {
    RECT top_rect;
    RECT bottom_rect;

    if (!state || !state->hwnd || !state->list || !state->changes_group) {
        return FALSE;
    }
    if (!map_child_rect_to_parent(state->hwnd, state->list, &top_rect)
        || !map_child_rect_to_parent(state->hwnd, state->changes_group, &bottom_rect)) {
        return FALSE;
    }
    return y >= top_rect.bottom - 4 && y <= bottom_rect.top + 4;
}

static void layout_log_window(LogWindowState* state) {
    RECT client;
    int width;
    int height;
    int header_height = 26;
    int button_width = 76;
    int gap = 8;
    int filter_width;
    int filter_x;
    int changes_height;
    int changes_header_height;

    GetClientRect(state->hwnd, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    if (state->changes_height <= 0) {
        int default_changes_height = max(180, height / 3);
        int max_changes_height = max(180, height - 220);
        state->changes_height = read_layout_int(GITPRIME_LOG_CHANGES_HEIGHT_VALUE, default_changes_height, 180, max_changes_height);
    }
    state->changes_height = clamp_log_changes_height_for_window(state->changes_height, height);
    /* The pane always keeps the height the user gave it. Selecting a log entry (whether it
       loads rows, reports a failure, or has nothing to show) leaves the pane and its header
       exactly where they were, so the window never resizes under the pointer. */
    changes_height = state->changes_height;
    changes_header_height = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_HEIGHT, 0, 0) : 30;

    filter_width = min(300, max(170, width / 4));
    filter_x = width - button_width - filter_width - (gap * 3);
    MoveWindow(state->path_label, gap, gap, max(120, filter_x - (gap * 2)), header_height, TRUE);
    MoveWindow(state->filter_icon, filter_x, gap + 3, 24, header_height - 6, TRUE);
    MoveWindow(state->filters, filter_x + 24, gap + 1, filter_width - 24, header_height - 2, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, IDC_LOG_REFRESH), width - button_width - gap, gap, button_width, header_height, TRUE);
    MoveWindow(state->list, gap, header_height + (gap * 2), width - (gap * 2), height - changes_height - header_height - (gap * 4), TRUE);
    MoveWindow(state->changes_group, gap, height - changes_height - gap, width - (gap * 2), changes_height, TRUE);
    ShowWindow(state->changes_header, SW_SHOWNA);
    MoveWindow(state->changes_header, gap + 10, height - changes_height + 18, width - (gap * 2) - 20, changes_header_height, TRUE);
    if (state->changes_state) {
        int view_y = height - changes_height + 18 + changes_header_height;
        MoveWindow(state->changes_state->file_list, gap + 10, view_y, width - (gap * 2) - 20, height - gap - view_y - 10, TRUE);
        commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
    }
    log_sync_scrollbar(state->list, state);
}

/* These window procs intercept WM_NCCREATE, which is where the default proc stores CREATESTRUCT's
   caption. Without handing the title over, the frame keeps an empty caption. */
static BOOL apply_creation_window_title(HWND hwnd, LPARAM l_param) {
    const CREATESTRUCTW* create = (const CREATESTRUCTW*)l_param;

    if (create && create->lpszName && create->lpszName[0]) {
        SetWindowTextW(hwnd, create->lpszName);
    }
    return TRUE;
}

static LRESULT CALLBACK log_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    LogWindowState* state = (LogWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE: {
        ChangesHeaderColumn columns[CHV_MAX_COLUMNS] = {
            { 360, L"Path" },
            { 63, L"Ext" },
            { 77, L"Type" },
            { 113, L"Added" },
            { 109, L"Deleted" }
        };

        state = (LogWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        state->selected_index = -1;
        state->pending_log_changes_index = -1;
        apply_native_dark_mode(hwnd);
        if (!g_commit_background_brush) {
            g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
        }
        if (!g_commit_edit_brush) {
            g_commit_edit_brush = CreateSolidBrush(g_commit_panel_color);
        }
        if (!g_commit_filter_idle_brush) {
            g_commit_filter_idle_brush = CreateSolidBrush(g_commit_filter_idle_color);
        }
        register_commit_toggle_button_class();
        register_log_graph_view_class();
        state->resizing_column = -1;
        ensure_log_column_widths(state);

        state->path_label = CreateWindowExW(0, WC_STATICW, state->repo_path, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_PATH, g_instance, NULL);
        state->filter_icon = CreateWindowExW(0, WC_STATICW, L"\x2315", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_FILTER_ICON, g_instance, NULL);
        state->filters = CreateWindowExW(0, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_FILTERS, g_instance, NULL);
        state->list = CreateWindowExW(0, L"gitPrimeLogGraphView", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_LIST, g_instance, state);
        state->changes_group = CreateWindowExW(0, WC_STATICW, L"Changes", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_CHANGES_GROUP, g_instance, NULL);
        state->changes_header = CreateWindowExW(0, L"gitPrimeCommitChangesHeader", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_CHANGES_HEADER, g_instance, NULL);
        state->changes_state = (CommitWindowState*)calloc(1, sizeof(CommitWindowState));
        if (state->changes_state) {
            StringCchCopyW(state->changes_state->repo_path, ARRAYSIZE(state->changes_state->repo_path), state->repo_path);
            state->changes_state->hwnd = hwnd;
            state->changes_state->read_only_history = TRUE;
            state->changes_state->selection_anchor = -1;
            state->changes_state->view_row_height = log_row_height();
            state->changes_state->changes_header = state->changes_header;
            state->changes_state->file_list = CreateWindowExW(0, L"gitPrimeCommitChangesView", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_CHANGES_VIEW, g_instance, state->changes_state);
        }
        CreateWindowExW(0, WC_BUTTONW, L"Refresh", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_LOG_REFRESH, g_instance, NULL);

        SendMessageW(state->changes_header, CHV_MSG_SET_COLUMNS, CHV_MAX_COLUMNS, (LPARAM)columns);

        apply_ui_font(hwnd);
        SendMessageW(state->path_label, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->filter_icon, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->filters, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->changes_group, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(GetDlgItem(hwnd, IDC_LOG_REFRESH), WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        g_commit_filter_edit_prev_proc = (WNDPROC)SetWindowLongPtrW(state->filters, GWLP_WNDPROC, (LONG_PTR)commit_filter_edit_proc);
        apply_dark_theme_to_control(state->filters, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->list, L"DarkMode_Explorer");
        if (state->changes_state) {
            apply_dark_theme_to_control(state->changes_state->file_list, L"DarkMode_Explorer");
        }
        layout_log_window(state);
        PostMessageW(hwnd, LOG_MSG_LOAD_ENTRIES, 0, 0);
        return 0;
    }
    case LOG_MSG_LOAD_ENTRIES:
        if (state) {
            load_log_entries(state);
        }
        return 0;
    case LOG_MSG_LOAD_CHANGES:
        if (state && (int)w_param == state->selected_index && (int)w_param == state->pending_log_changes_index) {
            int index = (int)w_param;
            state->pending_log_changes_index = -1;
            if (index == -2) {
                if (state->changes_state) {
                    refresh_commit_status(state->changes_state);
                    finish_log_changes_load(state);
                }
            } else {
                load_log_commit_changes(state, index);
            }
        }
        return 0;
    case WM_SIZE:
        if (state) {
            layout_log_window(state);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->splitter_drag_active || log_splitter_hit_test(state, pt.y)) {
                SetCursor(LoadCursorW(NULL, IDC_SIZENS));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state && log_splitter_hit_test(state, GET_Y_LPARAM(l_param))) {
            SetFocus(hwnd);
            state->splitter_drag_active = TRUE;
            state->splitter_origin_y = GET_Y_LPARAM(l_param);
            state->splitter_origin_value = state->changes_height;
            SetCapture(hwnd);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->splitter_drag_active && GetCapture() == hwnd) {
            RECT client;
            int dy = GET_Y_LPARAM(l_param) - state->splitter_origin_y;
            GetClientRect(hwnd, &client);
            state->changes_height = clamp_log_changes_height_for_window(state->splitter_origin_value - dy, client.bottom - client.top);
            layout_log_window(state);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && state->splitter_drag_active) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            state->splitter_drag_active = FALSE;
            write_layout_int(GITPRIME_LOG_CHANGES_HEIGHT_VALUE, state->changes_height);
            return 0;
        }
        break;
    case WM_CANCELMODE:
        if (state && state->splitter_drag_active) {
            state->splitter_drag_active = FALSE;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
        }
        break;
    case WM_COMMAND:
        if (LOWORD(w_param) == IDC_LOG_REFRESH && state) {
            load_log_entries(state);
        } else if (LOWORD(w_param) == IDC_LOG_FILTERS && HIWORD(w_param) == EN_CHANGE && state) {
            int visible = log_commit_to_visible_index(state, state->selected_index);
            state->log_scroll = 0;
            if (visible < 0 && log_visible_commit_count(state) > 0) {
                set_log_selected_index(state, log_visible_to_commit_index(state, 0));
            } else if (visible < 0) {
                if (state->changes_state) {
                    clear_commit_file_rows(state->changes_state);
                }
                if (state->list) {
                    log_sync_scrollbar(state->list, state);
                    InvalidateRect(state->list, NULL, FALSE);
                }
            } else if (state->list) {
                log_sync_scrollbar(state->list, state);
                InvalidateRect(state->list, NULL, FALSE);
            }
        }
        return 0;
    case CHV_MSG_ROW_DBLCLICK:
        if (state && state->changes_state) {
            const wchar_t* folder = commit_item_folder_path_param(state->changes_state, (int)w_param);
            if (folder && folder[0]) {
                wchar_t folder_path[2048];
                StringCchCopyW(folder_path, ARRAYSIZE(folder_path), folder);
                toggle_folder_collapsed(state->changes_state, folder_path);
                update_folder_row_marker(state->changes_state, folder_path);
                if (state->changes_state->file_list) {
                    commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
                    InvalidateRect(state->changes_state->file_list, NULL, TRUE);
                    UpdateWindow(state->changes_state->file_list);
                }
            } else {
                open_selected_commit_file_diff(state->changes_state, (int)w_param);
            }
        }
        return 0;
    case CHV_MSG_ENTER_ACTIVATE:
        if (state && state->changes_state) {
            int selected = commit_list_next_selected(state->changes_state, -1);
            if (selected >= 0) {
                open_selected_commit_file_diff(state->changes_state, selected);
            }
        }
        return 0;
    case CHV_MSG_ROW_CLICKED:
        if (state && state->changes_state && (int)l_param == 2) {
            wchar_t folder_path[2048];
            int row = (int)w_param;
            if (row >= 0 && get_synthetic_header_folder_path(state->changes_state, row, folder_path, ARRAYSIZE(folder_path))) {
                toggle_folder_collapsed(state->changes_state, folder_path);
                update_folder_row_marker(state->changes_state, folder_path);
                if (state->changes_state->file_list) {
                    commit_changes_view_sync_scrollbar(state->changes_state->file_list, state->changes_state);
                    InvalidateRect(state->changes_state->file_list, NULL, TRUE);
                    UpdateWindow(state->changes_state->file_list);
                }
            }
        }
        return 0;
    case WM_DRAWITEM:
        draw_dark_button((const DRAWITEMSTRUCT*)l_param);
        return TRUE;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
        {
            HDC dc = (HDC)w_param;
            HWND ctrl = (HWND)l_param;
            SetTextColor(dc, g_commit_text_color);
            if (message == WM_CTLCOLOREDIT && GetFocus() == (HWND)l_param && g_night_input_focus_brush) {
                SetBkColor(dc, NIGHT_HOVER);
                return (LRESULT)g_night_input_focus_brush;
            }
            if (message == WM_CTLCOLOREDIT || (state && ctrl == state->filters)) {
                SetBkColor(dc, g_commit_filter_idle_color);
                return (LRESULT)(g_commit_filter_idle_brush ? g_commit_filter_idle_brush : g_commit_background_brush);
            }
            if (state && ctrl == state->filter_icon) {
                SetTextColor(dc, g_commit_muted_text_color);
            }
            if (state && ctrl == state->path_label) {
                SetTextColor(dc, g_commit_muted_text_color);
            }
            SetBkColor(dc, g_commit_background_color);
            return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        }
    case WM_ERASEBKGND:
        {
            RECT rect;
            GetClientRect(hwnd, &rect);
            FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
            return 1;
        }
    case WM_DESTROY:
        if (state) {
            if (state->splitter_drag_active && GetCapture() == hwnd) {
                ReleaseCapture();
            }
            free_log_state(state);
            free(state);
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL open_repo_diff_patch(HWND owner, const wchar_t* repo_path, const wchar_t* commit_hash) {
    wchar_t args[256];
    wchar_t* output = NULL;
    DWORD exit_code;
    wchar_t temp_path[MAX_PATH];
    wchar_t temp_file[MAX_PATH];

    if (!repo_path || !repo_path[0] || !commit_hash || !commit_hash[0]) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"diff --find-renames %s", commit_hash))) {
        return FALSE;
    }
    if (!run_git_capture(repo_path, args, &output, &exit_code) || exit_code != 0 || !output) {
        free(output);
        return FALSE;
    }
    if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path) || !GetTempFileNameW(temp_path, L"gpd", 0, temp_file)) {
        free(output);
        return FALSE;
    }
    replace_path_extension(temp_file, ARRAYSIZE(temp_file), L".patch");
    if (!write_wide_text_file_utf8(temp_file, output[0] ? output : L"No differences with the working tree.\r\n")) {
        free(output);
        DeleteFileW(temp_file);
        return FALSE;
    }
    free(output);
    return launch_tortoisegitmerge_patch(owner, repo_path, temp_file);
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

static BOOL confirm_selected_log_operation(LogWindowState* state, const wchar_t* action, wchar_t* selected_hash, size_t selected_hash_count) {
    wchar_t short_hash[16];
    wchar_t message[1024];
    CommitEntry* entry;

    if (!state || state->selected_index < 0 || (size_t)state->selected_index >= state->commit_count) {
        return FALSE;
    }
    entry = &state->commits[state->selected_index];
    StringCchCopyW(selected_hash, selected_hash_count, entry->hash);
    StringCchCopyNW(short_hash, ARRAYSIZE(short_hash), entry->hash, 8);
    short_hash[8] = L'\0';
    StringCchPrintfW(message, ARRAYSIZE(message), L"%s\r\n\r\n%s  %s\r\n\r\nThis can change repository history or working tree files.", action, short_hash, entry->subject);
    return MessageBoxW(state->hwnd, message, APP_TITLE, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

/* Builds the log window's context menu for the current selection. Kept apart from the
   tracking call so the smoke test can inspect the same menu the user sees. */
static void build_log_context_menu(LogWindowState* state, HMENU menu) {
    BOOL selected_worktree;
    BOOL selected_commit;
    BOOL selected_commit_has_branch;

    if (!state || !menu) {
        return;
    }
    selected_worktree = (state->selected_index == -2);
    selected_commit = (state->selected_index >= 0 && (size_t)state->selected_index < state->commit_count);
    selected_commit_has_branch = selected_commit && log_commit_has_local_branch(&state->commits[state->selected_index]);

    if (selected_worktree) {
        append_icon_menu_item(menu, ID_LOG_CONTEXT_COMMIT, L"Commit", MF_STRING, get_app_menu_bitmap(&g_menu_commit_bitmap, L"icons\\commit.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_FETCH, L"Fetch", MF_STRING, get_app_menu_bitmap(&g_menu_fetch_bitmap, L"icons\\fetch.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    if (selected_commit_has_branch) {
        append_icon_menu_item(menu, ID_LOG_CONTEXT_PUSH, L"Push", MF_STRING, get_app_menu_bitmap(&g_menu_push_bitmap, L"icons\\push.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_PULL, L"Pull", MF_STRING, get_app_menu_bitmap(&g_menu_pull_bitmap, L"icons\\pull.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_SWITCH, L"Switch...", MF_STRING, get_app_menu_bitmap(&g_menu_switch_bitmap, L"icons\\switch.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_DELETE_BRANCH, L"Delete branch", MF_STRING, get_app_menu_bitmap(&g_menu_reset_bitmap, L"icons\\reset.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    if (selected_commit) {
        append_icon_menu_item(menu, ID_LOG_CONTEXT_COMPARE_WORKTREE, L"Compare with Working Tree", MF_STRING, get_app_menu_bitmap(&g_menu_compare_bitmap, L"icons\\compare.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_RESET_TO, L"Reset here", MF_STRING, get_app_menu_bitmap(&g_menu_reset_bitmap, L"icons\\reset.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_REBASE_ONTO, L"rebase here", MF_STRING, get_app_menu_bitmap(&g_menu_rebase_bitmap, L"icons\\rebase.ico"));
        append_icon_menu_item(menu, ID_LOG_CONTEXT_CREATE_BRANCH, L"Create branch here", MF_STRING, get_app_menu_bitmap(&g_menu_switch_bitmap, L"icons\\switch.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    append_icon_menu_item(menu, ID_LOG_CONTEXT_REFRESH, L"Refresh", MF_STRING, get_app_menu_bitmap(&g_menu_refresh_bitmap, L"icons\\refresh.ico"));
}

static void show_log_context_menu(LogWindowState* state, int x, int y) {
    HMENU menu;
    UINT command;
    BOOL selected_commit;

    if (!state) {
        return;
    }
    menu = CreatePopupMenu();
    if (!menu) {
        return;
    }
    selected_commit = (state->selected_index >= 0 && (size_t)state->selected_index < state->commit_count);
    build_log_context_menu(state, menu);

    SetForegroundWindow(state->hwnd);
    command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, state->hwnd, NULL);
    DestroyMenu(menu);
    PostMessageW(state->hwnd, WM_NULL, 0, 0);

    if (command == ID_LOG_CONTEXT_COMMIT) {
        HWND owner = state->hwnd;
        show_commit_window_owned(state->repo_path, owner);
        if (IsWindow(owner)) {
            LogWindowState* refreshed_state = (LogWindowState*)GetWindowLongPtrW(owner, GWLP_USERDATA);
            if (refreshed_state) {
                load_log_entries(refreshed_state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_PUSH) {
        if (run_git_push_advanced(state->hwnd, state->repo_path)) {
            load_log_entries(state);
        }
    } else if (command == ID_LOG_CONTEXT_FETCH) {
        if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Fetch", L"fetch")) {
            load_log_entries(state);
        }
    } else if (command == ID_LOG_CONTEXT_PULL) {
        if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Pull", L"pull --ff-only")) {
            load_log_entries(state);
        }
    } else if (command == ID_LOG_CONTEXT_SWITCH) {
        if (!launch_tortoisegit_switch_window(state->repo_path)) {
            show_error_message(state->hwnd, L"Switch", L"Unable to launch the switch dialog.");
        }
    } else if (command == ID_LOG_CONTEXT_DELETE_BRANCH) {
        wchar_t branch[256];
        wchar_t quoted_branch[512];
        wchar_t args[768];
        wchar_t message[768];
        if (selected_commit && log_commit_local_branch_name(state, &state->commits[state->selected_index], branch, ARRAYSIZE(branch))) {
            StringCchPrintfW(message, ARRAYSIZE(message), L"Delete local branch '%s'?\r\n\r\nGit will refuse if the branch is checked out or not fully merged.", branch);
            if (MessageBoxW(state->hwnd, message, APP_TITLE, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                if (!quote_argument(branch, quoted_branch, ARRAYSIZE(quoted_branch))) {
                    show_error_message(state->hwnd, L"Delete Branch", L"Unable to quote the selected branch name.");
                } else {
                    StringCchPrintfW(args, ARRAYSIZE(args), L"branch -d %s", quoted_branch);
                    if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Delete Branch", args)) {
                        load_log_entries(state);
                    }
                }
            }
        }
    } else if (command == ID_LOG_CONTEXT_COMPARE_WORKTREE) {
        if (state->selected_index >= 0 && !open_repo_diff_patch(state->hwnd, state->repo_path, state->commits[state->selected_index].hash)) {
            show_error_message(state->hwnd, L"Compare", L"Unable to compare the selected commit with the working tree.");
        }
    } else if (command == ID_LOG_CONTEXT_RESET_TO) {
        wchar_t hash[65];
        wchar_t args[128];
        if (confirm_selected_log_operation(state, L"Reset hard to this commit?", hash, ARRAYSIZE(hash))) {
            StringCchPrintfW(args, ARRAYSIZE(args), L"reset --hard %s", hash);
            if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Reset", args)) {
                load_log_entries(state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_REBASE_ONTO) {
        wchar_t hash[65];
        wchar_t args[128];
        if (confirm_selected_log_operation(state, L"Rebase onto this commit?", hash, ARRAYSIZE(hash))) {
            StringCchPrintfW(args, ARRAYSIZE(args), L"rebase %s", hash);
            if (run_repo_operation_with_output(state->hwnd, state->repo_path, L"Rebase", args)) {
                load_log_entries(state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_CREATE_BRANCH) {
        if (selected_commit) {
            if (!launch_tortoisegit_branch_window(state->hwnd, state->repo_path, state->commits[state->selected_index].hash)) {
                show_error_message(state->hwnd, L"Create Branch", L"Unable to launch the create branch dialog.");
            } else {
                load_log_entries(state);
            }
        }
    } else if (command == ID_LOG_CONTEXT_REFRESH) {
        load_log_entries(state);
    }
}

static void layout_clone_window(CloneWindowState* state) {
    RECT client;
    int width;
    int height;
    int column_gap = 12;
    int row_gap = 6;
    int label_width = 92;
    int edit_height = 50;
    int button_height = 36;
    int margin = 10;
    int row_step = edit_height + row_gap;
    int edit_left;
    int edit_width;
    int name_top;
    int submit_top;

    GetClientRect(state->hwnd, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    edit_left = margin + label_width + column_gap;
    edit_width = width - label_width - column_gap - (margin * 2);

    MoveWindow(GetDlgItem(state->hwnd, 2001), margin, margin + 8, label_width, 24, TRUE);
    MoveWindow(state->url_edit, edit_left, margin, edit_width, edit_height, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, 2002), margin, margin + row_step + 8, label_width, 24, TRUE);
    MoveWindow(state->target_edit, edit_left, margin + row_step, edit_width, edit_height, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, 2003), margin, margin + (row_step * 2) + 8, label_width, 24, TRUE);
    name_top = margin + (row_step * 2);
    MoveWindow(state->name_edit, edit_left, name_top, edit_width, edit_height, TRUE);
    submit_top = max(name_top + edit_height + 6, height - button_height - margin);
    MoveWindow(GetDlgItem(state->hwnd, IDC_CLONE_SUBMIT), width - 120 - margin, submit_top, 120, button_height, TRUE);
}

static LRESULT CALLBACK clone_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CloneWindowState* state = (CloneWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE:
        state = (CloneWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        apply_native_dark_mode(hwnd);
        if (!g_commit_background_brush) {
            g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
        }
        if (!g_commit_edit_brush) {
            g_commit_edit_brush = CreateSolidBrush(g_commit_panel_color);
        }
        if (!g_commit_filter_idle_brush) {
            g_commit_filter_idle_brush = CreateSolidBrush(g_commit_filter_idle_color);
        }
        initialize_clone_defaults(state, hwnd);
        CreateWindowExW(0, WC_STATICW, L"URL", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)2001, g_instance, NULL);
        CreateWindowExW(0, WC_STATICW, L"Destination", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)2002, g_instance, NULL);
        CreateWindowExW(0, WC_STATICW, L"Name", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)2003, g_instance, NULL);
        state->url_edit = CreateWindowExW(0, WC_EDITW, state->default_url, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_URL, g_instance, NULL);
        state->target_edit = CreateWindowExW(0, WC_EDITW, state->default_target, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_TARGET, g_instance, NULL);
        state->name_edit = CreateWindowExW(0, WC_EDITW, state->default_name, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_NAME, g_instance, NULL);
        CreateWindowExW(0, WC_BUTTONW, L"Clone", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_CLONE_SUBMIT, g_instance, NULL);
        apply_ui_font(hwnd);
        apply_dark_theme_to_control(state->url_edit, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->target_edit, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->name_edit, L"DarkMode_Explorer");
        layout_clone_window(state);
        update_clone_submit_enabled(state);
        PostMessageW(hwnd, CLONE_MSG_FOCUS_NAME, 0, 0);
        return 0;
    case WM_SIZE:
        if (state) {
            layout_clone_window(state);
        }
        return 0;
    case WM_GETMINMAXINFO:
        {
            MINMAXINFO* minmax = (MINMAXINFO*)l_param;
            if (minmax) {
                minmax->ptMinTrackSize.x = 520;
                minmax->ptMinTrackSize.y = 258;
            }
        }
        return 0;
    case WM_COMMAND:
        if (state && (LOWORD(w_param) == IDC_CLONE_URL || LOWORD(w_param) == IDC_CLONE_TARGET || LOWORD(w_param) == IDC_CLONE_NAME) && HIWORD(w_param) == EN_CHANGE) {
            update_clone_submit_enabled(state);
        } else if (LOWORD(w_param) == IDC_CLONE_SUBMIT && state && IsWindowEnabled(GetDlgItem(hwnd, IDC_CLONE_SUBMIT))) {
            if (perform_clone(state)) {
                DestroyWindow(hwnd);
            }
        }
        return 0;
    case CLONE_MSG_FOCUS_NAME:
        if (state && state->name_edit) {
            SetFocus(state->name_edit);
            SendMessageW(state->name_edit, EM_SETSEL, 0, -1);
        }
        return 0;
    case WM_DRAWITEM:
        draw_dark_button((const DRAWITEMSTRUCT*)l_param);
        return TRUE;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
        {
            HDC dc = (HDC)w_param;
            SetTextColor(dc, g_commit_text_color);
            if (message == WM_CTLCOLOREDIT && GetFocus() == (HWND)l_param && g_night_input_focus_brush) {
                SetBkColor(dc, NIGHT_HOVER);
                return (LRESULT)g_night_input_focus_brush;
            }
            if (message == WM_CTLCOLOREDIT) {
                SetBkColor(dc, g_commit_panel_color);
                return (LRESULT)(g_commit_edit_brush ? g_commit_edit_brush : g_commit_background_brush);
            }
            SetTextColor(dc, g_commit_label_tone_color);
            SetBkColor(dc, g_commit_background_color);
            return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        }
    case WM_ERASEBKGND:
        {
            RECT rect;
            GetClientRect(hwnd, &rect);
            FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
            return 1;
        }
    case WM_DESTROY:
        KillTimer(hwnd, IDT_COMMIT_FILTER_REFRESH);
        if (state) {
            free(state);
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static const wchar_t* commit_status_caption(const wchar_t* code) {
    if (!code || !code[0]) {
        return L"edit";
    }

    if (code[0] == L'?' || code[1] == L'?') {
        return L"ADD";
    }
    if (code[0] == L'A' || code[1] == L'A') {
        return L"ADD";
    }
    if (code[0] == L'D' || code[1] == L'D') {
        return L"DEL";
    }
    if (code[0] == L'R' || code[1] == L'R') {
        return L"rename";
    }
    if (code[0] == L'C' || code[1] == L'C') {
        return L"copy";
    }
    if (code[0] == L'U' || code[1] == L'U') {
        return L"conflict";
    }
    return L"edit";
}

static const wchar_t* path_extension(const wchar_t* path) {
    const wchar_t* dot;
    const wchar_t* slash;
    const wchar_t* backslash;

    if (!path) {
        return L"";
    }

    dot = wcsrchr(path, L'.');
    slash = wcsrchr(path, L'/');
    backslash = wcsrchr(path, L'\\');
    if (!dot || (slash && dot < slash) || (backslash && dot < backslash)) {
        return L"";
    }
    return dot;
}

static BOOL is_image_file_path(const wchar_t* path) {
    static const wchar_t* const image_extensions[] = {
        L".bmp", L".dib", L".emf", L".gif", L".ico", L".jfif", L".jpe", L".jpeg",
        L".jpg", L".png", L".tif", L".tiff", L".webp", L".wmf"
    };
    const wchar_t* extension;
    size_t i;

    if (!path || !path[0]) {
        return FALSE;
    }

    extension = path_extension(path);
    if (!extension || !extension[0]) {
        return FALSE;
    }

    for (i = 0; i < ARRAYSIZE(image_extensions); ++i) {
        if (_wcsicmp(extension, image_extensions[i]) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static const wchar_t* commit_status_caption_with_stats(const wchar_t* code, int added_lines, int removed_lines) {
    const wchar_t* base = commit_status_caption(code);
    BOOL has_text_line_stats = (added_lines > 0 || removed_lines > 0) ? TRUE : FALSE;
    BOOL is_added = (code && (code[0] == L'?' || code[1] == L'?' || code[0] == L'A' || code[1] == L'A')) ? TRUE : FALSE;
    BOOL is_deleted = (code && (code[0] == L'D' || code[1] == L'D')) ? TRUE : FALSE;
    BOOL is_modified = (code && (code[0] == L'M' || code[1] == L'M')) ? TRUE : FALSE;

    if (!has_text_line_stats) {
        if (is_modified || _wcsicmp(base, L"edit") == 0) {
            return L"EDIT";
        }
        return base;
    }

    if (is_added) {
        return L"ADD";
    }
    if (is_deleted) {
        return L"DEL";
    }

    if (added_lines > 0 && removed_lines == 0) {
        return L"edit";
    }
    if (removed_lines > 0 && added_lines == 0) {
        return L"edit";
    }
    return L"edit";
}

static BOOL get_file_size_from_worktree(const wchar_t* repo_path, const wchar_t* path, ULONGLONG* size_out) {
    wchar_t full_path[4096];
    WIN32_FILE_ATTRIBUTE_DATA attrs;
    wchar_t* cursor;

    if (!repo_path || !repo_path[0] || !path || !path[0] || !size_out) {
        return FALSE;
    }
    if (FAILED(StringCchCopyW(full_path, ARRAYSIZE(full_path), repo_path))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), L"\\"))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), path))) {
        return FALSE;
    }
    cursor = full_path;
    while (*cursor) {
        if (*cursor == L'/') {
            *cursor = L'\\';
        }
        ++cursor;
    }
    if (!GetFileAttributesExW(full_path, GetFileExInfoStandard, &attrs)) {
        return FALSE;
    }
    if (attrs.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        return FALSE;
    }
    *size_out = (((ULONGLONG)attrs.nFileSizeHigh) << 32) | (ULONGLONG)attrs.nFileSizeLow;
    return TRUE;
}

static BOOL get_blob_size_from_git(const wchar_t* repo_path, const wchar_t* revision, const wchar_t* path, ULONGLONG* size_out) {
    wchar_t object_spec[4096];
    wchar_t quoted_object_spec[4096];
    wchar_t args[4608];
    wchar_t* output = NULL;
    wchar_t* line;
    wchar_t* end;
    DWORD exit_code = 0;
    unsigned long long value;

    if (!repo_path || !repo_path[0] || !path || !path[0] || !size_out) {
        return FALSE;
    }
    if (revision && revision[0]) {
        if (FAILED(StringCchPrintfW(object_spec, ARRAYSIZE(object_spec), L"%s:%s", revision, path))) {
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(object_spec, ARRAYSIZE(object_spec), L":%s", path))) {
            return FALSE;
        }
    }
    if (!quote_argument(object_spec, quoted_object_spec, ARRAYSIZE(quoted_object_spec))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"cat-file -s %s", quoted_object_spec))) {
        return FALSE;
    }
    if (!run_git_capture(repo_path, args, &output, &exit_code) || exit_code != 0 || !output || !output[0]) {
        free(output);
        return FALSE;
    }
    line = output;
    while (*line == L'\r' || *line == L'\n' || *line == L' ' || *line == L'\t') {
        ++line;
    }
    value = _wcstoui64(line, &end, 10);
    free(output);
    if (!end || (*end != L'\0' && *end != L'\r' && *end != L'\n')) {
        return FALSE;
    }
    *size_out = (ULONGLONG)value;
    return TRUE;
}

static void format_file_size_preview(ULONGLONG size_bytes, wchar_t* out, size_t out_count) {
    static const wchar_t* units[] = { L"b", L"kb", L"mb", L"gb", L"tb" };
    double value = (double)size_bytes;
    int unit_index = 0;
    wchar_t number_part[16];
    int decimals = 0;

    if (!out || out_count == 0) {
        return;
    }
    out[0] = L'\0';
    while (value >= 1024.0 && unit_index < 4) {
        value /= 1024.0;
        ++unit_index;
    }
    if (value < 10.0 && unit_index > 0) {
        decimals = 1;
    }
    if (decimals > 0) {
        StringCchPrintfW(number_part, ARRAYSIZE(number_part), L"%.1f", value);
        if (wcslen(number_part) > 3) {
            decimals = 0;
        }
    }
    if (decimals == 0) {
        StringCchPrintfW(number_part, ARRAYSIZE(number_part), L"%.0f", value);
    }
    if (wcslen(number_part) > 3) {
        StringCchCopyW(number_part, ARRAYSIZE(number_part), L"999");
    }
    StringCchPrintfW(out, out_count, L"%s%s", number_part, units[unit_index]);
}

static BOOL is_size_preview_text(const wchar_t* text) {
    const wchar_t* p;
    const wchar_t* units[] = { L"b", L"kb", L"mb", L"gb", L"tb" };
    int i;
    size_t len;
    size_t unit_len;

    if (!text || !text[0]) {
        return FALSE;
    }

    p = text;
    while (*p && ((*p >= L'0' && *p <= L'9') || *p == L'.')) {
        ++p;
    }
    if (p == text || *p == L'\0') {
        return FALSE;
    }

    len = wcslen(text);
    for (i = 0; i < 5; ++i) {
        unit_len = wcslen(units[i]);
        if (len >= unit_len && _wcsicmp(text + (len - unit_len), units[i]) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL split_size_preview_text(const wchar_t* text, wchar_t* number_part, size_t number_count, wchar_t* unit_part, size_t unit_count) {
    const wchar_t* p;

    if (!is_size_preview_text(text) || !number_part || number_count == 0 || !unit_part || unit_count == 0) {
        return FALSE;
    }

    p = text;
    while (*p && ((*p >= L'0' && *p <= L'9') || *p == L'.')) {
        ++p;
    }
    if (p == text || *p == L'\0') {
        return FALSE;
    }

    if (FAILED(StringCchCopyNW(number_part, number_count, text, (size_t)(p - text)))) {
        return FALSE;
    }
    if (FAILED(StringCchCopyW(unit_part, unit_count, p))) {
        return FALSE;
    }
    return TRUE;
}

static BOOL count_worktree_text_lines(const wchar_t* repo_path, const wchar_t* path, int* line_count_out) {
    wchar_t full_path[4096];
    HANDLE handle = INVALID_HANDLE_VALUE;
    BYTE buffer[8192];
    DWORD bytes_read = 0;
    BOOL any_bytes = FALSE;
    int lines = 0;
    BOOL last_was_newline = FALSE;
    wchar_t* cursor;

    if (!repo_path || !repo_path[0] || !path || !path[0] || !line_count_out) {
        return FALSE;
    }

    if (FAILED(StringCchCopyW(full_path, ARRAYSIZE(full_path), repo_path))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), L"\\"))) {
        return FALSE;
    }
    if (FAILED(StringCchCatW(full_path, ARRAYSIZE(full_path), path))) {
        return FALSE;
    }
    cursor = full_path;
    while (*cursor) {
        if (*cursor == L'/') {
            *cursor = L'\\';
        }
        ++cursor;
    }

    handle = CreateFileW(full_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        return FALSE;
    }

    while (ReadFile(handle, buffer, sizeof(buffer), &bytes_read, NULL) && bytes_read > 0) {
        DWORD i;
        any_bytes = TRUE;
        for (i = 0; i < bytes_read; ++i) {
            if (buffer[i] == 0) {
                CloseHandle(handle);
                return FALSE;
            }
            if (buffer[i] == '\n') {
                ++lines;
                last_was_newline = TRUE;
            } else {
                last_was_newline = FALSE;
            }
        }
    }

    CloseHandle(handle);
    if (any_bytes && !last_was_newline) {
        ++lines;
    }
    *line_count_out = lines;
    return TRUE;
}

static void set_binary_size_cells(
    const wchar_t* repo_path,
    const wchar_t* path,
    const wchar_t* code,
    wchar_t* added,
    size_t added_count,
    wchar_t* removed,
    size_t removed_count) {
    BOOL is_deleted = (code && (code[0] == L'D' || code[1] == L'D')) ? TRUE : FALSE;
    ULONGLONG size_value = 0;

    if (!added || !removed) {
        return;
    }
    StringCchCopyW(added, added_count, L"");
    StringCchCopyW(removed, removed_count, L"");

    if (is_deleted) {
        if (get_blob_size_from_git(repo_path, L"HEAD", path, &size_value) || get_blob_size_from_git(repo_path, L"", path, &size_value)) {
            format_file_size_preview(size_value, removed, removed_count);
        }
    } else {
        if (get_file_size_from_worktree(repo_path, path, &size_value)
            || get_blob_size_from_git(repo_path, L"HEAD", path, &size_value)
            || get_blob_size_from_git(repo_path, L"", path, &size_value)) {
            format_file_size_preview(size_value, added, added_count);
        }
    }
}

/* Reference implementation kept for the benchmark baseline build
   (-DGITPRIME_BASELINE_DIFFSTATS): two git invocations per changed path. The
   shipping build batches this work in collect_commit_diff_stats. */
static BOOL get_commit_diff_stats(const wchar_t* repo_path, const wchar_t* path, wchar_t* added, size_t added_count, wchar_t* removed, size_t removed_count, BOOL* binary_out) {
    wchar_t quoted_path[4096];
    wchar_t args[1024];
    wchar_t* output;
    wchar_t* mutable_output;
    wchar_t* line;
    wchar_t* context;
    DWORD exit_code;
    long total_added = 0;
    long total_removed = 0;
    BOOL any = FALSE;
    BOOL binary = FALSE;
    int pass;

    if (!path || !path[0]) {
        return FALSE;
    }
    if (binary_out) {
        *binary_out = FALSE;
    }

    if (!quote_argument(path, quoted_path, ARRAYSIZE(quoted_path))) {
        return FALSE;
    }
    StringCchCopyW(added, added_count, L"0");
    StringCchCopyW(removed, removed_count, L"0");

    for (pass = 0; pass < 2; ++pass) {
        if (FAILED(StringCchPrintfW(
            args,
            ARRAYSIZE(args),
            pass == 0 ? L"diff --numstat -- %s" : L"diff --numstat --cached -- %s",
            quoted_path))) {
            return FALSE;
        }

        output = NULL;
        if (!run_git_capture(repo_path, args, &output, &exit_code) || exit_code != 0 || !output || !output[0]) {
            free(output);
            continue;
        }

        mutable_output = output;
        line = wcstok_s(mutable_output, L"\r\n", &context);
        while (line) {
            wchar_t* first_tab = wcschr(line, L'\t');
            wchar_t* second_tab = first_tab ? wcschr(first_tab + 1, L'\t') : NULL;
            if (first_tab && second_tab) {
                wchar_t* added_value;
                wchar_t* removed_value;
                wchar_t* added_end;
                wchar_t* removed_end;
                long parsed_added;
                long parsed_removed;

                *first_tab = L'\0';
                *second_tab = L'\0';
                added_value = line;
                removed_value = first_tab + 1;

                if ((added_value[0] == L'-' && added_value[1] == L'\0') ||
                    (removed_value[0] == L'-' && removed_value[1] == L'\0')) {
                    binary = TRUE;
                    any = TRUE;
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }

                parsed_added = wcstol(added_value, &added_end, 10);
                parsed_removed = wcstol(removed_value, &removed_end, 10);
                if (added_end && *added_end == L'\0' && removed_end && *removed_end == L'\0') {
                    total_added += parsed_added;
                    total_removed += parsed_removed;
                    any = TRUE;
                }
            }
            line = wcstok_s(NULL, L"\r\n", &context);
        }
        free(output);
    }

    if (!any) {
        return FALSE;
    }

    if (binary) {
        if (binary_out) {
            *binary_out = TRUE;
        }
        StringCchCopyW(added, added_count, L"");
        StringCchCopyW(removed, removed_count, L"");
    } else {
        if (total_added > 0) {
            StringCchPrintfW(added, added_count, L"%ld", total_added);
        } else {
            StringCchCopyW(added, added_count, L"");
        }
        if (total_removed > 0) {
            StringCchPrintfW(removed, removed_count, L"%ld", total_removed);
        } else {
            StringCchCopyW(removed, removed_count, L"");
        }
    }

    return TRUE;
}

static void refresh_commit_branch(CommitWindowState* state) {
    wchar_t* output;
    wchar_t* line;
    DWORD exit_code;

    state->branch[0] = L'\0';
    output = NULL;
    if (run_git_capture(state->repo_path, L"branch --show-current", &output, &exit_code) && exit_code == 0 && output) {
        line = output;
        while (*line == L'\r' || *line == L'\n') {
            ++line;
        }
        StringCchCopyW(state->branch, ARRAYSIZE(state->branch), line);
        line = wcspbrk(state->branch, L"\r\n");
        if (line) {
            *line = L'\0';
        }
    }
    free(output);

    if (!state->branch[0]) {
        StringCchCopyW(state->branch, ARRAYSIZE(state->branch), L"(detached HEAD)");
    }
    if (state->branch_value) {
        SetWindowTextW(state->branch_value, state->branch);
    }
    SetWindowTextW(state->branch_edit, state->branch);
}

static void update_branch_input_mode(CommitWindowState* state) {
    BOOL new_branch;

    if (!state || !state->hwnd) {
        return;
    }

    new_branch = (SendMessageW(GetDlgItem(state->hwnd, IDC_COMMIT_NEW_BRANCH_ON), BM_GETCHECK, 0, 0) == BST_CHECKED);
    ShowWindow(state->branch_edit, new_branch ? SW_SHOW : SW_HIDE);
    ShowWindow(state->branch_value, new_branch ? SW_HIDE : SW_SHOW);
    if (new_branch) {
        SetFocus(state->branch_edit);
        SendMessageW(state->branch_edit, EM_SETSEL, 0, -1);
    } else if (state->branch_edit) {
        SetWindowTextW(state->branch_edit, state->branch);
    }
}

static void set_commit_list_checkboxes(CommitWindowState* state, BOOL enabled) {
    (void)state;
    (void)enabled;
}

static void draw_commit_path_cell(CommitWindowState* state, LPNMLVCUSTOMDRAW lv_draw) {
    (void)state;
    (void)lv_draw;
}

static void update_commit_counts(HWND label, int selected, int modified, int unversioned) {
    wchar_t counts[160];
    wchar_t part[64];
    BOOL has_any;

    counts[0] = L'\0';
    has_any = FALSE;

    if (selected > 0) {
        StringCchPrintfW(part, ARRAYSIZE(part), L"%d selected", selected);
        StringCchCopyW(counts, ARRAYSIZE(counts), part);
        has_any = TRUE;
    }
    if (modified > 0) {
        StringCchPrintfW(part, ARRAYSIZE(part), has_any ? L", %d edit" : L"%d edit", modified);
        StringCchCatW(counts, ARRAYSIZE(counts), part);
        has_any = TRUE;
    }
    if (unversioned > 0) {
        StringCchPrintfW(part, ARRAYSIZE(part), has_any ? L", %d new" : L"%d new", unversioned);
        StringCchCatW(counts, ARRAYSIZE(counts), part);
        has_any = TRUE;
    }
    if (!has_any) {
        counts[0] = L'\0';
    }

    SetWindowTextW(label, counts);
}

static void draw_commit_counts_label(const DRAWITEMSTRUCT* dis) {
    wchar_t text[160];
    int len;
    int i = 0;
    RECT bounds;
    HBRUSH bg;
    HFONT old_font;

    if (!dis || dis->CtlID != IDC_COMMIT_COUNTS) {
        return;
    }

    GetWindowTextW(dis->hwndItem, text, ARRAYSIZE(text));
    bounds = dis->rcItem;
    bg = CreateSolidBrush(g_commit_background_color);
    FillRect(dis->hDC, &bounds, bg ? bg : (HBRUSH)(COLOR_WINDOW + 1));
    if (bg) {
        DeleteObject(bg);
    }

    SetBkMode(dis->hDC, TRANSPARENT);
    len = (int)wcslen(text);
    old_font = SelectObject(dis->hDC, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));

    while (i < len) {
        SIZE part_size = { 0, 0 };
        int start = i;
        BOOL is_number;
        while (i < len && text[i] == L' ') {
            ++i;
        }
        start = i;
        is_number = (i < len && text[i] >= L'0' && text[i] <= L'9');
        while (i < len) {
            BOOL digit = (text[i] >= L'0' && text[i] <= L'9');
            if (digit != is_number) {
                break;
            }
            ++i;
        }
        if (start < i) {
            RECT draw_rc = bounds;
            COLORREF token_color = is_number ? g_commit_text_color : g_commit_counts_secondary_text_color;
            SelectObject(dis->hDC, (is_number && g_ui_bold_font) ? g_ui_bold_font : (g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)));
            SetTextColor(dis->hDC, token_color);
            DrawTextW(dis->hDC, text + start, i - start, &draw_rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            GetTextExtentPoint32W(dis->hDC, text + start, i - start, &part_size);
            bounds.left += part_size.cx;
        }
        if (i < len && text[i] == L' ') {
            SIZE space_size = { 0, 0 };
            GetTextExtentPoint32W(dis->hDC, L" ", 1, &space_size);
            bounds.left += space_size.cx;
            ++i;
        }
    }
    SelectObject(dis->hDC, old_font);
}

static const wchar_t* amend_code_caption(wchar_t status_code) {
    switch (status_code) {
    case L'A':
        return L"ADD";
    case L'M':
        return L"EDIT";
    case L'D':
        return L"DEL";
    case L'R':
        return L"rename";
    case L'C':
        return L"copy";
    case L'T':
        return L"type";
    default:
        return L"EDIT";
    }
}

static BOOL commit_list_has_path(CommitWindowState* state, const wchar_t* path) {
    int i;
    int row_count;
    const wchar_t* existing;

    if (!state || !path || !path[0]) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        existing = commit_item_path_param(state, i);
        if (existing && _wcsicmp(existing, path) == 0) {
            return TRUE;
        }
    }

    return FALSE;
}

static int parse_commit_stat_cell(const wchar_t* text) {
    wchar_t* end;
    long value;
    unsigned long long uvalue;
    wchar_t unit[3];
    size_t unit_len;

    if (!text || !text[0]) {
        return 0;
    }

    uvalue = _wcstoui64(text, &end, 10);
    if (end && *end) {
        unit_len = 0;
        while (end[unit_len] && unit_len < 2) {
            unit[unit_len] = (wchar_t)towlower(end[unit_len]);
            ++unit_len;
        }
        unit[unit_len] = L'\0';
        if ((unit_len == 1 && unit[0] == L'b') || (unit_len == 2 && unit[0] == L'k' && unit[1] == L'b')
            || (unit_len == 2 && unit[0] == L'm' && unit[1] == L'b')
            || (unit_len == 2 && unit[0] == L'g' && unit[1] == L'b')
            || (unit_len == 2 && unit[0] == L't' && unit[1] == L'b')) {
            if (unit[0] == L'k') {
                uvalue *= 1024ULL;
            } else if (unit[0] == L'm') {
                uvalue *= 1024ULL * 1024ULL;
            } else if (unit[0] == L'g') {
                uvalue *= 1024ULL * 1024ULL * 1024ULL;
            } else if (unit[0] == L't') {
                uvalue *= 1024ULL * 1024ULL * 1024ULL * 1024ULL;
            }
            return (uvalue > 2147483647ULL) ? 2147483647 : (int)uvalue;
        }
    }

    value = wcstol(text, &end, 10);
    if (!end || *end != L'\0') {
        return 0;
    }
    return (int)value;
}

static BOOL commit_entry_is_unversioned(const CommitStatusEntry* entry) {
    return entry && (entry->code[0] == L'?' || entry->code[1] == L'?');
}

static const wchar_t* commit_entry_status_caption(const CommitStatusEntry* entry, CommitEntryRenderMode mode) {
    if (!entry) {
        return L"";
    }
    if (mode == COMMIT_ENTRY_RENDER_HISTORY) {
        return history_change_status_text(entry->code);
    }
    return commit_status_caption_with_stats(entry->code, entry->added_lines, entry->removed_lines);
}

static void render_commit_entry_stat_cells(
    CommitWindowState* state,
    const CommitStatusEntry* entry,
    CommitEntryRenderMode mode,
    BOOL history_lazy_stats,
    wchar_t* added,
    size_t added_count,
    wchar_t* removed,
    size_t removed_count) {
    const wchar_t* status_caption;

    StringCchCopyW(added, added_count, L"");
    StringCchCopyW(removed, removed_count, L"");
    if (!entry) {
        return;
    }

    if (mode == COMMIT_ENTRY_RENDER_HISTORY) {
        if (history_lazy_stats) {
            StringCchCopyW(added, added_count, L"...");
            StringCchCopyW(removed, removed_count, L"...");
        } else {
            StringCchCopyW(added, added_count, entry->added_text);
            StringCchCopyW(removed, removed_count, entry->removed_text);
        }
        return;
    }

    status_caption = commit_entry_status_caption(entry, mode);
    if (entry->binary) {
        set_binary_size_cells(
            state->repo_path,
            entry->path,
            entry->code,
            added,
            added_count,
            removed,
            removed_count);
    } else if (wcscmp(status_caption, L"EDIT") == 0) {
        StringCchCopyW(added, added_count, L"-");
        StringCchCopyW(removed, removed_count, L"-");
    } else {
        if (entry->added_lines > 0) {
            StringCchPrintfW(added, added_count, L"%d", entry->added_lines);
        }
        if (entry->removed_lines > 0) {
            StringCchPrintfW(removed, removed_count, L"%d", entry->removed_lines);
        }
    }
}

static void render_commit_entry_row(
    CommitWindowState* state,
    const CommitStatusEntry* entry,
    CommitEntryRenderMode mode,
    BOOL history_lazy_stats,
    const wchar_t* display_path,
    int tree_depth,
    int* item_count,
    int* modified_count,
    int* unversioned_count) {
    int row;
    wchar_t added[32];
    wchar_t removed[32];

    if (!state || !entry || !entry->path[0]) {
        return;
    }

    row = commit_list_insert_row(state, display_path && display_path[0] ? display_path : entry->path, (LPARAM)duplicate_commit_path(entry->path));
    if (row < 0) {
        return;
    }

    state->rows[row].tree_depth = tree_depth;
    commit_list_set_text(state, row, 1, (wchar_t*)path_extension(entry->path));
    commit_list_set_text(state, row, 2, commit_entry_status_caption(entry, mode));
    render_commit_entry_stat_cells(state, entry, mode, history_lazy_stats, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed));
    commit_list_set_text(state, row, 3, added);
    commit_list_set_text(state, row, 4, removed);
    commit_list_set_check(state, row, TRUE);
    if (mode == COMMIT_ENTRY_RENDER_HISTORY) {
        state->rows[row].history_stats_loaded = !history_lazy_stats;
    }

    if (commit_entry_is_unversioned(entry)) {
        if (unversioned_count) {
            ++*unversioned_count;
        }
    } else if (modified_count) {
        ++*modified_count;
    }
    if (item_count) {
        ++*item_count;
    }
}

static void render_commit_entries(
    CommitWindowState* state,
    CommitStatusEntry* entries,
    size_t entry_count,
    CommitEntryRenderMode mode,
    BOOL force_flat,
    int* item_count,
    int* modified_count,
    int* unversioned_count) {
    typedef struct {
        wchar_t path[2048];
        wchar_t parent[2048];
        wchar_t name[260];
        wchar_t display_name[1024];
        wchar_t display_path[2048];
        int file_count;
        int direct_file_count;
        int shown_child_count;
        int total_added;
        int total_removed;
        int row_index;
        BOOL show;
        BOOL rendered;
        BOOL hidden_by_merge;
        int representative_index;
    } FolderInfo;

    FolderInfo* folders = NULL;
    size_t folder_count = 0;
    size_t folder_capacity = 0;
    size_t entry_index;
    size_t folder_index;

    if (!state || !entries) {
        return;
    }

    state->has_synthetic_headers = FALSE;
    if (force_flat || entry_count > 1000) {
        for (entry_index = 0; entry_index < entry_count; ++entry_index) {
            render_commit_entry_row(
                state,
                &entries[entry_index],
                mode,
                mode == COMMIT_ENTRY_RENDER_HISTORY,
                entries[entry_index].path,
                0,
                item_count,
                modified_count,
                unversioned_count);
        }
        return;
    }

    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        wchar_t path_copy[2048];
        wchar_t* component_context;
        wchar_t* component;
        wchar_t folder_path[2048];
        wchar_t parent_path[2048];

        StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
        folder_path[0] = L'\0';
        parent_path[0] = L'\0';
        component_context = NULL;
        component = wcstok_s(path_copy, L"/\\", &component_context);
        while (component) {
            wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
            size_t i;
            int folder_at = -1;
            if (!peek) {
                for (i = 0; i < folder_count; ++i) {
                    if (_wcsicmp(folders[i].path, parent_path) == 0) {
                        ++folders[i].direct_file_count;
                        break;
                    }
                }
                break;
            }
            if (folder_path[0]) {
                StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
            }
            StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);
            for (i = 0; i < folder_count; ++i) {
                if (_wcsicmp(folders[i].path, folder_path) == 0) {
                    folder_at = (int)i;
                    break;
                }
            }
            if (folder_at < 0) {
                if (folder_count == folder_capacity) {
                    size_t next_capacity = folder_capacity ? folder_capacity * 2 : 32;
                    FolderInfo* next_folders = (FolderInfo*)realloc(folders, next_capacity * sizeof(FolderInfo));
                    if (!next_folders) {
                        break;
                    }
                    folders = next_folders;
                    folder_capacity = next_capacity;
                }
                folder_at = (int)folder_count;
                ZeroMemory(&folders[folder_count], sizeof(folders[folder_count]));
                StringCchCopyW(folders[folder_count].path, ARRAYSIZE(folders[folder_count].path), folder_path);
                StringCchCopyW(folders[folder_count].parent, ARRAYSIZE(folders[folder_count].parent), parent_path);
                StringCchCopyW(folders[folder_count].name, ARRAYSIZE(folders[folder_count].name), component);
                StringCchCopyW(folders[folder_count].display_name, ARRAYSIZE(folders[folder_count].display_name), component);
                StringCchCopyW(folders[folder_count].display_path, ARRAYSIZE(folders[folder_count].display_path), folder_path);
                folders[folder_count].row_index = -1;
                folders[folder_count].representative_index = (int)folder_count;
                ++folder_count;
            }
            if (folder_at >= 0) {
                ++folders[folder_at].file_count;
            }
            StringCchCopyW(parent_path, ARRAYSIZE(parent_path), folder_path);
            component = peek;
        }
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        int name_len = (int)wcslen(folders[folder_index].name);
        int hidden_cost = folders[folder_index].file_count * (name_len + 1);
        int shown_cost = (name_len + 1) + 1;
        folders[folder_index].show = (hidden_cost > shown_cost);
        folders[folder_index].shown_child_count = 0;
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        if (folders[folder_index].show && folders[folder_index].parent[0]) {
            size_t i;
            for (i = 0; i < folder_count; ++i) {
                if (_wcsicmp(folders[i].path, folders[folder_index].parent) == 0) {
                    ++folders[i].shown_child_count;
                    break;
                }
            }
        }
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        size_t current = folder_index;
        if (!folders[current].show || folders[current].hidden_by_merge) {
            continue;
        }
        while (folders[current].show && folders[current].shown_child_count == 1 && folders[current].direct_file_count == 0) {
            size_t i;
            int child = -1;
            for (i = 0; i < folder_count; ++i) {
                if (folders[i].show && _wcsicmp(folders[i].parent, folders[current].path) == 0) {
                    child = (int)i;
                    break;
                }
            }
            if (child < 0) {
                break;
            }
            folders[child].hidden_by_merge = TRUE;
            folders[child].representative_index = (int)folder_index;
            StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), L"/");
            StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), folders[child].name);
            StringCchCopyW(folders[folder_index].display_path, ARRAYSIZE(folders[folder_index].display_path), folders[child].path);
            current = (size_t)child;
        }
    }

    {
        int pass;
        for (pass = 0; pass < 2; ++pass) {
            for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                wchar_t path_copy[2048];
                wchar_t* component_context;
                wchar_t* component;
                wchar_t folder_path[2048];
                wchar_t pending_prefix[2048];
                int visible_depth = 0;
                BOOL ancestor_collapsed = FALSE;
                const wchar_t* file_name = NULL;
                BOOL has_folder = (wcschr(entries[entry_index].path, L'/') || wcschr(entries[entry_index].path, L'\\')) ? TRUE : FALSE;

                if ((pass == 0 && has_folder) || (pass == 1 && !has_folder)) {
                    continue;
                }

                StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
                folder_path[0] = L'\0';
                pending_prefix[0] = L'\0';
                component_context = NULL;
                component = wcstok_s(path_copy, L"/\\", &component_context);
                while (component) {
                    wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
                    if (!peek) {
                        file_name = component;
                        break;
                    }

                    if (folder_path[0]) {
                        StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
                    }
                    StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);

                    {
                        int at = -1;
                        size_t i;
                        for (i = 0; i < folder_count; ++i) {
                            if (_wcsicmp(folders[i].path, folder_path) == 0) {
                                at = (int)i;
                                break;
                            }
                        }
                        if (at >= 0 && folders[at].show) {
                            if (folders[at].hidden_by_merge) {
                                component = peek;
                                continue;
                            }
                            folders[at].total_added += entries[entry_index].added_lines;
                            folders[at].total_removed += entries[entry_index].removed_lines;
                            if (!folders[at].rendered && !ancestor_collapsed) {
                                BOOL collapsed = is_folder_collapsed(state, folders[at].display_path);
                                wchar_t folder_label[2100];
                                int row;
                                if (collapsed) {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [+] (%dfiles)",
                                        pending_prefix,
                                        folders[at].display_name,
                                        folders[at].file_count);
                                } else {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [-]",
                                        pending_prefix,
                                        folders[at].display_name);
                                }
                                row = commit_list_insert_row(state, folder_label, ((LPARAM)duplicate_commit_path(folders[at].display_path)) | 1);
                                if (row >= 0) {
                                    commit_list_set_text(state, row, 2, L"");
                                    commit_list_set_check(state, row, TRUE);
                                    state->rows[row].tree_depth = visible_depth;
                                    state->rows[row].is_folder_row = TRUE;
                                    state->rows[row].history_stats_loaded = TRUE;
                                    folders[at].row_index = row;
                                    state->has_synthetic_headers = TRUE;
                                }
                            }
                            folders[at].rendered = TRUE;
                            if (is_folder_collapsed(state, folders[at].display_path)) {
                                ancestor_collapsed = TRUE;
                            }
                            ++visible_depth;
                            pending_prefix[0] = L'\0';
                        } else {
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), component);
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), L"/");
                        }
                    }

                    component = peek;
                }

                if (!ancestor_collapsed && file_name && file_name[0]) {
                    wchar_t display_path[2100];
                    StringCchPrintfW(display_path, ARRAYSIZE(display_path), L"%s%s", pending_prefix, file_name);
                    render_commit_entry_row(
                        state,
                        &entries[entry_index],
                        mode,
                        mode == COMMIT_ENTRY_RENDER_HISTORY,
                        display_path,
                        visible_depth,
                        item_count,
                        modified_count,
                        unversioned_count);
                }
            }
        }
    }

    for (folder_index = 0; folder_index < folder_count; ++folder_index) {
        if (folders[folder_index].row_index >= 0 && is_folder_collapsed(state, folders[folder_index].display_path)) {
            wchar_t added[32];
            wchar_t removed[32];
            if (folders[folder_index].total_added > 0) {
                StringCchPrintfW(added, ARRAYSIZE(added), L"%d", folders[folder_index].total_added);
            } else {
                StringCchCopyW(added, ARRAYSIZE(added), L"");
            }
            if (folders[folder_index].total_removed > 0) {
                StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", folders[folder_index].total_removed);
            } else {
                StringCchCopyW(removed, ARRAYSIZE(removed), L"");
            }
            commit_list_set_text(state, folders[folder_index].row_index, 3, added);
            commit_list_set_text(state, folders[folder_index].row_index, 4, removed);
        }
    }

    free(folders);
}

static BOOL unquote_git_status_path(const wchar_t* input, wchar_t* output, size_t output_count) {
    char bytes[4096];
    size_t byte_index;
    const wchar_t* p;
    int required;

    if (!input || !output || output_count == 0) {
        return FALSE;
    }

    output[0] = L'\0';
    if (input[0] != L'"') {
        return SUCCEEDED(StringCchCopyW(output, output_count, input));
    }

    byte_index = 0;
    p = input + 1;
    while (*p && *p != L'"') {
        wchar_t ch = *p++;
        if (ch == L'\\' && *p) {
            ch = *p++;
            switch (ch) {
            case L'a': ch = L'\a'; break;
            case L'b': ch = L'\b'; break;
            case L'f': ch = L'\f'; break;
            case L'n': ch = L'\n'; break;
            case L'r': ch = L'\r'; break;
            case L't': ch = L'\t'; break;
            case L'v': ch = L'\v'; break;
            default:
                if (ch >= L'0' && ch <= L'7') {
                    int value = (int)(ch - L'0');
                    int digits = 1;
                    while (digits < 3 && *p >= L'0' && *p <= L'7') {
                        value = (value * 8) + (int)(*p - L'0');
                        ++p;
                        ++digits;
                    }
                    /* Git emits \NNN for raw path bytes, so keep the byte as-is
                       instead of re-encoding it as UTF-8 below. */
                    if (byte_index + 1 >= ARRAYSIZE(bytes)) {
                        output[0] = L'\0';
                        return FALSE;
                    }
                    bytes[byte_index++] = (char)(unsigned char)(value & 0xFF);
                    continue;
                }
                break;
            }
        }
        if (ch > 127) {
            char utf8_char[8];
            int utf8_len = WideCharToMultiByte(CP_UTF8, 0, &ch, 1, utf8_char, (int)sizeof(utf8_char), NULL, NULL);
            if (utf8_len <= 0 || byte_index + (size_t)utf8_len >= ARRAYSIZE(bytes)) {
                output[0] = L'\0';
                return FALSE;
            }
            memcpy(bytes + byte_index, utf8_char, (size_t)utf8_len);
            byte_index += (size_t)utf8_len;
            continue;
        }
        if (byte_index + 1 >= ARRAYSIZE(bytes)) {
            output[0] = L'\0';
            return FALSE;
        }
        bytes[byte_index++] = (char)(unsigned char)ch;
    }

    if (*p != L'"') {
        output[0] = L'\0';
        return FALSE;
    }

    bytes[byte_index] = '\0';
    required = MultiByteToWideChar(CP_UTF8, 0, bytes, (int)byte_index, output, (int)output_count - 1);
    if (required <= 0) {
        required = MultiByteToWideChar(CP_ACP, 0, bytes, (int)byte_index, output, (int)output_count - 1);
    }
    if (required <= 0) {
        output[0] = L'\0';
        return FALSE;
    }

    output[required] = L'\0';
    return TRUE;
}

static int __cdecl commit_status_entry_compare_qsort(const void* left_ptr, const void* right_ptr) {
    const CommitStatusEntry* left = (const CommitStatusEntry*)left_ptr;
    const CommitStatusEntry* right = (const CommitStatusEntry*)right_ptr;
    return _wcsicmp(left->path, right->path);
}

static CommitWindowState* g_commit_sort_state;

static int __cdecl commit_row_compare_qsort(const void* left_ptr, const void* right_ptr) {
    CommitWindowState* state = g_commit_sort_state;
    const CommitListRow* left_row = (const CommitListRow*)left_ptr;
    const CommitListRow* right_row = (const CommitListRow*)right_ptr;
    wchar_t left_text[2048];
    wchar_t right_text[2048];
    int result;

    if (!state) {
        return 0;
    }

    StringCchCopyW(left_text, ARRAYSIZE(left_text), left_row->text[state->sort_column]);
    StringCchCopyW(right_text, ARRAYSIZE(right_text), right_row->text[state->sort_column]);

    if (state->sort_column == 3 || state->sort_column == 4) {
        int left_value = parse_commit_stat_cell(left_text);
        int right_value = parse_commit_stat_cell(right_text);
        if (left_value < right_value) {
            result = -1;
        } else if (left_value > right_value) {
            result = 1;
        } else {
            result = 0;
        }
    } else {
        result = _wcsicmp(left_text, right_text);
    }

    if (!state->sort_ascending) {
        result = -result;
    }
    return result;
}

static void apply_commit_sort(CommitWindowState* state) {
    if (!state || state->sort_column < 0 || state->has_synthetic_headers) {
        return;
    }
    if (state->sort_column == 0 && state->sort_ascending) {
        if (state->file_list && !state->suppress_file_list_invalidate) {
            InvalidateRect(state->file_list, NULL, TRUE);
        }
        return;
    }
    g_commit_sort_state = state;
    qsort(state->rows, state->row_count, sizeof(CommitListRow), commit_row_compare_qsort);
    g_commit_sort_state = NULL;
    if (state->file_list && !state->suppress_file_list_invalidate) {
        InvalidateRect(state->file_list, NULL, TRUE);
    }
}

typedef struct {
    wchar_t path[2048];
    long added;
    long removed;
    BOOL binary;
} CommitDiffStat;

#ifdef GITPRIME_BASELINE_DIFFSTATS
/* Pre-optimization reference path: two git diff --numstat calls per changed
   path. Only compiled into the harness baseline binary so the benchmark can
   compare the batched implementation against the original behaviour. */
static void collect_commit_diff_stats_per_file(const wchar_t* repo_path, CommitStatusEntry* entries, size_t entry_count) {
    size_t entry_index;

    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        wchar_t added[32];
        wchar_t removed[32];
        BOOL is_binary = FALSE;

        if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
            continue;
        }
        if (get_commit_diff_stats(repo_path, entries[entry_index].path, added, ARRAYSIZE(added), removed, ARRAYSIZE(removed), &is_binary)) {
            entries[entry_index].added_lines = parse_commit_stat_cell(added);
            entries[entry_index].removed_lines = parse_commit_stat_cell(removed);
            entries[entry_index].binary = is_binary;
        }
    }
}
#endif

static int __cdecl commit_diff_stat_compare_qsort(const void* left_ptr, const void* right_ptr) {
    const CommitDiffStat* left = (const CommitDiffStat*)left_ptr;
    const CommitDiffStat* right = (const CommitDiffStat*)right_ptr;
    return _wcsicmp(left->path, right->path);
}

static BOOL append_commit_diff_stats(wchar_t* output, CommitDiffStat** stats, size_t* count, size_t* capacity) {
    CommitDiffStat* current_stats;
    size_t current_count;
    size_t current_capacity;
    wchar_t* context;
    wchar_t* line;

    if (!stats || !count || !capacity) {
        return FALSE;
    }

    current_stats = *stats;
    current_count = *count;
    current_capacity = *capacity;

    if (!output || !output[0]) {
        *stats = current_stats;
        *count = current_count;
        *capacity = current_capacity;
        return TRUE;
    }

    context = NULL;
    line = wcstok_s(output, L"\r\n", &context);
    while (line) {
        wchar_t* first_tab = wcschr(line, L'\t');
        wchar_t* second_tab = first_tab ? wcschr(first_tab + 1, L'\t') : NULL;

        if (first_tab && second_tab) {
            wchar_t* added_value;
            wchar_t* removed_value;
            wchar_t* path_value;
            wchar_t parsed_path[2048];
            wchar_t* end;
            CommitDiffStat stat_entry;

            *first_tab = L'\0';
            *second_tab = L'\0';
            added_value = line;
            removed_value = first_tab + 1;
            path_value = second_tab + 1;

            ZeroMemory(&stat_entry, sizeof(stat_entry));
            if ((added_value[0] == L'-' && added_value[1] == L'\0')
                || (removed_value[0] == L'-' && removed_value[1] == L'\0')) {
                stat_entry.binary = TRUE;
            } else {
                stat_entry.added = wcstol(added_value, &end, 10);
                if (!end || *end != L'\0') {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
                stat_entry.removed = wcstol(removed_value, &end, 10);
                if (!end || *end != L'\0') {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
            }

            if (!unquote_git_status_path(path_value, parsed_path, ARRAYSIZE(parsed_path))) {
                line = wcstok_s(NULL, L"\r\n", &context);
                continue;
            }
            normalize_commit_pathspec(parsed_path, ARRAYSIZE(parsed_path));

            if (parsed_path[0]) {
                if (current_count == current_capacity) {
                    size_t next_capacity = current_capacity ? current_capacity * 2 : 256;
                    CommitDiffStat* next_stats = (CommitDiffStat*)realloc(current_stats, next_capacity * sizeof(CommitDiffStat));
                    if (!next_stats) {
                        *stats = current_stats;
                        *count = current_count;
                        *capacity = current_capacity;
                        return FALSE;
                    }
                    current_stats = next_stats;
                    current_capacity = next_capacity;
                }
                StringCchCopyW(current_stats[current_count].path, ARRAYSIZE(current_stats[current_count].path), parsed_path);
                current_stats[current_count].added = stat_entry.added;
                current_stats[current_count].removed = stat_entry.removed;
                current_stats[current_count].binary = stat_entry.binary;
                ++current_count;
            }
        }

        line = wcstok_s(NULL, L"\r\n", &context);
    }

    *stats = current_stats;
    *count = current_count;
    *capacity = current_capacity;
    return TRUE;
}

static void collect_commit_diff_stats(const wchar_t* repo_path, CommitStatusEntry* entries, size_t entry_count) {
    CommitDiffStat* stats = NULL;
    size_t stat_count = 0;
    size_t stat_capacity = 0;
    wchar_t* output;
    DWORD exit_code;
    size_t stat_index;
    size_t entry_index;
    size_t stats_needed = 0;

    if (!repo_path || !repo_path[0] || !entries || entry_count == 0) {
        return;
    }

    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        if (entries[entry_index].code[0] != L'?' && entries[entry_index].code[1] != L'?') {
            ++stats_needed;
        }
    }
    if (stats_needed == 0) {
        return;
    }

    /* One batched call for worktree-vs-index and one for index-vs-HEAD replaces
       two git invocations per changed path. --no-renames keeps the per-path
       totals identical to the previous pathspec-limited queries. */
    output = NULL;
    if (run_git_capture(repo_path, L"diff --numstat --no-renames", &output, &exit_code) && exit_code == 0 && output) {
        append_commit_diff_stats(output, &stats, &stat_count, &stat_capacity);
    }
    free(output);

    output = NULL;
    if (run_git_capture(repo_path, L"diff --numstat --cached --no-renames", &output, &exit_code) && exit_code == 0 && output) {
        append_commit_diff_stats(output, &stats, &stat_count, &stat_capacity);
    }
    free(output);

    if (stat_count > 1) {
        qsort(stats, stat_count, sizeof(CommitDiffStat), commit_diff_stat_compare_qsort);
    }

    stat_index = 0;
    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        long total_added = 0;
        long total_removed = 0;
        BOOL any = FALSE;
        BOOL binary = FALSE;

        if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
            continue;
        }

        while (stat_index < stat_count && _wcsicmp(stats[stat_index].path, entries[entry_index].path) < 0) {
            ++stat_index;
        }

        {
            size_t scan = stat_index;
            while (scan < stat_count && _wcsicmp(stats[scan].path, entries[entry_index].path) == 0) {
                any = TRUE;
                total_added += stats[scan].added;
                total_removed += stats[scan].removed;
                if (stats[scan].binary) {
                    binary = TRUE;
                }
                ++scan;
            }
        }

        if (!any) {
            continue;
        }

        if (binary) {
            entries[entry_index].binary = TRUE;
            entries[entry_index].added_lines = 0;
            entries[entry_index].removed_lines = 0;
        } else {
            entries[entry_index].binary = FALSE;
            entries[entry_index].added_lines = (int)total_added;
            entries[entry_index].removed_lines = (int)total_removed;
        }
    }

    free(stats);
}

static void collect_commit_status_entries(
    const wchar_t* repo_path,
    wchar_t* status_output,
    BOOL show_whole_project,
    const wchar_t* scope_prefix,
    const wchar_t* search_filter,
    CommitStatusEntry** entries_out,
    size_t* entry_count_out) {
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;
    size_t entry_capacity = 0;
    wchar_t* line;
    wchar_t* context;

    if (entries_out) {
        *entries_out = NULL;
    }
    if (entry_count_out) {
        *entry_count_out = 0;
    }
    if (!entries_out || !entry_count_out || !status_output) {
        return;
    }

    context = NULL;
    line = wcstok_s(status_output, L"\r\n", &context);
    while (line) {
        if (wcslen(line) >= 4) {
            wchar_t code[3];
            wchar_t* path = line + 3;
            while (*path == L' ') {
                ++path;
            }
            if (path[0]) {
                wchar_t full_path[2048];
                wchar_t filter_path[2048];
                wchar_t* slash;

                code[0] = line[0];
                code[1] = line[1];
                code[2] = L'\0';
                if (!unquote_git_status_path(path, full_path, ARRAYSIZE(full_path))) {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
                normalize_commit_pathspec(full_path, ARRAYSIZE(full_path));
                StringCchCopyW(filter_path, ARRAYSIZE(filter_path), full_path);
                slash = filter_path;
                while (*slash) {
                    if (*slash == L'\\') {
                        *slash = L'/';
                    }
                    ++slash;
                }
                if (!show_whole_project && scope_prefix && scope_prefix[0]
                    && _wcsnicmp(filter_path, scope_prefix, wcslen(scope_prefix)) != 0) {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }
                if (search_filter && search_filter[0] && !contains_case_insensitive(filter_path, search_filter)) {
                    line = wcstok_s(NULL, L"\r\n", &context);
                    continue;
                }

                if (entry_count == entry_capacity) {
                    size_t next_capacity = entry_capacity ? entry_capacity * 2 : 64;
                    CommitStatusEntry* next_entries = (CommitStatusEntry*)realloc(entries, next_capacity * sizeof(CommitStatusEntry));
                    if (!next_entries) {
                        break;
                    }
                    entries = next_entries;
                    entry_capacity = next_capacity;
                }
                ZeroMemory(&entries[entry_count], sizeof(entries[entry_count]));
                StringCchCopyW(entries[entry_count].code, ARRAYSIZE(entries[entry_count].code), code);
                StringCchCopyW(entries[entry_count].path, ARRAYSIZE(entries[entry_count].path), full_path);
                entries[entry_count].added_lines = 0;
                entries[entry_count].removed_lines = 0;
                entries[entry_count].binary = FALSE;
                ++entry_count;
            }
        }
        line = wcstok_s(NULL, L"\r\n", &context);
    }

    if (entry_count > 1) {
        qsort(entries, entry_count, sizeof(CommitStatusEntry), commit_status_entry_compare_qsort);
    }

#ifdef GITPRIME_BASELINE_DIFFSTATS
    collect_commit_diff_stats_per_file(repo_path, entries, entry_count);
#else
    collect_commit_diff_stats(repo_path, entries, entry_count);
#endif

    *entries_out = entries;
    *entry_count_out = entry_count;
}

static void refresh_commit_status(CommitWindowState* state) {
    wchar_t* output;
    wchar_t* context;
    DWORD exit_code;
    int item_count;
    int modified_count;
    int unversioned_count;
    BOOL show_whole_project;
    BOOL flash_controls;
    BOOL amend_checked;
    wchar_t search_filter[256];
    BOOL has_search_filter;

    if (!state) {
        return;
    }

    flash_controls = state->refresh_flash_pending;
    state->refresh_flash_pending = FALSE;
    if (flash_controls) {
        set_commit_controls_visible(state, FALSE);
        RedrawWindow(state->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    }

    state->suppress_file_list_invalidate = TRUE;
    clear_commit_file_rows(state);
    set_commit_list_checkboxes(state, TRUE);
    item_count = 0;
    modified_count = 0;
    unversioned_count = 0;
    amend_checked = commit_window_is_amend_checked(state);
    show_whole_project = (SendMessageW(GetDlgItem(state->hwnd, IDC_COMMIT_SHOW_PROJECT_ON), BM_GETCHECK, 0, 0) == BST_CHECKED);
    search_filter[0] = L'\0';
    has_search_filter = FALSE;
    if (state->filters) {
        wchar_t* trim;
        GetWindowTextW(state->filters, search_filter, ARRAYSIZE(search_filter));
        trim = search_filter;
        while (*trim == L' ' || *trim == L'\t') {
            ++trim;
        }
        if (trim != search_filter) {
            MoveMemory(search_filter, trim, (wcslen(trim) + 1) * sizeof(wchar_t));
        }
        {
            size_t len = wcslen(search_filter);
            while (len > 0 && (search_filter[len - 1] == L' ' || search_filter[len - 1] == L'\t')) {
                search_filter[len - 1] = L'\0';
                --len;
            }
        }
        has_search_filter = (search_filter[0] != L'\0');
    }

    output = NULL;
    append_commit_timing_log(L"commit status git uall begin");
    if (!run_git_capture(state->repo_path, L"status --short -uall", &output, &exit_code) || exit_code != 0 || !output) {
        commit_list_insert_row(state, L"Unable to load git status.", 0);
        state->suppress_file_list_invalidate = FALSE;
        set_commit_list_checkboxes(state, FALSE);
        state->modified_count = 0;
        state->unversioned_count = 0;
        SetWindowTextW(state->counts, L"Unable to load git status.");
        EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), FALSE);
        if (flash_controls) {
            set_commit_controls_visible(state, TRUE);
            RedrawWindow(state->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        }
        free(output);
        return;
    }
    append_commit_timing_log(L"commit status git uall end");

    state->has_synthetic_headers = FALSE;
    {
        typedef struct {
            wchar_t path[2048];
            wchar_t parent[2048];
            wchar_t name[260];
            wchar_t display_name[1024];
            wchar_t display_path[2048];
            int file_count;
            int direct_file_count;
            int shown_child_count;
            int total_added;
            int total_removed;
            int row_index;
            BOOL show;
            BOOL rendered;
            BOOL hidden_by_merge;
            int representative_index;
        } FolderInfo;
        CommitStatusEntry* entries = NULL;
        size_t entry_index = 0;
        size_t entry_count = 0;
        FolderInfo* folders = NULL;
        size_t folder_count = 0;
        size_t folder_capacity = 0;

        append_commit_timing_log(L"commit status collect begin");
        collect_commit_status_entries(
            state->repo_path,
            output,
            show_whole_project,
            state->scope_prefix,
            has_search_filter ? search_filter : NULL,
            &entries,
            &entry_count);
        append_commit_timing_log(L"commit status collect end");

        {
            size_t entry_index;
            size_t folder_index;

            if (entry_count > 1000) {
                for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                    int row;
                    const wchar_t* status_caption;
                    wchar_t added[32];
                    wchar_t removed[32];

                    row = commit_list_insert_row(state, entries[entry_index].path, (LPARAM)duplicate_commit_path(entries[entry_index].path));
                    if (row < 0) {
                        continue;
                    }

                    status_caption = commit_status_caption_with_stats(
                        entries[entry_index].code,
                        entries[entry_index].added_lines,
                        entries[entry_index].removed_lines);
                    commit_list_set_text(state, row, 1, (wchar_t*)path_extension(entries[entry_index].path));
                    commit_list_set_text(state, row, 2, (wchar_t*)status_caption);

                    if (entries[entry_index].binary) {
                        set_binary_size_cells(
                            state->repo_path,
                            entries[entry_index].path,
                            entries[entry_index].code,
                            added,
                            ARRAYSIZE(added),
                            removed,
                            ARRAYSIZE(removed));
                    } else if (wcscmp(status_caption, L"EDIT") == 0) {
                        StringCchCopyW(added, ARRAYSIZE(added), L"-");
                        StringCchCopyW(removed, ARRAYSIZE(removed), L"-");
                    } else {
                        if (entries[entry_index].added_lines > 0) {
                            StringCchPrintfW(added, ARRAYSIZE(added), L"%d", entries[entry_index].added_lines);
                        } else {
                            StringCchCopyW(added, ARRAYSIZE(added), L"");
                        }
                        if (entries[entry_index].removed_lines > 0) {
                            StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", entries[entry_index].removed_lines);
                        } else {
                            StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                        }
                    }

                    commit_list_set_text(state, row, 3, added);
                    commit_list_set_text(state, row, 4, removed);
                    commit_list_set_check(state, row, TRUE);

                    if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
                        ++unversioned_count;
                    } else {
                        ++modified_count;
                    }
                    ++item_count;
                }
                goto rendered_status_entries;
            }

            for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                wchar_t path_copy[2048];
                wchar_t* component_context;
                wchar_t* component;
                wchar_t folder_path[2048];
                wchar_t parent_path[2048];

                StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
                folder_path[0] = L'\0';
                parent_path[0] = L'\0';
                component_context = NULL;
                component = wcstok_s(path_copy, L"/\\", &component_context);
                while (component) {
                    wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
                    size_t i;
                    int folder_at = -1;
                    if (!peek) {
                        for (i = 0; i < folder_count; ++i) {
                            if (_wcsicmp(folders[i].path, parent_path) == 0) {
                                ++folders[i].direct_file_count;
                                break;
                            }
                        }
                        break;
                    }
                    if (folder_path[0]) {
                        StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
                    }
                    StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);
                    for (i = 0; i < folder_count; ++i) {
                        if (_wcsicmp(folders[i].path, folder_path) == 0) {
                            folder_at = (int)i;
                            break;
                        }
                    }
                    if (folder_at < 0) {
                        if (folder_count == folder_capacity) {
                            size_t next_capacity = folder_capacity ? folder_capacity * 2 : 32;
                            FolderInfo* next_folders = (FolderInfo*)realloc(folders, next_capacity * sizeof(FolderInfo));
                            if (!next_folders) {
                                break;
                            }
                            folders = next_folders;
                            folder_capacity = next_capacity;
                        }
                        folder_at = (int)folder_count;
                        ZeroMemory(&folders[folder_count], sizeof(folders[folder_count]));
                        StringCchCopyW(folders[folder_count].path, ARRAYSIZE(folders[folder_count].path), folder_path);
                        StringCchCopyW(folders[folder_count].parent, ARRAYSIZE(folders[folder_count].parent), parent_path);
                        StringCchCopyW(folders[folder_count].name, ARRAYSIZE(folders[folder_count].name), component);
                        StringCchCopyW(folders[folder_count].display_name, ARRAYSIZE(folders[folder_count].display_name), component);
                        StringCchCopyW(folders[folder_count].display_path, ARRAYSIZE(folders[folder_count].display_path), folder_path);
                        folders[folder_count].row_index = -1;
                        folders[folder_count].representative_index = (int)folder_count;
                        ++folder_count;
                    }
                    if (folder_at >= 0) {
                        ++folders[folder_at].file_count;
                    }
                    StringCchCopyW(parent_path, ARRAYSIZE(parent_path), folder_path);
                    component = peek;
                }
            }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                int name_len = (int)wcslen(folders[folder_index].name);
                int hidden_cost = folders[folder_index].file_count * (name_len + 1);
                int shown_cost = (name_len + 1) + 1; /* 1 char overhead for extra node */
                folders[folder_index].show = (hidden_cost > shown_cost);
                folders[folder_index].shown_child_count = 0;
            }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                if (folders[folder_index].show && folders[folder_index].parent[0]) {
                    size_t i;
                    for (i = 0; i < folder_count; ++i) {
                        if (_wcsicmp(folders[i].path, folders[folder_index].parent) == 0) {
                            ++folders[i].shown_child_count;
                            break;
                        }
                    }
                }
            }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                size_t current = folder_index;
                if (!folders[current].show || folders[current].hidden_by_merge) {
                    continue;
                }
                while (folders[current].show && folders[current].shown_child_count == 1 && folders[current].direct_file_count == 0) {
                    size_t i;
                    int child = -1;
                    for (i = 0; i < folder_count; ++i) {
                        if (folders[i].show && _wcsicmp(folders[i].parent, folders[current].path) == 0) {
                            child = (int)i;
                            break;
                        }
                    }
                    if (child < 0) {
                        break;
                    }
                    folders[child].hidden_by_merge = TRUE;
                    folders[child].representative_index = (int)folder_index;
                    StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), L"/");
                    StringCchCatW(folders[folder_index].display_name, ARRAYSIZE(folders[folder_index].display_name), folders[child].name);
                    StringCchCopyW(folders[folder_index].display_path, ARRAYSIZE(folders[folder_index].display_path), folders[child].path);
                    current = (size_t)child;
                }
            }

            {
                int pass;
                for (pass = 0; pass < 2; ++pass) {
                    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                        BOOL has_folder = (wcschr(entries[entry_index].path, L'/') || wcschr(entries[entry_index].path, L'\\')) ? TRUE : FALSE;
                        if ((pass == 0 && has_folder) || (pass == 1 && !has_folder)) {
                            continue;
                        }
                wchar_t path_copy[2048];
                wchar_t* component_context;
                wchar_t* component;
                wchar_t folder_path[2048];
                wchar_t pending_prefix[2048];
                int visible_depth = 0;
                BOOL ancestor_collapsed = FALSE;
                const wchar_t* file_name = NULL;
                int row;

                StringCchCopyW(path_copy, ARRAYSIZE(path_copy), entries[entry_index].path);
                folder_path[0] = L'\0';
                pending_prefix[0] = L'\0';
                component_context = NULL;
                component = wcstok_s(path_copy, L"/\\", &component_context);
                while (component) {
                    wchar_t* peek = wcstok_s(NULL, L"/\\", &component_context);
                    if (!peek) {
                        file_name = component;
                        break;
                    }

                    if (folder_path[0]) {
                        StringCchCatW(folder_path, ARRAYSIZE(folder_path), L"/");
                    }
                    StringCchCatW(folder_path, ARRAYSIZE(folder_path), component);

                    {
                        int at = -1;
                        size_t i;
                        for (i = 0; i < folder_count; ++i) {
                            if (_wcsicmp(folders[i].path, folder_path) == 0) {
                                at = (int)i;
                                break;
                            }
                        }
                        if (at >= 0 && folders[at].show) {
                            if (folders[at].hidden_by_merge) {
                                component = peek;
                                continue;
                            }
                            folders[at].total_added += entries[entry_index].added_lines;
                            folders[at].total_removed += entries[entry_index].removed_lines;
                            if (!folders[at].rendered && !ancestor_collapsed) {
                                BOOL collapsed = is_folder_collapsed(state, folders[at].display_path);
                                wchar_t folder_label[2100];
                                if (collapsed) {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [+] (%dfiles)",
                                        pending_prefix,
                                        folders[at].display_name,
                                        folders[at].file_count);
                                } else {
                                    StringCchPrintfW(
                                        folder_label,
                                        ARRAYSIZE(folder_label),
                                        L"%s%s/ [-]",
                                        pending_prefix,
                                        folders[at].display_name);
                                }
                                row = commit_list_insert_row(state, folder_label, ((LPARAM)duplicate_commit_path(folders[at].display_path)) | 1);
                                if (row >= 0) {
                                    commit_list_set_text(state, row, 2, L"");
                                    commit_list_set_check(state, row, TRUE);
                                    state->rows[row].tree_depth = visible_depth;
                                    state->rows[row].is_folder_row = TRUE;
                                    folders[at].row_index = row;
                                    state->has_synthetic_headers = TRUE;
                                }
                            }
                            folders[at].rendered = TRUE;
                            if (is_folder_collapsed(state, folders[at].display_path)) {
                                ancestor_collapsed = TRUE;
                            }
                            ++visible_depth;
                            pending_prefix[0] = L'\0';
                        } else {
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), component);
                            StringCchCatW(pending_prefix, ARRAYSIZE(pending_prefix), L"/");
                        }
                    }

                    component = peek;
                }

                if (ancestor_collapsed || !file_name || !file_name[0]) {
                    continue;
                }
                {
                    wchar_t display_path[2100];
                    StringCchPrintfW(display_path, ARRAYSIZE(display_path), L"%s%s", pending_prefix, file_name);
                    row = commit_list_insert_row(state, display_path, (LPARAM)duplicate_commit_path(entries[entry_index].path));
                    if (row < 0) {
                        continue;
                    }
                    state->rows[row].tree_depth = visible_depth;
                }
                {
                    const wchar_t* status_caption = commit_status_caption_with_stats(
                        entries[entry_index].code,
                        entries[entry_index].added_lines,
                        entries[entry_index].removed_lines);
                    wchar_t added[32];
                    wchar_t removed[32];

                    commit_list_set_text(state, row, 1, (wchar_t*)path_extension(entries[entry_index].path));
                    commit_list_set_text(state, row, 2, (wchar_t*)status_caption);
                    if (entries[entry_index].binary) {
                        set_binary_size_cells(
                            state->repo_path,
                            entries[entry_index].path,
                            entries[entry_index].code,
                            added,
                            ARRAYSIZE(added),
                            removed,
                            ARRAYSIZE(removed));
                    } else if (wcscmp(status_caption, L"EDIT") == 0) {
                        StringCchCopyW(added, ARRAYSIZE(added), L"-");
                        StringCchCopyW(removed, ARRAYSIZE(removed), L"-");
                    } else {
                        if (entries[entry_index].added_lines > 0) {
                            StringCchPrintfW(added, ARRAYSIZE(added), L"%d", entries[entry_index].added_lines);
                        } else {
                            StringCchCopyW(added, ARRAYSIZE(added), L"");
                        }
                        if (entries[entry_index].removed_lines > 0) {
                            StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", entries[entry_index].removed_lines);
                        } else {
                            StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                        }
                    }
                    commit_list_set_text(state, row, 3, added);
                    commit_list_set_text(state, row, 4, removed);
                }
                commit_list_set_check(state, row, TRUE);

                if (entries[entry_index].code[0] == L'?' || entries[entry_index].code[1] == L'?') {
                    ++unversioned_count;
                } else {
                    ++modified_count;
                }
                ++item_count;
                    }
                    }
                }

            for (folder_index = 0; folder_index < folder_count; ++folder_index) {
                if (folders[folder_index].row_index >= 0 && is_folder_collapsed(state, folders[folder_index].display_path)) {
                    wchar_t added[32];
                    wchar_t removed[32];
                    if (folders[folder_index].total_added > 0) {
                        StringCchPrintfW(added, ARRAYSIZE(added), L"%d", folders[folder_index].total_added);
                    } else {
                        StringCchCopyW(added, ARRAYSIZE(added), L"");
                    }
                    if (folders[folder_index].total_removed > 0) {
                        StringCchPrintfW(removed, ARRAYSIZE(removed), L"%d", folders[folder_index].total_removed);
                    } else {
                        StringCchCopyW(removed, ARRAYSIZE(removed), L"");
                    }
                    commit_list_set_text(state, folders[folder_index].row_index, 3, added);
                    commit_list_set_text(state, folders[folder_index].row_index, 4, removed);
                }
            }
        }

rendered_status_entries:
        free(folders);
        free(entries);
    }

    if (amend_checked) {
        wchar_t* amend_output;
        DWORD amend_exit_code;

        amend_output = NULL;
        if (run_git_capture(state->repo_path, L"show --pretty=format: --name-status --no-renames HEAD", &amend_output, &amend_exit_code)
            && amend_exit_code == 0 && amend_output) {
            wchar_t* amend_mutable = amend_output;
            wchar_t* amend_line = wcstok_s(amend_mutable, L"\r\n", &context);
            while (amend_line) {
                if (wcslen(amend_line) >= 3) {
                    wchar_t code = amend_line[0];
                    wchar_t* path = amend_line + 1;
                    int row;
                    while (*path == L' ' || *path == L'\t') {
                        ++path;
                    }

                    if (path[0] && !commit_list_has_path(state, path)) {
                        if (has_search_filter && !contains_case_insensitive(path, search_filter)) {
                            amend_line = wcstok_s(NULL, L"\r\n", &context);
                            continue;
                        }
                        row = commit_list_insert_row(state, path, (LPARAM)duplicate_commit_path(path));
                        commit_list_set_text(state, row, 1, (wchar_t*)path_extension(path));
                        commit_list_set_text(state, row, 2, (wchar_t*)amend_code_caption(code));
                        commit_list_set_check(state, row, TRUE);
                        ++modified_count;
                        ++item_count;
                    }
                }
                amend_line = wcstok_s(NULL, L"\r\n", &context);
            }
        }
        free(amend_output);
    }

    if (item_count == 0 && commit_list_row_count(state) == 0) {
        commit_list_insert_row(state, has_search_filter ? L"No changes match the current search." : L"No changes", 0);
        set_commit_list_checkboxes(state, FALSE);
    }

    state->modified_count = modified_count;
    state->unversioned_count = unversioned_count;
    update_commit_counts_from_state(state);
    apply_commit_sort(state);
    state->suppress_file_list_invalidate = FALSE;
    update_commit_submit_enabled(state);
    if (flash_controls) {
        set_commit_controls_visible(state, TRUE);
        RedrawWindow(state->hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    }
    if (state->file_list) {
        InvalidateRect(state->file_list, NULL, TRUE);
    }
    free(output);
}

static void schedule_commit_status_refresh(CommitWindowState* state) {
    if (!state || !state->hwnd) {
        return;
    }
    SetTimer(state->hwnd, IDT_COMMIT_STATUS_REFRESH, 16, NULL);
}

static void normalize_commit_pathspec(wchar_t* path, size_t path_count) {
    wchar_t* rename_marker;
    wchar_t* candidate;

    if (!path || !path[0]) {
        return;
    }

    rename_marker = wcsstr(path, L" -> ");
    if (!rename_marker) {
        return;
    }

    candidate = rename_marker + 4;
    while (*candidate == L' ') {
        ++candidate;
    }

    if (*candidate) {
        StringCchCopyW(path, path_count, candidate);
    }
}

static BOOL write_utf8_pathspec(FILE* file, const wchar_t* path) {
    int utf8_length;
    char* utf8_path;
    BOOL ok;

    if (!file || !path || !path[0]) {
        return FALSE;
    }

    utf8_length = WideCharToMultiByte(CP_UTF8, 0, path, -1, NULL, 0, NULL, NULL);
    if (utf8_length <= 1) {
        return FALSE;
    }

    utf8_path = (char*)malloc((size_t)utf8_length);
    if (!utf8_path) {
        return FALSE;
    }

    ok = WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8_path, utf8_length, NULL, NULL) > 0
        && fwrite(utf8_path, 1, (size_t)utf8_length, file) == (size_t)utf8_length;
    free(utf8_path);
    return ok;
}

static BOOL repo_has_gitattributes(CommitWindowState* state) {
    wchar_t attributes_path[MAX_PATH];

    if (!state || !state->repo_path[0]) {
        return TRUE;
    }
    if (FAILED(StringCchPrintfW(attributes_path, ARRAYSIZE(attributes_path), L"%s\\.gitattributes", state->repo_path))) {
        return TRUE;
    }
    return GetFileAttributesW(attributes_path) != INVALID_FILE_ATTRIBUTES;
}

static void fast_stage_path_list_free(FastStagePathList* list) {
    size_t i;

    if (!list) {
        return;
    }
    for (i = 0; i < list->path_count; ++i) {
        free(list->paths ? list->paths[i] : NULL);
        free(list->hashes ? list->hashes[i] : NULL);
    }
    free(list->paths);
    free(list->hashes);
    ZeroMemory(list, sizeof(*list));
}

static BOOL fast_stage_path_list_append(FastStagePathList* list, const char* path, size_t path_len) {
    char* copy;
    char** next_paths;
    char** next_hashes;
    size_t next_capacity;

    if (!list || !path || path_len == 0) {
        return TRUE;
    }
    if (list->path_count == list->path_capacity) {
        next_capacity = list->path_capacity == 0 ? 1024 : list->path_capacity * 2;
        next_paths = (char**)realloc(list->paths, next_capacity * sizeof(char*));
        if (!next_paths) {
            return FALSE;
        }
        list->paths = next_paths;
        next_hashes = (char**)realloc(list->hashes, next_capacity * sizeof(char*));
        if (!next_hashes) {
            return FALSE;
        }
        list->hashes = next_hashes;
        while (list->path_capacity < next_capacity) {
            list->paths[list->path_capacity] = NULL;
            list->hashes[list->path_capacity] = NULL;
            ++list->path_capacity;
        }
    }

    copy = (char*)malloc(path_len + 1);
    if (!copy) {
        return FALSE;
    }
    memcpy(copy, path, path_len);
    copy[path_len] = '\0';
    list->paths[list->path_count] = copy;
    list->hashes[list->path_count] = NULL;
    ++list->path_count;
    return TRUE;
}

static BOOL read_file_bytes(const wchar_t* path, char** bytes_out, size_t* size_out) {
    HANDLE file;
    LARGE_INTEGER size;
    char* bytes;
    DWORD read_total = 0;
    DWORD read_now;

    if (bytes_out) {
        *bytes_out = NULL;
    }
    if (size_out) {
        *size_out = 0;
    }
    if (!path || !bytes_out || !size_out) {
        return FALSE;
    }

    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 || size.QuadPart > 0x7fffffff) {
        CloseHandle(file);
        return FALSE;
    }

    bytes = (char*)malloc((size_t)size.QuadPart + 1);
    if (!bytes) {
        CloseHandle(file);
        return FALSE;
    }

    while (read_total < (DWORD)size.QuadPart) {
        if (!ReadFile(file, bytes + read_total, (DWORD)size.QuadPart - read_total, &read_now, NULL) || read_now == 0) {
            free(bytes);
            CloseHandle(file);
            return FALSE;
        }
        read_total += read_now;
    }
    CloseHandle(file);
    bytes[read_total] = '\0';
    *bytes_out = bytes;
    *size_out = read_total;
    return TRUE;
}

static BOOL make_temp_file_path(const wchar_t* prefix, wchar_t* path, size_t path_count) {
    wchar_t temp_path[MAX_PATH];

    if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path)) {
        return FALSE;
    }
    return GetTempFileNameW(temp_path, prefix, 0, path) != 0 && path_count > 0;
}

static BOOL run_git_redirect_files(const wchar_t* repo_path, const wchar_t* arguments, const wchar_t* stdin_file, const wchar_t* stdout_file, DWORD* exit_code) {
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    SECURITY_ATTRIBUTES security;
    HANDLE input = NULL;
    HANDLE output = NULL;
    HANDLE error_output = NULL;
    wchar_t quoted_git[MAX_PATH * 2];
    wchar_t quoted_repo[MAX_PATH * 2];
    wchar_t command[8192];
    wchar_t* mutable_command;
    BOOL ok;

    if (exit_code) {
        *exit_code = 1;
    }
    if (!quote_argument(GIT_EXE, quoted_git, ARRAYSIZE(quoted_git)) || !quote_argument(repo_path, quoted_repo, ARRAYSIZE(quoted_repo))) {
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(command, ARRAYSIZE(command), L"%s -C %s %s", quoted_git, quoted_repo, arguments))) {
        return FALSE;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    input = stdin_file
        ? CreateFileW(stdin_file, GENERIC_READ, FILE_SHARE_READ, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)
        : CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    output = stdout_file
        ? CreateFileW(stdout_file, GENERIC_WRITE, FILE_SHARE_READ, &security, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL)
        : CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    error_output = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (input == INVALID_HANDLE_VALUE || output == INVALID_HANDLE_VALUE || error_output == INVALID_HANDLE_VALUE) {
        if (input && input != INVALID_HANDLE_VALUE) CloseHandle(input);
        if (output && output != INVALID_HANDLE_VALUE) CloseHandle(output);
        if (error_output && error_output != INVALID_HANDLE_VALUE) CloseHandle(error_output);
        return FALSE;
    }

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    startup_info.hStdInput = input;
    startup_info.hStdOutput = output;
    startup_info.hStdError = error_output;

    mutable_command = duplicate_wide(command);
    if (!mutable_command) {
        CloseHandle(input);
        CloseHandle(output);
        CloseHandle(error_output);
        return FALSE;
    }
    ZeroMemory(&process_info, sizeof(process_info));
    ++g_git_process_count;
    ok = CreateProcessW(NULL, mutable_command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup_info, &process_info);
    free(mutable_command);
    CloseHandle(input);
    CloseHandle(output);
    CloseHandle(error_output);
    if (!ok) {
        return FALSE;
    }

    while (WaitForSingleObject(process_info.hProcess, 20) == WAIT_TIMEOUT) {
        pump_ui_messages();
    }
    pump_ui_messages();
    if (exit_code) {
        GetExitCodeProcess(process_info.hProcess, exit_code);
    }
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return TRUE;
}

static DWORD WINAPI fast_stage_worker_proc(LPVOID param) {
    FastStageWorker* worker = (FastStageWorker*)param;

    if (!worker) {
        return 1;
    }
    if (!run_git_redirect_files(
        worker->repo_path,
        L"-c core.compression=0 hash-object -w --no-filters --stdin-paths",
        worker->input_file,
        worker->output_file,
        &worker->exit_code)) {
        worker->exit_code = 1;
    }
    return worker->exit_code;
}

static BOOL load_untracked_paths_for_fast_stage(CommitWindowState* state, FastStagePathList* paths) {
    wchar_t list_file[MAX_PATH];
    char* bytes = NULL;
    size_t size = 0;
    size_t start = 0;
    size_t i;
    DWORD exit_code;

    if (!make_temp_file_path(L"gpl", list_file, ARRAYSIZE(list_file))) {
        return FALSE;
    }
    append_commit_timing_log(L"fast stage ls-files begin");
    if (!run_git_redirect_files(state->repo_path, L"ls-files -o -z --exclude-standard", NULL, list_file, &exit_code) || exit_code != 0) {
        DeleteFileW(list_file);
        return FALSE;
    }
    append_commit_timing_log(L"fast stage ls-files end");
    if (!read_file_bytes(list_file, &bytes, &size)) {
        DeleteFileW(list_file);
        return FALSE;
    }
    DeleteFileW(list_file);

    for (i = 0; i <= size; ++i) {
        if (i == size || bytes[i] == '\0') {
            if (!fast_stage_path_list_append(paths, bytes + start, i - start)) {
                free(bytes);
                return FALSE;
            }
            start = i + 1;
        }
    }
    free(bytes);
    return TRUE;
}

static BOOL read_worker_hashes(FastStagePathList* paths, size_t worker_index, size_t worker_count, const wchar_t* output_file) {
    char* bytes = NULL;
    char* line;
    char* next;
    size_t size = 0;
    size_t path_index = worker_index;

    if (!read_file_bytes(output_file, &bytes, &size)) {
        return FALSE;
    }
    line = bytes;
    while (line && *line && path_index < paths->path_count) {
        next = strchr(line, '\n');
        if (next) {
            *next = '\0';
        }
        if (strlen(line) >= 40) {
            paths->hashes[path_index] = _strdup(line);
            if (!paths->hashes[path_index]) {
                free(bytes);
                return FALSE;
            }
        }
        path_index += worker_count;
        line = next ? next + 1 : NULL;
    }
    free(bytes);
    return TRUE;
}

static BOOL write_fast_stage_worker_input(FastStagePathList* paths, size_t worker_index, size_t worker_count, const wchar_t* input_file) {
    HANDLE file;
    size_t i;
    DWORD written;

    file = CreateFileW(input_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    for (i = worker_index; i < paths->path_count; i += worker_count) {
        size_t len = strlen(paths->paths[i]);
        if (!WriteFile(file, paths->paths[i], (DWORD)len, &written, NULL)
            || written != (DWORD)len
            || !WriteFile(file, "\n", 1, &written, NULL)
            || written != 1) {
            CloseHandle(file);
            return FALSE;
        }
    }
    CloseHandle(file);
    return TRUE;
}

static BOOL write_fast_stage_index_info(FastStagePathList* paths, const wchar_t* index_file) {
    HANDLE file;
    size_t i;
    DWORD written;

    file = CreateFileW(index_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    for (i = 0; i < paths->path_count; ++i) {
        char prefix[80];
        int prefix_len;
        size_t path_len;

        if (!paths->hashes[i] || strlen(paths->hashes[i]) < 40) {
            CloseHandle(file);
            return FALSE;
        }
        prefix_len = sprintf(prefix, "100644 %.40s\t", paths->hashes[i]);
        path_len = strlen(paths->paths[i]);
        if (!WriteFile(file, prefix, (DWORD)prefix_len, &written, NULL)
            || written != (DWORD)prefix_len
            || !WriteFile(file, paths->paths[i], (DWORD)path_len, &written, NULL)
            || written != (DWORD)path_len
            || !WriteFile(file, "\n", 1, &written, NULL)
            || written != 1) {
            CloseHandle(file);
            return FALSE;
        }
    }
    CloseHandle(file);
    return TRUE;
}

static BOOL fast_stage_initial_whole_project(CommitWindowState* state, int checked_count) {
    FastStagePathList paths;
    FastStageWorker* workers = NULL;
    HANDLE* threads = NULL;
    SYSTEM_INFO system_info;
    wchar_t index_file[MAX_PATH];
    wchar_t log_line[256];
    DWORD exit_code;
    DWORD worker_count;
    DWORD i;
    BOOL ok = FALSE;

    ZeroMemory(&paths, sizeof(paths));
    if (!load_untracked_paths_for_fast_stage(state, &paths)) {
        goto cleanup;
    }
    if (paths.path_count == 0 || (int)paths.path_count != checked_count) {
        goto cleanup;
    }

    GetSystemInfo(&system_info);
    worker_count = system_info.dwNumberOfProcessors;
    if (worker_count < 2) {
        worker_count = 2;
    }
    if (worker_count > 8) {
        worker_count = 8;
    }
    if (paths.path_count < worker_count) {
        worker_count = (DWORD)paths.path_count;
    }
    if (worker_count == 0) {
        goto cleanup;
    }

    if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"fast stage workers=%lu paths=%lu", (unsigned long)worker_count, (unsigned long)paths.path_count))) {
        goto cleanup;
    }
    append_commit_timing_log(log_line);

    workers = (FastStageWorker*)calloc(worker_count, sizeof(FastStageWorker));
    threads = (HANDLE*)calloc(worker_count, sizeof(HANDLE));
    if (!workers || !threads) {
        goto cleanup;
    }

    append_commit_timing_log(L"fast stage hash begin");
    for (i = 0; i < worker_count; ++i) {
        StringCchCopyW(workers[i].repo_path, ARRAYSIZE(workers[i].repo_path), state->repo_path);
        if (!make_temp_file_path(L"gpi", workers[i].input_file, ARRAYSIZE(workers[i].input_file))
            || !make_temp_file_path(L"gpo", workers[i].output_file, ARRAYSIZE(workers[i].output_file))
            || !write_fast_stage_worker_input(&paths, i, worker_count, workers[i].input_file)) {
            goto cleanup;
        }
        threads[i] = CreateThread(NULL, 0, fast_stage_worker_proc, &workers[i], 0, NULL);
        if (!threads[i]) {
            goto cleanup;
        }
    }

    while (WaitForMultipleObjects(worker_count, threads, TRUE, 20) == WAIT_TIMEOUT) {
        pump_ui_messages();
    }
    pump_ui_messages();
    append_commit_timing_log(L"fast stage hash end");

    for (i = 0; i < worker_count; ++i) {
        if (workers[i].exit_code != 0 || !read_worker_hashes(&paths, i, worker_count, workers[i].output_file)) {
            goto cleanup;
        }
    }

    if (!make_temp_file_path(L"gpx", index_file, ARRAYSIZE(index_file))) {
        goto cleanup;
    }
    append_commit_timing_log(L"fast stage index-info build begin");
    if (!write_fast_stage_index_info(&paths, index_file)) {
        DeleteFileW(index_file);
        goto cleanup;
    }
    append_commit_timing_log(L"fast stage index-info build end");

    append_commit_timing_log(L"fast stage update-index begin");
    if (!run_git_redirect_files(state->repo_path, L"update-index --add --index-info", index_file, NULL, &exit_code) || exit_code != 0) {
        DeleteFileW(index_file);
        goto cleanup;
    }
    append_commit_timing_log(L"fast stage update-index end");
    DeleteFileW(index_file);
    ok = TRUE;

cleanup:
    if (threads) {
        for (i = 0; workers && i < worker_count; ++i) {
            if (threads[i]) {
                CloseHandle(threads[i]);
            }
            if (workers[i].input_file[0]) {
                DeleteFileW(workers[i].input_file);
            }
            if (workers[i].output_file[0]) {
                DeleteFileW(workers[i].output_file);
            }
        }
    }
    free(threads);
    free(workers);
    fast_stage_path_list_free(&paths);
    return ok;
}

static const wchar_t* fast_add_config_prefix(CommitWindowState* state) {
    return repo_has_gitattributes(state)
        ? L"-c core.safecrlf=false "
        : L"-c filter.lfs.required=false -c filter.lfs.clean= -c filter.lfs.smudge= -c filter.lfs.process= -c core.safecrlf=false ";
}

static BOOL repo_has_head_commit(CommitWindowState* state) {
    wchar_t* output = NULL;
    DWORD exit_code = 1;
    BOOL has_head;

    has_head = state
        && run_git_capture(state->repo_path, L"rev-parse --verify HEAD", &output, &exit_code)
        && exit_code == 0
        && output
        && output[0];
    free(output);
    return has_head;
}

static BOOL commit_whole_project_all_checked(CommitWindowState* state, int* checked_count_out) {
    int row_count;
    int i;
    int checked_count = 0;
    int pathable_count = 0;
    BOOL show_whole_project;

    if (checked_count_out) {
        *checked_count_out = 0;
    }
    if (!state || !state->hwnd) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        const wchar_t* item_path = commit_item_path_param(state, i);
        if (!item_path) {
            item_path = commit_item_folder_path_param(state, i);
        }
        if (!item_path || !item_path[0]) {
            continue;
        }
        ++pathable_count;
        if (commit_list_get_check(state, i)) {
            ++checked_count;
        }
    }

    if (checked_count_out) {
        *checked_count_out = checked_count;
    }
    show_whole_project = (SendMessageW(GetDlgItem(state->hwnd, IDC_COMMIT_SHOW_PROJECT_ON), BM_GETCHECK, 0, 0) == BST_CHECKED);
    return show_whole_project && pathable_count > 0 && pathable_count == checked_count;
}

static BOOL stage_checked_files(CommitWindowState* state, int* selected_count) {
    int row_count;
    int i;
    int checked_count;
    wchar_t pathspec_file[MAX_PATH];
    wchar_t temp_path[MAX_PATH];
    wchar_t quoted_pathspec_file[MAX_PATH * 2];
    wchar_t args[MAX_PATH * 2 + 128];
    wchar_t* output;
    DWORD exit_code;
    FILE* pathspec;

    if (selected_count) {
        *selected_count = 0;
    }

    row_count = commit_list_row_count(state);
    commit_whole_project_all_checked(state, &checked_count);
    if (checked_count == 0) {
        if (selected_count) {
            *selected_count = 0;
        }
        return TRUE;
    }

    if (commit_whole_project_all_checked(state, &checked_count)) {
        wchar_t add_args[1024];
        wchar_t log_line[1400];
        BOOL has_gitattributes = repo_has_gitattributes(state);
        output = NULL;
        append_commit_timing_log(L"stage whole project begin");
        if (FAILED(StringCchPrintfW(
            log_line,
            ARRAYSIZE(log_line),
            L"stage whole project has_gitattributes=%d",
            has_gitattributes ? 1 : 0))) {
            return FALSE;
        }
        append_commit_timing_log(log_line);
        if (FAILED(StringCchPrintfW(
            add_args,
            ARRAYSIZE(add_args),
            L"%sadd -A -- .",
            has_gitattributes
                ? L"-c core.safecrlf=false "
                : L"-c filter.lfs.required=false -c filter.lfs.clean= -c filter.lfs.smudge= -c filter.lfs.process= -c core.safecrlf=false "))) {
            return FALSE;
        }
        if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project args=%s", add_args))) {
            return FALSE;
        }
        append_commit_timing_log(log_line);
        if (!has_gitattributes && checked_count > 1000 && !repo_has_head_commit(state)) {
            append_commit_timing_log(L"stage whole project fast initial begin");
            if (fast_stage_initial_whole_project(state, checked_count)) {
                append_commit_timing_log(L"stage whole project fast initial end");
                if (selected_count) {
                    *selected_count = checked_count;
                }
                return TRUE;
            }
            append_commit_timing_log(L"stage whole project fast initial fallback");
        }
        if (!run_git_wait_silent(state->repo_path, add_args, &exit_code) || exit_code != 0) {
            wchar_t details[8192];
            if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project silent failed exit=%lu", (unsigned long)exit_code))) {
                return FALSE;
            }
            append_commit_timing_log(log_line);
            append_commit_timing_log(L"stage whole project fallback begin");
            run_git_capture(state->repo_path, add_args, &output, &exit_code);
            if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project fallback end exit=%lu", (unsigned long)exit_code))) {
                free(output);
                return FALSE;
            }
            append_commit_timing_log(log_line);
            if (output && output[0]) {
                StringCchPrintfW(
                    details,
                    ARRAYSIZE(details),
                    L"Unable to stage the whole project.\n\nGit command:\ngit -C \"%s\" %s\n\nGit output:\n%s",
                    state->repo_path,
                    add_args,
                    output);
            } else {
                StringCchPrintfW(
                    details,
                    ARRAYSIZE(details),
                    L"Unable to stage the whole project.\n\nGit command:\ngit -C \"%s\" %s",
                    state->repo_path,
                    add_args);
            }
            show_error_message(state->hwnd, L"Commit Failed", details);
            free(output);
            return FALSE;
        }
        if (FAILED(StringCchPrintfW(log_line, ARRAYSIZE(log_line), L"stage whole project silent exit=%lu", (unsigned long)exit_code))) {
            return FALSE;
        }
        append_commit_timing_log(log_line);
        append_commit_timing_log(L"stage whole project end");
        free(output);
        if (selected_count) {
            *selected_count = checked_count;
        }
        return TRUE;
    }

    GetTempPathW(ARRAYSIZE(temp_path), temp_path);
    if (!GetTempFileNameW(temp_path, L"gps", 0, pathspec_file)) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to create a temporary staging path file.");
        return FALSE;
    }

    pathspec = _wfopen(pathspec_file, L"wb");
    if (!pathspec) {
        DeleteFileW(pathspec_file);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to write the temporary staging path file.");
        return FALSE;
    }

    checked_count = 0;
    for (i = 0; i < row_count; ++i) {
        wchar_t path[2048];
        const wchar_t* item_path;

        if (!commit_list_get_check(state, i)) {
            continue;
        }

        path[0] = L'\0';
        item_path = commit_item_path_param(state, i);
        if (!item_path) {
            item_path = commit_item_folder_path_param(state, i);
        }
        if (item_path) {
            StringCchCopyW(path, ARRAYSIZE(path), item_path);
        }
        if (!path[0] || wcscmp(path, L"No changes") == 0 || wcscmp(path, L"Unable to load git status.") == 0) {
            continue;
        }

        normalize_commit_pathspec(path, ARRAYSIZE(path));
        if (!write_utf8_pathspec(pathspec, path)) {
            fclose(pathspec);
            DeleteFileW(pathspec_file);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to write a selected path for staging.");
            return FALSE;
        }
        ++checked_count;
    }

    fclose(pathspec);

    if (checked_count == 0) {
        DeleteFileW(pathspec_file);
        if (selected_count) {
            *selected_count = 0;
        }
        return TRUE;
    }

    if (!quote_argument(pathspec_file, quoted_pathspec_file, ARRAYSIZE(quoted_pathspec_file))) {
        DeleteFileW(pathspec_file);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to prepare the staging path file.");
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(
        args,
        ARRAYSIZE(args),
        L"%sadd -A --pathspec-from-file=%s --pathspec-file-nul",
        fast_add_config_prefix(state),
        quoted_pathspec_file))) {
        DeleteFileW(pathspec_file);
        show_error_message(state->hwnd, APP_TITLE, L"Staging command was too long.");
        return FALSE;
    }

    output = NULL;
    append_commit_timing_log(L"stage pathspec begin");
    if (!run_git_capture(state->repo_path, args, &output, &exit_code) || exit_code != 0) {
        wchar_t details[8192];
        if (output && output[0]) {
            StringCchPrintfW(
                details,
                ARRAYSIZE(details),
                L"Unable to stage selected paths.\n\nGit command:\ngit -C \"%s\" %s\n\nGit output:\n%s",
                state->repo_path,
                args,
                output);
        } else {
            StringCchPrintfW(
                details,
                ARRAYSIZE(details),
                L"Unable to stage selected paths.\n\nGit command:\ngit -C \"%s\" %s",
                state->repo_path,
                args);
        }
        show_error_message(state->hwnd, L"Commit Failed", details);
        free(output);
        DeleteFileW(pathspec_file);
        return FALSE;
    }

    append_commit_timing_log(L"stage pathspec end");
    free(output);
    DeleteFileW(pathspec_file);
    if (selected_count) {
        *selected_count = checked_count;
    }
    return TRUE;
}

static BOOL clear_staged_changes(CommitWindowState* state) {
    wchar_t* output;
    DWORD exit_code;

    output = NULL;
    if (!run_git_capture(state->repo_path, L"reset", &output, &exit_code) || exit_code != 0) {
        show_error_message(state->hwnd, L"Commit Failed", output ? output : L"Unable to reset staged files.");
        free(output);
        return FALSE;
    }

    free(output);
    return TRUE;
}

static void append_commit_timing_log(const wchar_t* label) {
    wchar_t temp_path[MAX_PATH];
    wchar_t log_path[MAX_PATH];
    wchar_t enabled[8];
    FILE* file;

    if (!label || !label[0]) {
        return;
    }
    if (GetEnvironmentVariableW(L"GITPRIME_TIMING_LOG", enabled, ARRAYSIZE(enabled)) == 0) {
        return;
    }
    if (!GetTempPathW(ARRAYSIZE(temp_path), temp_path)) {
        return;
    }
    if (FAILED(StringCchPrintfW(log_path, ARRAYSIZE(log_path), L"%sgitPrime_commit_timing.log", temp_path))) {
        return;
    }

    file = _wfopen(log_path, L"a, ccs=UTF-8");
    if (!file) {
        return;
    }
    fwprintf(file, L"%lu\t%s\n", (unsigned long)GetTickCount(), label);
    fclose(file);
}

static BOOL create_normal_commit_with_plumbing(CommitWindowState* state, const wchar_t* body_file, wchar_t** output_out) {
    wchar_t quoted_body_file[MAX_PATH * 2];
    wchar_t args[4096];
    wchar_t* tree_output = NULL;
    wchar_t* parent_output = NULL;
    wchar_t* commit_output = NULL;
    wchar_t* update_output = NULL;
    DWORD tree_exit = 1;
    DWORD parent_exit = 1;
    DWORD commit_exit = 1;
    DWORD update_exit = 1;
    BOOL has_parent;

    if (output_out) {
        *output_out = NULL;
    }
    if (!state || !body_file || !body_file[0]) {
        return FALSE;
    }
    if (!quote_argument(body_file, quoted_body_file, ARRAYSIZE(quoted_body_file))) {
        return FALSE;
    }

    append_commit_timing_log(L"write-tree begin");
    if (!run_git_capture(state->repo_path, L"-c core.compression=0 write-tree", &tree_output, &tree_exit) || tree_exit != 0 || !tree_output) {
        if (output_out) {
            *output_out = tree_output;
        } else {
            free(tree_output);
        }
        return FALSE;
    }
    append_commit_timing_log(L"write-tree end");
    trim_git_output_line(tree_output);
    if (!tree_output[0]) {
        free(tree_output);
        return FALSE;
    }

    append_commit_timing_log(L"rev-parse HEAD begin");
    has_parent = run_git_capture(state->repo_path, L"rev-parse --verify HEAD", &parent_output, &parent_exit)
        && parent_exit == 0
        && parent_output;
    append_commit_timing_log(L"rev-parse HEAD end");
    if (has_parent) {
        trim_git_output_line(parent_output);
        has_parent = parent_output[0] != L'\0';
    }

    if (has_parent) {
            if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"-c core.compression=0 commit-tree %s -p %s -F %s", tree_output, parent_output, quoted_body_file))) {
            free(tree_output);
            free(parent_output);
            return FALSE;
        }
    } else {
        if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"-c core.compression=0 commit-tree %s -F %s", tree_output, quoted_body_file))) {
            free(tree_output);
            free(parent_output);
            return FALSE;
        }
    }

    append_commit_timing_log(L"commit-tree begin");
    if (!run_git_capture(state->repo_path, args, &commit_output, &commit_exit) || commit_exit != 0 || !commit_output) {
        if (output_out) {
            *output_out = commit_output;
        } else {
            free(commit_output);
        }
        free(tree_output);
        free(parent_output);
        return FALSE;
    }
    append_commit_timing_log(L"commit-tree end");
    trim_git_output_line(commit_output);
    if (!commit_output[0]) {
        free(tree_output);
        free(parent_output);
        free(commit_output);
        return FALSE;
    }

    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"update-ref HEAD %s", commit_output))) {
        free(tree_output);
        free(parent_output);
        free(commit_output);
        return FALSE;
    }

    append_commit_timing_log(L"update-ref begin");
    if (!run_git_capture(state->repo_path, args, &update_output, &update_exit) || update_exit != 0) {
        if (output_out) {
            *output_out = update_output;
        } else {
            free(update_output);
        }
        free(tree_output);
        free(parent_output);
        free(commit_output);
        return FALSE;
    }
    append_commit_timing_log(L"update-ref end");

    free(tree_output);
    free(parent_output);
    free(commit_output);
    free(update_output);
    return TRUE;
}

static BOOL commit_should_show_progress(CommitWindowState* state) {
    const int file_threshold = 1000;
    const ULONGLONG size_threshold = 100ULL * 1024ULL * 1024ULL;
    int row_count;
    int i;
    int checked_files = 0;
    ULONGLONG total_size = 0;

    if (!state) {
        return FALSE;
    }

    row_count = commit_list_row_count(state);
    for (i = 0; i < row_count; ++i) {
        const wchar_t* path;
        ULONGLONG size = 0;
        CommitListRow* row = commit_list_row_at(state, i);
        if (!row || !row->checked || row->is_folder_row) {
            continue;
        }
        path = commit_item_path_param(state, i);
        if (!path || !path[0]) {
            continue;
        }
        ++checked_files;
        if (checked_files > file_threshold) {
            return TRUE;
        }
        if (get_file_size_from_worktree(state->repo_path, path, &size)) {
            total_size += size;
            if (total_size > size_threshold) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

static void perform_commit(CommitWindowState* state) {
    HWND message_edit;
    int length;
    int copied;
    wchar_t* message;
    wchar_t subject[512];
    wchar_t body_file[MAX_PATH];
    wchar_t args[4096];
    wchar_t* output;
    DWORD exit_code;
    FILE* temp;
    wchar_t temp_path[MAX_PATH];
    wchar_t* newline;
    int selected_count;
    BOOL amend;
    BOOL whole_project_all_checked;

    if (!commit_list_has_changes(state) && !commit_window_is_amend_checked(state)) {
        return;
    }

    message_edit = state->edit;
    if (!message_edit || !IsWindow(message_edit)) {
        message_edit = GetDlgItem(state->hwnd, IDC_COMMIT_MESSAGE);
    }
    if (!message_edit || !IsWindow(message_edit)) {
        show_error_message(state->hwnd, APP_TITLE, L"Commit message field is unavailable.");
        return;
    }
    state->edit = message_edit;

    length = GetWindowTextLengthW(message_edit);
    if (length < 0) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to read the commit message.");
        return;
    }

    message = (wchar_t*)calloc((size_t)length + 2, sizeof(wchar_t));
    if (!message) {
        show_error_message(state->hwnd, APP_TITLE, L"Out of memory.");
        return;
    }

    copied = GetWindowTextW(message_edit, message, length + 2);
    if (copied <= 0) {
        free(message);
        show_error_message(state->hwnd, L"Commit", L"Enter a commit message first.");
        return;
    }

    newline = wcspbrk(message, L"\r\n");
    if (newline) {
        StringCchCopyNW(subject, ARRAYSIZE(subject), message, newline - message);
    } else {
        StringCchCopyW(subject, ARRAYSIZE(subject), message);
    }

    if (!subject[0]) {
        free(message);
        show_error_message(state->hwnd, L"Commit", L"The first line must contain a commit subject.");
        return;
    }

    amend = commit_window_is_amend_checked(state);
    whole_project_all_checked = commit_whole_project_all_checked(state, NULL);
    state->progress_visible_for_operation = commit_should_show_progress(state);
    set_commit_operation_active(state, TRUE);
    show_commit_progress(state, L"Preparing commit...", 5);
    if (!whole_project_all_checked) {
        update_commit_progress(state, L"Clearing previous staged files...", 12);
        if (!clear_staged_changes(state)) {
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            return;
        }
    }
    selected_count = 0;
    update_commit_progress(state, whole_project_all_checked ? L"Indexing project files..." : L"Indexing selected files...", 55);
    if (!stage_checked_files(state, &selected_count)) {
        close_commit_progress(state);
        set_commit_operation_active(state, FALSE);
        free(message);
        return;
    }

    update_commit_progress(state, L"Writing commit message...", 65);
    GetTempPathW(ARRAYSIZE(temp_path), temp_path);
    GetTempFileNameW(temp_path, L"clg", 0, body_file);

    temp = _wfopen(body_file, L"wb");
    if (!temp) {
        close_commit_progress(state);
        set_commit_operation_active(state, FALSE);
        free(message);
        show_error_message(state->hwnd, APP_TITLE, L"Unable to create a temporary commit message file.");
        return;
    }

    {
        int utf8_length = WideCharToMultiByte(CP_UTF8, 0, message, -1, NULL, 0, NULL, NULL);
        char* utf8_message;

        if (utf8_length <= 0) {
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to encode commit message.");
            return;
        }

        utf8_message = (char*)malloc((size_t)utf8_length);
        if (!utf8_message) {
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Out of memory.");
            return;
        }

        if (WideCharToMultiByte(CP_UTF8, 0, message, -1, utf8_message, utf8_length, NULL, NULL) <= 0) {
            free(utf8_message);
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to encode commit message.");
            return;
        }

        if (fwrite(utf8_message, 1, (size_t)(utf8_length - 1), temp) != (size_t)(utf8_length - 1)) {
            free(utf8_message);
            fclose(temp);
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            free(message);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to write the temporary commit message file.");
            return;
        }

        free(utf8_message);
    }
    fclose(temp);
    free(message);

    output = NULL;
    update_commit_progress(state, L"Creating commit...", 95);
    if (amend) {
        StringCchPrintfW(args, ARRAYSIZE(args), L"commit --quiet --amend -F \"%s\"", body_file);
        if (!run_git_capture(state->repo_path, args, &output, &exit_code)) {
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            show_error_message(state->hwnd, APP_TITLE, L"Unable to launch git commit.");
            return;
        }

        DeleteFileW(body_file);
        if (exit_code != 0) {
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            show_error_message(state->hwnd, L"Commit Failed", output ? output : L"git commit failed.");
            free(output);
            return;
        }
    } else {
        if (!create_normal_commit_with_plumbing(state, body_file, &output)) {
            DeleteFileW(body_file);
            close_commit_progress(state);
            set_commit_operation_active(state, FALSE);
            show_error_message(state->hwnd, L"Commit Failed", output ? output : L"git commit failed.");
            free(output);
            return;
        }
        DeleteFileW(body_file);
    }

    free(output);
    update_commit_progress(state, L"Done.", 100);
    set_commit_progress_target(state, 100);
    close_commit_progress(state);
    state->progress_visible_for_operation = FALSE;
    DestroyWindow(state->hwnd);
}

static void open_selected_commit_file_diff(CommitWindowState* state, int index) {
    wchar_t path[MAX_PATH];
    wchar_t status_text[64];
    const wchar_t* item_path;

    if (!state || index < 0) {
        return;
    }

    path[0] = L'\0';
    item_path = commit_item_path_param(state, index);
    if (item_path) {
        StringCchCopyW(path, ARRAYSIZE(path), item_path);
    }
    if (!path[0] || wcscmp(path, L"No changes") == 0 || wcscmp(path, L"Unable to load git status.") == 0) {
        return;
    }

    if (state->read_only_history) {
        if (!shell_open_commit_worktree_diff(state->hwnd, state->repo_path, state->history_commit_hash, path)) {
            show_error_message(state->hwnd, L"Compare", L"Unable to compare the selected file with the working tree.");
        }
        return;
    }

    status_text[0] = L'\0';
    commit_list_get_text(state, index, 2, status_text, ARRAYSIZE(status_text));
    if (_wcsicmp(status_text, L"ADD") == 0 || _wcsicmp(status_text, L"DEL") == 0) {
        if (!shell_open_commit_worktree_diff(state->hwnd, state->repo_path, L"HEAD", path)) {
            show_error_message(state->hwnd, L"Diff", L"Unable to open the file diff.");
        }
        return;
    }

    /* Edited pictures compare in TortoiseGitIDiff rather than the TortoiseGitProc diff dialog. */
    if (is_image_file_path(path)) {
        if (!shell_open_commit_worktree_diff(state->hwnd, state->repo_path, L"HEAD", path)) {
            show_error_message(state->hwnd, L"Diff", L"Unable to open the file diff.");
        }
        return;
    }

    if (!launch_tortoisegit_diff_window(state->repo_path, path)) {
        show_error_message(state->hwnd, L"Diff", L"Unable to launch TortoiseGit diff.");
    }
}

static BOOL get_commit_list_item_path(CommitWindowState* state, int index, wchar_t* path, size_t path_count) {
    const wchar_t* item_path;
    if (!state || !state->file_list || !path || path_count == 0 || index < 0) {
        return FALSE;
    }

    path[0] = L'\0';
    item_path = commit_item_path_param(state, index);
    if (item_path) {
        StringCchCopyW(path, path_count, item_path);
    }
    if (!path[0] || wcscmp(path, L"No changes") == 0 || wcscmp(path, L"Unable to load git status.") == 0) {
        return FALSE;
    }

    normalize_commit_pathspec(path, path_count);
    return path[0] != L'\0';
}

static BOOL resolve_commit_item_absolute_path(CommitWindowState* state, const wchar_t* relative_path, wchar_t* absolute_path, size_t absolute_path_count) {
    wchar_t path_copy[2048];
    wchar_t* cursor;

    if (!state || !relative_path || !relative_path[0] || !absolute_path || absolute_path_count == 0) {
        return FALSE;
    }

    StringCchCopyW(path_copy, ARRAYSIZE(path_copy), relative_path);
    for (cursor = path_copy; *cursor; ++cursor) {
        if (*cursor == L'/') {
            *cursor = L'\\';
        }
    }

    return PathCombineW(absolute_path, state->repo_path, path_copy) != NULL;
}

static BOOL resolve_existing_commit_folder(CommitWindowState* state, const wchar_t* relative_path, BOOL relative_path_is_folder, wchar_t* folder, size_t folder_count) {
    wchar_t absolute_path[MAX_PATH];

    if (!state || !relative_path || !relative_path[0] || !folder || folder_count == 0) {
        return FALSE;
    }
    if (!resolve_commit_item_absolute_path(state, relative_path, absolute_path, ARRAYSIZE(absolute_path))) {
        return FALSE;
    }

    if (FAILED(StringCchCopyW(folder, folder_count, absolute_path))) {
        return FALSE;
    }
    if (!relative_path_is_folder && !PathIsDirectoryW(folder)) {
        PathRemoveFileSpecW(folder);
    }

    while (folder[0] && !PathIsDirectoryW(folder)) {
        if (_wcsicmp(folder, state->repo_path) == 0 || !PathRemoveFileSpecW(folder)) {
            break;
        }
    }

    if (!folder[0] || !PathIsDirectoryW(folder)) {
        return StringCchCopyW(folder, folder_count, state->repo_path) == S_OK && PathIsDirectoryW(folder);
    }

    return TRUE;
}

static void open_commit_item_folder(CommitWindowState* state, int index) {
    wchar_t path[2048];
    wchar_t folder[MAX_PATH];
    const wchar_t* folder_path;

    if (!state || index < 0) {
        return;
    }

    folder_path = commit_item_folder_path_param(state, index);
    if (folder_path && folder_path[0]) {
        if (!resolve_existing_commit_folder(state, folder_path, TRUE, folder, ARRAYSIZE(folder))) {
            show_error_message(state->hwnd, APP_TITLE, L"Unable to resolve folder location.");
            return;
        }
    } else {
        if (!get_commit_list_item_path(state, index, path, ARRAYSIZE(path))) {
            return;
        }
        if (!resolve_existing_commit_folder(state, path, FALSE, folder, ARRAYSIZE(folder))) {
            show_error_message(state->hwnd, APP_TITLE, L"Unable to resolve file location.");
            return;
        }
    }

    if ((INT_PTR)ShellExecuteW(state->hwnd, L"open", folder, NULL, NULL, SW_SHOWNORMAL) <= 32) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to open file folder.");
    }
}

typedef struct {
    wchar_t** paths;
    size_t count;
    size_t capacity;
} RevertNewPathList;

static void revert_new_path_list_free(RevertNewPathList* list) {
    size_t i;

    if (!list) {
        return;
    }
    for (i = 0; i < list->count; ++i) {
        free(list->paths[i]);
    }
    free(list->paths);
    list->paths = NULL;
    list->count = 0;
    list->capacity = 0;
}

static BOOL revert_new_path_list_append(RevertNewPathList* list, const wchar_t* path) {
    wchar_t** grown;
    wchar_t* copy;
    size_t new_capacity;

    if (!list || !path || !path[0]) {
        return FALSE;
    }

    if (list->count == list->capacity) {
        new_capacity = list->capacity ? list->capacity * 2 : 16;
        grown = (wchar_t**)realloc(list->paths, new_capacity * sizeof(wchar_t*));
        if (!grown) {
            return FALSE;
        }
        list->paths = grown;
        list->capacity = new_capacity;
    }

    copy = duplicate_commit_path(path);
    if (!copy) {
        return FALSE;
    }

    list->paths[list->count++] = copy;
    return TRUE;
}

static BOOL delete_worktree_path(const wchar_t* path) {
    WIN32_FIND_DATAW find_data;
    DWORD attributes;
    HANDLE find;
    wchar_t pattern[4096];

    if (!path || !path[0]) {
        return TRUE;
    }

    attributes = GetFileAttributesW(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        return TRUE;
    }

    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        if ((attributes & FILE_ATTRIBUTE_READONLY) != 0) {
            SetFileAttributesW(path, attributes & ~(DWORD)FILE_ATTRIBUTE_READONLY);
        }
        if (DeleteFileW(path)) {
            return TRUE;
        }
        return GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES;
    }

    if (FAILED(StringCchPrintfW(pattern, ARRAYSIZE(pattern), L"%s\\*", path))) {
        return FALSE;
    }

    find = FindFirstFileW(pattern, &find_data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            wchar_t child[4096];

            if (wcscmp(find_data.cFileName, L".") == 0 || wcscmp(find_data.cFileName, L"..") == 0) {
                continue;
            }
            if (FAILED(StringCchPrintfW(child, ARRAYSIZE(child), L"%s\\%s", path, find_data.cFileName))
                || !delete_worktree_path(child)) {
                FindClose(find);
                return FALSE;
            }
        } while (FindNextFileW(find, &find_data));
        FindClose(find);
    }

    if (RemoveDirectoryW(path)) {
        return TRUE;
    }
    return GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES;
}

static void prune_empty_commit_folders(const wchar_t* repo_path, const wchar_t* absolute_path) {
    wchar_t folder[4096];
    wchar_t* separator;
    size_t repo_length;

    if (!repo_path || !repo_path[0] || !absolute_path || !absolute_path[0]) {
        return;
    }
    if (FAILED(StringCchCopyW(folder, ARRAYSIZE(folder), absolute_path))) {
        return;
    }

    repo_length = wcslen(repo_path);
    separator = wcsrchr(folder, L'\\');
    if (!separator) {
        return;
    }
    *separator = L'\0';

    while (folder[0]
        && _wcsicmp(folder, repo_path) != 0
        && _wcsnicmp(folder, repo_path, repo_length) == 0
        && folder[repo_length] == L'\\') {
        if (!RemoveDirectoryW(folder)) {
            return;
        }
        separator = wcsrchr(folder, L'\\');
        if (!separator) {
            return;
        }
        *separator = L'\0';
    }
}

/* New files are not part of HEAD, so git restore cannot touch them. Unstage any
   staged copy first, then delete the worktree file the caller approved. */
static BOOL unstage_reverted_new_files(CommitWindowState* state, const RevertNewPathList* list) {
    wchar_t pathspec_file[MAX_PATH];
    wchar_t quoted_pathspec_file[MAX_PATH * 2];
    wchar_t args[4096];
    wchar_t* output = NULL;
    DWORD exit_code = 1;
    FILE* pathspec;
    size_t i;
    BOOL ok;

    if (!state || !list || list->count == 0) {
        return TRUE;
    }
    if (!make_temp_file_path(L"gpr", pathspec_file, ARRAYSIZE(pathspec_file))) {
        return FALSE;
    }

    pathspec = _wfopen(pathspec_file, L"wb");
    if (!pathspec) {
        DeleteFileW(pathspec_file);
        return FALSE;
    }

    for (i = 0; i < list->count; ++i) {
        wchar_t literal[2200];

        if (FAILED(StringCchPrintfW(literal, ARRAYSIZE(literal), L":(literal)%s", list->paths[i]))
            || !write_utf8_pathspec(pathspec, literal)) {
            break;
        }
    }
    fclose(pathspec);

    if (i < list->count
        || !quote_argument(pathspec_file, quoted_pathspec_file, ARRAYSIZE(quoted_pathspec_file))
        || FAILED(StringCchPrintfW(
            args,
            ARRAYSIZE(args),
            L"rm -f -q --ignore-unmatch --cached --pathspec-from-file=%s --pathspec-file-nul",
            quoted_pathspec_file))) {
        DeleteFileW(pathspec_file);
        return FALSE;
    }

    ok = run_git_capture(state->repo_path, args, &output, &exit_code) && exit_code == 0;
    free(output);
    DeleteFileW(pathspec_file);
    return ok;
}

static void delete_reverted_new_files(CommitWindowState* state, const RevertNewPathList* list) {
    size_t i;
    BOOL ok = TRUE;

    if (!state || !list || list->count == 0) {
        return;
    }

    if (!unstage_reverted_new_files(state, list)) {
        ok = FALSE;
    }

    for (i = 0; i < list->count; ++i) {
        wchar_t absolute_path[4096];

        if (!resolve_commit_item_absolute_path(state, list->paths[i], absolute_path, ARRAYSIZE(absolute_path))) {
            ok = FALSE;
            continue;
        }
        if (!delete_worktree_path(absolute_path)) {
            ok = FALSE;
        }
        prune_empty_commit_folders(state->repo_path, absolute_path);
    }

    if (!ok) {
        show_error_message(state->hwnd, L"Revert Failed", L"Unable to delete some of the selected new files.");
    }
}

static BOOL revert_commit_item(CommitWindowState* state, int index, RevertNewPathList* new_files) {
    wchar_t path[2048];
    wchar_t quoted_path[4096];
    wchar_t args[4608];
    wchar_t status_text[64];
    wchar_t* output;
    DWORD exit_code;

    if (!get_commit_list_item_path(state, index, path, ARRAYSIZE(path))) {
        return TRUE;
    }

    status_text[0] = L'\0';
    commit_list_get_text(state, index, 2, status_text, ARRAYSIZE(status_text));
    if (_wcsicmp(status_text, L"ADD") == 0) {
        if (new_files && !revert_new_path_list_append(new_files, path)) {
            show_error_message(state->hwnd, L"Revert Failed", L"Unable to track the selected new files for deletion.");
            return FALSE;
        }
        return TRUE;
    }

    if (!quote_argument(path, quoted_path, ARRAYSIZE(quoted_path))) {
        show_error_message(state->hwnd, APP_TITLE, L"Unable to prepare a file path for revert.");
        return FALSE;
    }
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"restore --staged --worktree -- %s", quoted_path))) {
        show_error_message(state->hwnd, APP_TITLE, L"Revert command was too long.");
        return FALSE;
    }

    output = NULL;
    if (!run_git_capture(state->repo_path, args, &output, &exit_code) || exit_code != 0) {
        show_error_message(state->hwnd, L"Revert Failed", output ? output : L"Unable to revert selected file.");
        free(output);
        return FALSE;
    }
    free(output);
    return TRUE;
}

static void revert_selected_commit_items(CommitWindowState* state) {
    RevertNewPathList new_files;
    int index;

    if (!state || !state->file_list) {
        return;
    }

    ZeroMemory(&new_files, sizeof(new_files));

    index = commit_list_next_selected(state, -1);
    if (index < 0) {
        return;
    }

    while (index >= 0) {
        if (!revert_commit_item(state, index, &new_files)) {
            revert_new_path_list_free(&new_files);
            return;
        }
        index = commit_list_next_selected(state, index);
    }

    if (new_files.count > 0
        && MessageBoxW(
            state->hwnd,
            L"Are you sure you want to delete these new files?",
            APP_TITLE,
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
        delete_reverted_new_files(state, &new_files);
    }
    revert_new_path_list_free(&new_files);

    refresh_commit_status(state);
}

static void toggle_selected_commit_checkboxes(CommitWindowState* state) {
    int selected;
    BOOL any_checked;
    int index;

    if (!state || !state->file_list) {
        return;
    }

    selected = commit_list_next_selected(state, -1);
    if (selected < 0) {
        return;
    }

    any_checked = FALSE;
    index = selected;
    while (index >= 0) {
        const wchar_t* path = commit_item_path_param(state, index);
        const wchar_t* folder = commit_item_folder_path_param(state, index);
        if ((path || folder) && commit_list_get_check(state, index)) {
            any_checked = TRUE;
            break;
        }
        index = commit_list_next_selected(state, index);
    }

    index = selected;
    while (index >= 0) {
        const wchar_t* path = commit_item_path_param(state, index);
        const wchar_t* folder = commit_item_folder_path_param(state, index);
        if (path || folder) {
            BOOL next_checked = any_checked ? FALSE : TRUE;
            commit_list_set_check(state, index, next_checked);
            if (folder && folder[0]) {
                set_folder_children_check_state(state, folder, next_checked);
            }
        }
        index = commit_list_next_selected(state, index);
    }
    update_commit_submit_enabled(state);
}

static BOOL copy_text_to_clipboard(HWND owner, const wchar_t* text) {
    size_t bytes;
    HGLOBAL handle;
    wchar_t* clipboard_text;

    if (!text) {
        return FALSE;
    }

    bytes = (wcslen(text) + 1) * sizeof(wchar_t);
    handle = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!handle) {
        return FALSE;
    }

    clipboard_text = (wchar_t*)GlobalLock(handle);
    if (!clipboard_text) {
        GlobalFree(handle);
        return FALSE;
    }
    memcpy(clipboard_text, text, bytes);
    GlobalUnlock(handle);

    if (!OpenClipboard(owner)) {
        GlobalFree(handle);
        return FALSE;
    }

    EmptyClipboard();
    if (!SetClipboardData(CF_UNICODETEXT, handle)) {
        CloseClipboard();
        GlobalFree(handle);
        return FALSE;
    }

    CloseClipboard();
    return TRUE;
}

static BOOL append_text_buffer(wchar_t** buffer, size_t* length, size_t* capacity, const wchar_t* text) {
    size_t text_len;
    size_t required;
    size_t next_capacity;
    wchar_t* next;

    if (!buffer || !length || !capacity || !text) {
        return FALSE;
    }

    text_len = wcslen(text);
    required = *length + text_len + 1;
    if (required > *capacity) {
        next_capacity = (*capacity > 0) ? *capacity : 256;
        while (next_capacity < required) {
            next_capacity *= 2;
        }
        next = (wchar_t*)realloc(*buffer, next_capacity * sizeof(wchar_t));
        if (!next) {
            return FALSE;
        }
        *buffer = next;
        *capacity = next_capacity;
    }

    memcpy(*buffer + *length, text, text_len * sizeof(wchar_t));
    *length += text_len;
    (*buffer)[*length] = L'\0';
    return TRUE;
}

static BOOL copy_commit_selection_as_text(CommitWindowState* state) {
    wchar_t* buffer;
    size_t length;
    size_t capacity;
    int selected;

    if (!state) {
        return FALSE;
    }

    buffer = NULL;
    length = 0;
    capacity = 0;
    selected = commit_list_next_selected(state, -1);
    while (selected >= 0) {
        int col;
        CommitListRow* row = commit_list_row_at(state, selected);
        if (row) {
            for (col = 0; col < CHV_MAX_COLUMNS; ++col) {
                if (col > 0 && !append_text_buffer(&buffer, &length, &capacity, L"\t")) {
                    free(buffer);
                    return FALSE;
                }
                if (!append_text_buffer(&buffer, &length, &capacity, row->text[col])) {
                    free(buffer);
                    return FALSE;
                }
            }
            if (!append_text_buffer(&buffer, &length, &capacity, L"\r\n")) {
                free(buffer);
                return FALSE;
            }
        }
        selected = commit_list_next_selected(state, selected);
    }

    if (!buffer && !append_text_buffer(&buffer, &length, &capacity, L"")) {
        return FALSE;
    }

    if (!copy_text_to_clipboard(state->hwnd, buffer ? buffer : L"")) {
        free(buffer);
        return FALSE;
    }

    free(buffer);
    return TRUE;
}

static void show_commit_list_context_menu(CommitWindowState* state, int x, int y) {
    HMENU menu;
    int selected;
    int selected_for_open_folder = -1;
    BOOL has_actionable_selection = FALSE;
    UINT command;

    if (!state || !state->file_list) {
        return;
    }

    selected = commit_list_next_selected(state, -1);
    while (selected >= 0) {
        if (commit_item_path_param(state, selected) || commit_item_folder_path_param(state, selected)) {
            has_actionable_selection = TRUE;
            if (selected_for_open_folder < 0) {
                selected_for_open_folder = selected;
            }
        }
        selected = commit_list_next_selected(state, selected);
    }
    menu = CreatePopupMenu();
    if (!menu) {
        return;
    }
    if (has_actionable_selection && state->read_only_history) {
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_COMPARE_WORKTREE, L"Compare with Working Tree", MF_STRING, get_app_menu_bitmap(&g_menu_compare_bitmap, L"icons\\compare.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_OPEN_FOLDER, L"Open Folder", MF_STRING, get_app_menu_bitmap(&g_menu_folder_bitmap, L"icons\\folder.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_COPY_AS_TEXT, L"Copy Info As Text", MF_STRING, get_app_menu_bitmap(&g_menu_textfile_bitmap, L"icons\\textfile.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    } else if (has_actionable_selection) {
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_REVERT, L"Revert", MF_STRING, get_app_menu_bitmap(&g_menu_revert_bitmap, L"icons\\revert.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_OPEN_FOLDER, L"Open Folder", MF_STRING, get_app_menu_bitmap(&g_menu_folder_bitmap, L"icons\\folder.ico"));
        append_icon_menu_item(menu, ID_COMMIT_CONTEXT_COPY_AS_TEXT, L"Copy Info As Text", MF_STRING, get_app_menu_bitmap(&g_menu_textfile_bitmap, L"icons\\textfile.ico"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    }
    append_icon_menu_item(menu, ID_COMMIT_CONTEXT_REFRESH, L"Refresh", MF_STRING, get_app_menu_bitmap(&g_menu_refresh_bitmap, L"icons\\refresh.ico"));

    SetForegroundWindow(state->hwnd);
    command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, state->hwnd, NULL);
    DestroyMenu(menu);
    PostMessageW(state->hwnd, WM_NULL, 0, 0);

    if (command == ID_COMMIT_CONTEXT_COMPARE_WORKTREE) {
        if (selected_for_open_folder >= 0) {
            open_selected_commit_file_diff(state, selected_for_open_folder);
        }
    } else if (command == ID_COMMIT_CONTEXT_REVERT) {
        revert_selected_commit_items(state);
    } else if (command == ID_COMMIT_CONTEXT_OPEN_FOLDER) {
        if (selected_for_open_folder >= 0) {
            open_commit_item_folder(state, selected_for_open_folder);
        }
    } else if (command == ID_COMMIT_CONTEXT_COPY_AS_TEXT) {
        if (!copy_commit_selection_as_text(state)) {
            show_error_message(state->hwnd, APP_TITLE, L"Unable to copy the selected change rows as text.");
        }
    } else if (command == ID_COMMIT_CONTEXT_REFRESH) {
        state->refresh_flash_pending = TRUE;
        refresh_commit_status(state);
    }
}

static BOOL commit_splitter_hit_test(CommitWindowState* state, int y) {
    RECT top_rect;
    RECT bottom_rect;

    if (!state || !state->hwnd || !state->message_group || !state->changes_group) {
        return FALSE;
    }
    if (!map_child_rect_to_parent(state->hwnd, state->message_group, &top_rect)
        || !map_child_rect_to_parent(state->hwnd, state->changes_group, &bottom_rect)) {
        return FALSE;
    }
    return y >= top_rect.bottom - 4 && y <= bottom_rect.top + 4;
}

static void layout_commit_window(CommitWindowState* state) {
    RECT client;
    int width;
    int height;
    int margin = 12;
    int gap = 8;
    int row_height = 34;
    int button_height = 40;
    int button_width = 120;
    int setting_toggle_width = 124;
    int setting_toggle_height = 30;
    int top_toggle_gap = 12;
    int top_y;
    int message_group_height;
    int changes_y;
    int changes_height;
    int bottom_row_height;
    int bottom_row_y;
    int bottom_row_center;
    int counts_top;
    int actions_y;
    int actions_left;
    int actions_width;
    int counts_width;
    int list_y;
    int list_height;
    int list_width;
    int header_height;
    int filter_height = 34;
    int filter_icon_width = 18;
    int filter_gap = 6;
    int filter_width;
    int filter_left;
    int filter_top;

    GetClientRect(state->hwnd, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;

    if (width < 570) {
        width = 570;
    }
    if (height < 550) {
        height = 550;
    }

    top_y = margin;
    if (state->message_height <= 0) {
        int maximum = max(120, height - 300);
        state->message_height = read_layout_int(GITPRIME_COMMIT_MESSAGE_HEIGHT_VALUE, 220, 120, maximum);
    }
    state->message_height = clamp_commit_message_height_for_window(state->message_height, height);
    message_group_height = state->message_height;
    bottom_row_height = max(row_height, button_height);
    bottom_row_y = height - margin - bottom_row_height;
    bottom_row_center = bottom_row_y + (bottom_row_height / 2);
    counts_top = bottom_row_center - (row_height / 2);
    actions_y = bottom_row_center - (button_height / 2);
    changes_y = top_y + row_height + gap + message_group_height + 24;
    changes_height = bottom_row_y - changes_y - gap;
    if (changes_height < 120) {
        changes_height = 120;
    }

    MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_BRANCH_LABEL), margin, top_y + 4, 104, row_height, TRUE);
    {
        int amend_group_width = setting_toggle_width;
        int new_branch_group_width = setting_toggle_width;
        int amend_x = width - margin - amend_group_width;
        int new_branch_x = amend_x - top_toggle_gap - new_branch_group_width;
        int branch_x = margin + 112;
        int branch_text_right = new_branch_x - 24;
        int branch_text_width = branch_text_right - branch_x;
        if (branch_text_width < 120) {
            branch_text_width = 120;
        }
        MoveWindow(state->branch_value, branch_x, top_y + 4, branch_text_width, row_height, TRUE);
        MoveWindow(state->branch_edit, branch_x, top_y + 2, branch_text_width - 12, row_height - 4, TRUE);
        MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_NEW_BRANCH_ON), new_branch_x, top_y + 3, setting_toggle_width, setting_toggle_height, TRUE);
        MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_AMEND_ON), amend_x, top_y + 3, setting_toggle_width, setting_toggle_height, TRUE);
    }

    MoveWindow(state->message_group, margin, top_y + row_height + gap, width - (margin * 2), message_group_height, TRUE);
    MoveWindow(state->edit, margin + 12, top_y + row_height + gap + 40, width - (margin * 2) - 24, message_group_height - 54, TRUE);

    MoveWindow(state->changes_group, margin, changes_y, width - (margin * 2), changes_height, TRUE);
    list_width = width - (margin * 2) - 24;
    list_y = changes_y + 30;
    list_height = changes_y + changes_height - list_y - 10;
    if (list_height < 80) {
        list_height = 80;
    }
    header_height = state->changes_header ? (int)SendMessageW(state->changes_header, CHV_MSG_GET_HEIGHT, 0, 0) : 30;
    if (state->changes_header) {
        int x = margin + 12;
        MoveWindow(state->changes_header, x, list_y, list_width, header_height, TRUE);
    }
    MoveWindow(state->file_list, margin + 12, list_y + header_height, list_width, list_height - header_height, TRUE);
    if (state->changes_header) {
        int i;
        for (i = 0; i < CHV_MAX_COLUMNS; ++i) {
            int col_w = (int)SendMessageW(state->changes_header, CHV_MSG_GET_COLUMN_WIDTH, (WPARAM)i, 0);
            (void)col_w;
        }
    }

    actions_width = (button_width * 2) + gap;
    actions_left = width - margin - actions_width;
    counts_width = 260;
    filter_width = min(320, max(180, actions_left - gap - (margin + counts_width + gap)));
    filter_left = margin + counts_width + gap;
    filter_left += max(0, ((actions_left - gap) - filter_left - filter_width) / 2);
    filter_top = counts_top + ((row_height - filter_height) / 2);
    if (counts_width < 260) {
        counts_width = 260;
    }
    MoveWindow(state->counts, margin + 2, counts_top, counts_width - 4, row_height, TRUE);
    if (state->filters) {
        MoveWindow(state->filters, filter_left + filter_icon_width + filter_gap, filter_top, filter_width - filter_icon_width - filter_gap, filter_height, TRUE);
        SetWindowPos(state->filters, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    if (state->filter_icon) {
        MoveWindow(state->filter_icon, filter_left, filter_top, filter_icon_width, filter_height, TRUE);
        SetWindowPos(state->filter_icon, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_CANCEL), width - margin - button_width, actions_y, button_width, button_height, TRUE);
    MoveWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), actions_left, actions_y, button_width, button_height, TRUE);
}

static LRESULT CALLBACK commit_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE:
    {
        state = (CommitWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        state->sort_column = 0;
        state->sort_ascending = TRUE;
        apply_native_dark_mode(hwnd);
        if (!g_commit_background_brush) {
            g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
        }
        if (!g_commit_edit_brush) {
            g_commit_edit_brush = CreateSolidBrush(g_commit_panel_color);
        }
        if (!g_commit_filter_idle_brush) {
            g_commit_filter_idle_brush = CreateSolidBrush(g_commit_filter_idle_color);
        }
        CreateWindowExW(0, WC_STATICW, L"Commit to:", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_BRANCH_LABEL, g_instance, NULL);
        state->branch_value = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_BRANCH_VALUE, g_instance, NULL);
        state->branch_edit = CreateWindowExW(WS_EX_STATICEDGE, WC_EDITW, L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_BRANCH, g_instance, NULL);
        CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"New Branch", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_NEW_BRANCH_ON, g_instance, NULL);
        state->message_group = CreateWindowExW(0, WC_BUTTONW, L"Message", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_MESSAGE_GROUP, g_instance, NULL);
        state->edit = CreateWindowExW(0, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_MESSAGE, g_instance, NULL);
        SetPropW(state->edit, L"gitPrimeCommitState", state);
        g_commit_message_edit_prev_proc = (WNDPROC)SetWindowLongPtrW(state->edit, GWLP_WNDPROC, (LONG_PTR)commit_message_edit_proc);
        CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"Amend Last", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_AMEND_ON, g_instance, NULL);
        state->changes_group = CreateWindowExW(0, WC_BUTTONW, L"Changes", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_CHANGES_GROUP, g_instance, NULL);
        if (state->message_group) {
            WNDPROC prev = (WNDPROC)SetWindowLongPtrW(state->message_group, GWLP_WNDPROC, (LONG_PTR)commit_group_box_proc);
            if (!g_commit_group_box_prev_proc && prev) {
                g_commit_group_box_prev_proc = prev;
            }
        }
        if (state->changes_group) {
            WNDPROC prev = (WNDPROC)SetWindowLongPtrW(state->changes_group, GWLP_WNDPROC, (LONG_PTR)commit_group_box_proc);
            if (!g_commit_group_box_prev_proc && prev) {
                g_commit_group_box_prev_proc = prev;
            }
        }
        state->filter_icon = CreateWindowExW(0, WC_STATICW, L"\x2315", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_FILTER_ICON, g_instance, NULL);
        state->filters = CreateWindowExW(0, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_FILTERS, g_instance, NULL);
        g_commit_filter_edit_prev_proc = (WNDPROC)SetWindowLongPtrW(state->filters, GWLP_WNDPROC, (LONG_PTR)commit_filter_edit_proc);
        state->changes_header = CreateWindowExW(0, L"gitPrimeCommitChangesHeader", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_CHANGES_HEADER, g_instance, NULL);
        state->file_list = CreateWindowExW(0, L"gitPrimeCommitChangesView", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_STATUS, g_instance, state);
        CreateWindowExW(0, L"gitPrimeCommitToggleButton", L"Whole Project", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_SHOW_PROJECT_ON, g_instance, NULL);
        state->counts = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_COUNTS, g_instance, NULL);
        CreateWindowExW(0, WC_BUTTONW, L"Commit", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_SUBMIT, g_instance, NULL);
        CreateWindowExW(0, WC_BUTTONW, L"Cancel", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_COMMIT_CANCEL, g_instance, NULL);

        set_commit_list_checkboxes(state, TRUE);
        if (state->changes_header) {
            ChangesHeaderColumn columns[CHV_MAX_COLUMNS];
            ZeroMemory(columns, sizeof(columns));
            columns[0].width = 318; StringCchCopyW(columns[0].title, ARRAYSIZE(columns[0].title), L"Path");
            columns[1].width = 60; StringCchCopyW(columns[1].title, ARRAYSIZE(columns[1].title), L"Ext");
            columns[2].width = 63; StringCchCopyW(columns[2].title, ARRAYSIZE(columns[2].title), L"Type");
            columns[3].width = 113; StringCchCopyW(columns[3].title, ARRAYSIZE(columns[3].title), L"New lines");
            columns[4].width = 109; StringCchCopyW(columns[4].title, ARRAYSIZE(columns[4].title), L"Removed");
            SendMessageW(state->changes_header, CHV_MSG_SET_COLUMNS, CHV_MAX_COLUMNS, (LPARAM)columns);
            SendMessageW(state->changes_header, CHV_MSG_SET_SORT, MAKEWPARAM(state->sort_column, state->sort_ascending ? 1 : 0), 0);
        }

        ensure_ui_font();
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_BRANCH_LABEL), WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->branch_value, WM_SETFONT, (WPARAM)(g_ui_bold_font ? g_ui_bold_font : g_ui_font), TRUE);
        SendMessageW(state->branch_edit, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->edit, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->message_group, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->changes_group, WM_SETFONT, (WPARAM)g_ui_font, TRUE);
        SendMessageW(state->filters, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        SendMessageW(state->filter_icon, WM_SETFONT, (WPARAM)(g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_SUBMIT), WM_SETFONT, (WPARAM)g_ui_font, TRUE);

        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_SHOW_PROJECT_ON), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_NEW_BRANCH_ON), BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_COMMIT_AMEND_ON), BM_SETCHECK, BST_UNCHECKED, 0);
        ShowWindow(GetDlgItem(hwnd, IDC_COMMIT_SHOW_PROJECT_ON), SW_HIDE);
        ShowWindow(state->branch_edit, SW_HIDE);
        apply_ui_font(hwnd);
        apply_dark_theme_to_control(state->file_list, L"DarkMode_Explorer");
        apply_default_commit_message(state);
        layout_commit_window(state);
        append_commit_timing_log(L"commit window create: before branch refresh");
        refresh_commit_branch(state);
        append_commit_timing_log(L"commit window create: after branch refresh");
        update_branch_input_mode(state);
        clear_commit_file_rows(state);
        commit_list_insert_row(state, L"Loading changes...", 0);
        set_commit_list_checkboxes(state, FALSE);
        SetWindowTextW(state->counts, L"Loading changes...");
        EnableWindow(GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT), FALSE);
        if (state->file_list) {
            commit_changes_view_sync_scrollbar(state->file_list, state);
            InvalidateRect(state->file_list, NULL, TRUE);
        }
        append_commit_timing_log(L"commit window create: end");
        SetTimer(hwnd, IDT_COMMIT_STATUS_REFRESH, 1, NULL);
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT rect;
        GetClientRect(hwnd, &rect);
        FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN: {
        HDC dc = (HDC)w_param;
        HWND ctrl = (HWND)l_param;
        int ctrl_id = ctrl ? GetDlgCtrlID(ctrl) : 0;
        COLORREF label_tone = g_commit_label_tone_color;
        COLORREF accent_coffee_tone = g_commit_branch_accent_color;
        SetTextColor(dc, ctrl_id == IDC_COMMIT_MESSAGE ? g_commit_primary_text_color : g_commit_text_color);
        if (ctrl_id == IDC_COMMIT_BRANCH_LABEL || ctrl_id == IDC_COMMIT_BRANCH_VALUE || ctrl_id == IDC_COMMIT_MESSAGE_GROUP || ctrl_id == IDC_COMMIT_CHANGES_GROUP) {
            SetTextColor(dc, label_tone);
        }
        if (ctrl_id == IDC_COMMIT_BRANCH_VALUE || ctrl_id == IDC_COMMIT_BRANCH) {
            SetTextColor(dc, accent_coffee_tone);
        }
        if (ctrl_id == IDC_COMMIT_FILTER_ICON) {
            HWND filters = GetDlgItem(hwnd, IDC_COMMIT_FILTERS);
            if (filters && GetFocus() != filters) {
                SetTextColor(dc, blend_color(g_commit_text_color, g_commit_background_color, 20));
            }
        }
        if (!IsWindowEnabled(ctrl)) SetTextColor(dc, g_commit_button_text_disabled_color);
        if (message == WM_CTLCOLOREDIT && GetFocus() == ctrl && g_night_input_focus_brush) {
            SetBkColor(dc, NIGHT_HOVER);
            return (LRESULT)g_night_input_focus_brush;
        }
        if (message == WM_CTLCOLOREDIT) {
            if (ctrl_id == IDC_COMMIT_FILTERS && GetWindowTextLengthW(ctrl) == 0 && GetFocus() != ctrl) {
                SetBkColor(dc, g_commit_filter_idle_color);
                return (LRESULT)(g_commit_filter_idle_brush ? g_commit_filter_idle_brush : g_commit_background_brush);
            }
            SetBkColor(dc, g_commit_panel_color);
            return (LRESULT)(g_commit_edit_brush ? g_commit_edit_brush : g_commit_background_brush);
        }
        SetBkColor(dc, g_commit_background_color);
        return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
    }
    case WM_SIZE:
        if (state) {
            layout_commit_window(state);
            InvalidateRect(GetDlgItem(hwnd, IDC_COMMIT_SUBMIT), NULL, TRUE);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->splitter_drag_active || commit_splitter_hit_test(state, pt.y)) {
                SetCursor(LoadCursorW(NULL, IDC_SIZENS));
                return TRUE;
            }
        }
        break;
    case WM_GETMINMAXINFO:
    {
        MINMAXINFO* minmax = (MINMAXINFO*)l_param;
        if (minmax) {
            minmax->ptMinTrackSize.x = 760;
            minmax->ptMinTrackSize.y = 618;
        }
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w_param) == IDC_COMMIT_SUBMIT && state) {
            queue_commit_execution(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_CANCEL) {
            DestroyWindow(hwnd);
        } else if (LOWORD(w_param) == IDC_COMMIT_NEW_BRANCH_ON && HIWORD(w_param) == BN_CLICKED && state) {
            update_branch_input_mode(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_AMEND_ON && HIWORD(w_param) == BN_CLICKED && state) {
            update_commit_submit_enabled(state);
            schedule_commit_status_refresh(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_SHOW_PROJECT_ON && HIWORD(w_param) == BN_CLICKED && state) {
            schedule_commit_status_refresh(state);
        } else if (LOWORD(w_param) == IDC_COMMIT_FILTERS && HIWORD(w_param) == EN_CHANGE && state) {
            SetTimer(hwnd, IDT_COMMIT_FILTER_REFRESH, 250, NULL);
            InvalidateRect(state->filters, NULL, TRUE);
            RedrawWindow(state->filters, NULL, NULL, RDW_INVALIDATE | RDW_FRAME);
        } else if (LOWORD(w_param) == IDC_COMMIT_CHANGES_HEADER && state) {
            layout_commit_window(state);
            if (state->file_list) {
                InvalidateRect(state->file_list, NULL, TRUE);
                UpdateWindow(state->file_list);
            }
        }
        return 0;
    case CHV_MSG_COLUMN_CLICKED:
        if (state && !state->has_synthetic_headers) {
            int clicked_column = (int)w_param;
            if (clicked_column >= 0 && clicked_column < CHV_MAX_COLUMNS) {
                if (state->sort_column == clicked_column) {
                    state->sort_ascending = !state->sort_ascending;
                } else {
                    state->sort_column = clicked_column;
                    state->sort_ascending = TRUE;
                }
                if (state->changes_header) {
                    SendMessageW(state->changes_header, CHV_MSG_SET_SORT, MAKEWPARAM(state->sort_column, state->sort_ascending ? 1 : 0), 0);
                }
                apply_commit_sort(state);
            }
        }
        return 0;
    case CHV_MSG_ROW_CLICKED:
        if (state) {
            int row = (int)w_param;
            BOOL checkbox = (BOOL)l_param;
            wchar_t folder_path[2048];
            if (row >= 0 && get_synthetic_header_folder_path(state, row, folder_path, ARRAYSIZE(folder_path)) && checkbox == 2) {
                toggle_folder_collapsed(state, folder_path);
                update_folder_row_marker(state, folder_path);
                update_commit_counts_from_state(state);
                if (state->file_list) {
                    commit_changes_view_sync_scrollbar(state->file_list, state);
                    InvalidateRect(state->file_list, NULL, TRUE);
                    UpdateWindow(state->file_list);
                }
                return 0;
            }
            if (checkbox) {
                const wchar_t* folder = commit_item_folder_path_param(state, row);
                if (folder && folder[0]) {
                    set_folder_children_check_state(state, folder, commit_list_get_check(state, row));
                }
                update_commit_counts_from_state(state);
                update_commit_submit_enabled(state);
            }
        }
        return 0;
    case CHV_MSG_ROW_DBLCLICK:
        if (state && (int)w_param >= 0 && !l_param) {
            const wchar_t* folder = commit_item_folder_path_param(state, (int)w_param);
            if (folder && folder[0]) {
                wchar_t folder_path[2048];
                StringCchCopyW(folder_path, ARRAYSIZE(folder_path), folder);
                toggle_folder_collapsed(state, folder_path);
                update_folder_row_marker(state, folder_path);
                update_commit_counts_from_state(state);
                if (state->file_list) {
                    commit_changes_view_sync_scrollbar(state->file_list, state);
                    InvalidateRect(state->file_list, NULL, TRUE);
                    UpdateWindow(state->file_list);
                }
            } else {
                open_selected_commit_file_diff(state, (int)w_param);
            }
        }
        return 0;
    case CHV_MSG_SPACE_TOGGLE:
        if (state) {
            toggle_selected_commit_checkboxes(state);
            update_commit_counts_from_state(state);
            if (state->file_list) {
                InvalidateRect(state->file_list, NULL, FALSE);
            }
        }
        return 0;
    case WM_TIMER:
        if (w_param == IDT_COMMIT_FILTER_REFRESH && state) {
            KillTimer(hwnd, IDT_COMMIT_FILTER_REFRESH);
            append_commit_timing_log(L"commit filter refresh begin");
            refresh_commit_status(state);
            append_commit_timing_log(L"commit filter refresh end");
            return 0;
        } else if (w_param == IDT_COMMIT_STATUS_REFRESH && state) {
            KillTimer(hwnd, IDT_COMMIT_STATUS_REFRESH);
            append_commit_timing_log(L"commit status refresh begin");
            refresh_commit_status(state);
            append_commit_timing_log(L"commit status refresh end");
            return 0;
        }
        break;
    case COMMIT_MSG_EXECUTE:
        if (state) {
            perform_commit(state);
            if (IsWindow(hwnd)) {
                end_commit_button_push_visual(state);
            }
        }
        return 0;
    case COMMIT_CANCEL_MSG_EXECUTE:
        if (state) {
            end_cancel_button_push_visual(state);
            if (IsWindow(state->hwnd)) {
                DestroyWindow(state->hwnd);
            }
        }
        return 0;
    case CHV_MSG_ENTER_ACTIVATE:
        if (state) {
            HWND submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
            if (submit && IsWindowEnabled(submit)) {
                queue_commit_execution(state);
            } else {
                queue_cancel_execution(state);
            }
        }
        return 0;
    case WM_KEYDOWN:
        if (state) {
            if (w_param == VK_RETURN) {
                HWND submit = GetDlgItem(state->hwnd, IDC_COMMIT_SUBMIT);
                if (submit && IsWindowEnabled(submit)) {
                    queue_commit_execution(state);
                } else {
                    queue_cancel_execution(state);
                }
                return 0;
            }
            if (w_param == VK_ESCAPE || w_param == VK_F5) {
                handle_commit_global_hotkey(hwnd, w_param);
                return 0;
            }
        }
        break;
    case WM_CONTEXTMENU:
        if (state && (HWND)w_param == state->file_list) {
            int x = GET_X_LPARAM(l_param);
            int y = GET_Y_LPARAM(l_param);
            POINT pt;
            if (x == -1 && y == -1) {
                RECT rect;
                GetWindowRect(state->file_list, &rect);
                x = rect.left + 24;
                y = rect.top + 24;
            }
            pt.x = x;
            pt.y = y;
            show_commit_list_context_menu(state, pt.x, pt.y);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (state && commit_splitter_hit_test(state, GET_Y_LPARAM(l_param))) {
            SetFocus(hwnd);
            state->splitter_drag_active = TRUE;
            state->splitter_origin_y = GET_Y_LPARAM(l_param);
            state->splitter_origin_value = state->message_height;
            SetCapture(hwnd);
            return 0;
        }
        if (state && state->edit && GetFocus() == state->edit) {
            SetFocus(hwnd);
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->splitter_drag_active && GetCapture() == hwnd) {
            RECT client;
            int dy = GET_Y_LPARAM(l_param) - state->splitter_origin_y;
            GetClientRect(hwnd, &client);
            state->message_height = clamp_commit_message_height_for_window(state->splitter_origin_value + dy, client.bottom - client.top);
            layout_commit_window(state);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && state->splitter_drag_active) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            state->splitter_drag_active = FALSE;
            write_layout_int(GITPRIME_COMMIT_MESSAGE_HEIGHT_VALUE, state->message_height);
            return 0;
        }
        break;
    case WM_CANCELMODE:
        if (state && state->splitter_drag_active) {
            state->splitter_drag_active = FALSE;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
        }
        break;
    case WM_NOTIFY:
        return 0;
    case WM_DRAWITEM:
    {
        const DRAWITEMSTRUCT* dis = (const DRAWITEMSTRUCT*)l_param;
        if (dis && dis->CtlID == IDC_COMMIT_COUNTS) {
            draw_commit_counts_label(dis);
        } else if (dis && dis->CtlID == IDC_COMMIT_SHOW_PROJECT_ON) {
            draw_whole_project_button(dis);
        } else {
            draw_dark_button(dis);
        }
        return TRUE;
    }
    case WM_DESTROY:
        if (state) {
            if (state->splitter_drag_active && GetCapture() == hwnd) {
                ReleaseCapture();
            }
            if (state->edit && g_commit_message_edit_prev_proc) {
                SetWindowLongPtrW(state->edit, GWLP_WNDPROC, (LONG_PTR)g_commit_message_edit_prev_proc);
                g_commit_message_edit_prev_proc = NULL;
            }
            if (state->edit) {
                RemovePropW(state->edit, L"gitPrimeCommitState");
            }
            clear_commit_file_rows(state);
            free_commit_changes_back_buffer(state);
            free(state->collapsed_folders);
            state->collapsed_folders = NULL;
            state->collapsed_folder_count = 0;
            state->collapsed_folder_capacity = 0;
            free(state);
        }
        if (g_commit_checkbox_image_list) {
            ImageList_Destroy(g_commit_checkbox_image_list);
            g_commit_checkbox_image_list = NULL;
            g_commit_checkbox_image_size = 0;
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static int run_window_loop(void) {
    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        if (message.message == WM_KEYDOWN && (message.wParam == VK_ESCAPE || message.wParam == VK_F5 || message.wParam == VK_RETURN)) {
            HWND focus = GetFocus();
            HWND root = focus ? GetAncestor(focus, GA_ROOT) : NULL;
            wchar_t class_name[64];
            class_name[0] = L'\0';
            if (root) {
                GetClassNameW(root, class_name, ARRAYSIZE(class_name));
            }
            if (root && _wcsicmp(class_name, L"gitPrimeCloneWindow") == 0 && (message.wParam == VK_ESCAPE || message.wParam == VK_RETURN)) {
                handle_clone_global_hotkey(root, message.wParam);
                continue;
            }
            if (root && _wcsicmp(class_name, L"gitPrimeCommitWindow") == 0 && (message.wParam == VK_ESCAPE || message.wParam == VK_F5)) {
                handle_commit_global_hotkey(root, message.wParam);
                continue;
            }
            if (root && _wcsicmp(class_name, L"gitPrimeLogWindow") == 0 && (message.wParam == VK_ESCAPE || message.wParam == VK_F5)) {
                handle_log_global_hotkey(root, message.wParam);
                continue;
            }
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}

static void handle_commit_global_hotkey(HWND target, WPARAM key) {
    CommitWindowState* state = (CommitWindowState*)GetWindowLongPtrW(target, GWLP_USERDATA);
    if (!state) {
        return;
    }
    if (key == VK_ESCAPE) {
        DestroyWindow(target);
    } else if (key == VK_F5) {
        state->refresh_flash_pending = TRUE;
        refresh_commit_status(state);
    }
}

static void handle_clone_global_hotkey(HWND target, WPARAM key) {
    CloneWindowState* state = (CloneWindowState*)GetWindowLongPtrW(target, GWLP_USERDATA);
    if (key == VK_ESCAPE) {
        DestroyWindow(target);
    } else if (key == VK_RETURN && state && IsWindowEnabled(GetDlgItem(target, IDC_CLONE_SUBMIT))) {
        if (perform_clone(state)) {
            DestroyWindow(target);
        }
    }
}

static void handle_log_global_hotkey(HWND target, WPARAM key) {
    LogWindowState* state = (LogWindowState*)GetWindowLongPtrW(target, GWLP_USERDATA);
    if (!state) {
        return;
    }
    if (key == VK_ESCAPE) {
        DestroyWindow(target);
    } else if (key == VK_F5) {
        load_log_entries(state);
    }
}

static int show_clone_window(const wchar_t* path) {
    WNDCLASSW wc;
    HWND hwnd;
    CloneWindowState* state;

    state = (CloneWindowState*)calloc(1, sizeof(CloneWindowState));
    if (!state) {
        show_error_message(NULL, APP_TITLE, L"Out of memory.");
        return 1;
    }

    StringCchCopyW(state->initial_path, ARRAYSIZE(state->initial_path), path);

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = clone_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCloneWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!g_commit_background_brush) {
        g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
    }
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, wc.lpszClassName, L"gitPrime Clone", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 760, 258, NULL, NULL, g_instance, state);
    if (!hwnd) {
        free(state);
        show_error_message(NULL, APP_TITLE, L"Unable to create the clone window.");
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return run_window_loop();
}

/* Window titles read "<repository folder> - Commit" and "<repository folder> - Log". */
static void build_repo_window_title(const wchar_t* repo_root, const wchar_t* page, wchar_t* output, size_t output_count) {
    wchar_t name[MAX_PATH];
    const wchar_t* folder;

    if (!output || output_count == 0) {
        return;
    }

    StringCchCopyW(name, ARRAYSIZE(name), repo_root ? repo_root : L"");
    normalize_directory(name);
    folder = PathFindFileNameW(name);
    if (!folder || !folder[0]) {
        folder = name;
    }
    StringCchPrintfW(output, output_count, L"%s - %s", folder, page ? page : L"");
}

static int show_log_window(const wchar_t* path) {
    WNDCLASSW wc;
    WNDCLASSW header_wc;
    WNDCLASSW view_wc;
    HWND hwnd;
    LogWindowState* state;
    wchar_t repo_root[MAX_PATH];
    wchar_t title[MAX_PATH + 32];

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, L"Show Log", L"Selected path is not inside a git repository.");
        return 1;
    }

    state = (LogWindowState*)calloc(1, sizeof(LogWindowState));
    if (!state) {
        show_error_message(NULL, APP_TITLE, L"Out of memory.");
        return 1;
    }

    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), repo_root);
    build_repo_window_title(repo_root, L"Log", title, ARRAYSIZE(title));

    ZeroMemory(&wc, sizeof(wc));
    ZeroMemory(&header_wc, sizeof(header_wc));
    ZeroMemory(&view_wc, sizeof(view_wc));
    header_wc.lpfnWndProc = commit_changes_header_proc;
    header_wc.style = CS_HREDRAW | CS_VREDRAW;
    header_wc.hInstance = g_instance;
    header_wc.lpszClassName = L"gitPrimeCommitChangesHeader";
    header_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    header_wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&header_wc);
    view_wc.lpfnWndProc = commit_changes_view_proc;
    view_wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    view_wc.hInstance = g_instance;
    view_wc.lpszClassName = L"gitPrimeCommitChangesView";
    view_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    view_wc.hbrBackground = g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&view_wc);
    wc.lpfnWndProc = log_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeLogWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1100, 720, NULL, NULL, g_instance, state);
    if (!hwnd) {
        free(state);
        show_error_message(NULL, APP_TITLE, L"Unable to create the log window.");
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return run_window_loop();
}

static int run_repo_command_window(const wchar_t* path, const wchar_t* title, const wchar_t* arguments, BOOL confirm_first) {
    wchar_t repo_root[MAX_PATH];
    wchar_t message[512];

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, title ? title : APP_TITLE, L"Selected path is not inside a git repository.");
        return 1;
    }
    if (confirm_first) {
        StringCchPrintfW(message, ARRAYSIZE(message), L"Run this operation in:\r\n\r\n%s\r\n\r\n%s", repo_root, arguments);
        if (MessageBoxW(NULL, message, title ? title : APP_TITLE, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
            return 1;
        }
    }
    return run_repo_operation_with_output(NULL, repo_root, title, arguments) ? 0 : 1;
}

static int compare_repo_worktree_window(const wchar_t* path) {
    wchar_t repo_root[MAX_PATH];
    wchar_t* output = NULL;
    DWORD exit_code;

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, L"Compare", L"Selected path is not inside a git repository.");
        return 1;
    }
    if (!run_git_capture(repo_root, L"rev-parse --verify HEAD", &output, &exit_code) || exit_code != 0 || !output) {
        free(output);
        show_error_message(NULL, L"Compare", L"Unable to resolve HEAD.");
        return 1;
    }
    trim_git_output_line(output);
    if (!open_repo_diff_patch(NULL, repo_root, output)) {
        free(output);
        show_error_message(NULL, L"Compare", L"Unable to compare HEAD with the working tree.");
        return 1;
    }
    free(output);
    return 0;
}

static int show_commit_window_owned(const wchar_t* path, HWND owner) {
    WNDCLASSW wc;
    WNDCLASSW header_wc;
    WNDCLASSW view_wc;
    HWND hwnd;
    HICON big_icon;
    HICON small_icon;
    CommitWindowState* state;
    wchar_t repo_root[MAX_PATH];
    wchar_t title[MAX_PATH + 32];

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        show_error_message(NULL, L"Commit", L"Selected path is not inside a git repository.");
        return 1;
    }

    state = (CommitWindowState*)calloc(1, sizeof(CommitWindowState));
    if (!state) {
        show_error_message(NULL, APP_TITLE, L"Out of memory.");
        return 1;
    }

    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), repo_root);
    StringCchCopyW(state->initial_path, ARRAYSIZE(state->initial_path), path);
    state->selection_anchor = -1;
    build_scope_prefix(repo_root, path, state->scope_prefix, ARRAYSIZE(state->scope_prefix));
    build_repo_window_title(repo_root, L"Commit", title, ARRAYSIZE(title));
    append_commit_timing_log(L"show commit window begin");

    ZeroMemory(&wc, sizeof(wc));
    ZeroMemory(&header_wc, sizeof(header_wc));
    ZeroMemory(&view_wc, sizeof(view_wc));
    header_wc.lpfnWndProc = commit_changes_header_proc;
    header_wc.style = CS_HREDRAW | CS_VREDRAW;
    header_wc.hInstance = g_instance;
    header_wc.lpszClassName = L"gitPrimeCommitChangesHeader";
    header_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    header_wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&header_wc);
    view_wc.lpfnWndProc = commit_changes_view_proc;
    view_wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    view_wc.hInstance = g_instance;
    view_wc.lpszClassName = L"gitPrimeCommitChangesView";
    view_wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    view_wc.hbrBackground = g_commit_edit_brush ? g_commit_edit_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&view_wc);
    register_commit_toggle_button_class();

    wc.lpfnWndProc = commit_window_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeCommitWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!g_commit_background_brush) {
        g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
    }
    wc.hbrBackground = g_commit_background_brush;
    RegisterClassW(&wc);

    append_commit_timing_log(L"show commit CreateWindowEx begin");
    hwnd = CreateWindowExW(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1010, 688, owner, NULL, g_instance, state);
    append_commit_timing_log(L"show commit CreateWindowEx end");
    if (!hwnd) {
        free(state);
        show_error_message(NULL, APP_TITLE, L"Unable to create the commit window.");
        return 1;
    }

    big_icon = load_install_icon(L"icons\\gitPrime.ico", GetSystemMetrics(SM_CXICON));
    small_icon = load_install_icon(L"icons\\gitPrime.ico", GetSystemMetrics(SM_CXSMICON));
    if (big_icon) {
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)big_icon);
    }
    if (small_icon) {
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
    }

    if (owner && IsWindow(owner)) {
        EnableWindow(owner, FALSE);
    }
    append_commit_timing_log(L"show commit ShowWindow begin");
    ShowWindow(hwnd, SW_SHOW);
    append_commit_timing_log(L"show commit ShowWindow end");
    append_commit_timing_log(L"show commit UpdateWindow begin");
    UpdateWindow(hwnd);
    append_commit_timing_log(L"show commit UpdateWindow end");
    {
        int result = run_window_loop();
        if (owner && IsWindow(owner)) {
            EnableWindow(owner, TRUE);
            SetForegroundWindow(owner);
        }
        return result;
    }
}

static int show_commit_window(const wchar_t* path) {
    return show_commit_window_owned(path, NULL);
}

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

static void bench_write_utf8(const wchar_t* text) {
    HANDLE handle;
    char buffer[16384];
    int length;
    DWORD written;

    if (!text || !text[0]) {
        return;
    }
    handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!handle || handle == INVALID_HANDLE_VALUE) {
        return;
    }
    length = WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer, (int)sizeof(buffer) - 1, NULL, NULL);
    if (length <= 1) {
        return;
    }
    WriteFile(handle, buffer, (DWORD)(length - 1), &written, NULL);
}

static void bench_write_row(const CommitStatusEntry* entry) {
    wchar_t line[2600];

    if (!entry) {
        return;
    }
    if (SUCCEEDED(StringCchPrintfW(
        line,
        ARRAYSIZE(line),
        L"ROW\t%ls\t%d\t%d\t%d\t%ls\n",
        entry->code,
        entry->added_lines,
        entry->removed_lines,
        entry->binary ? 1 : 0,
        entry->path))) {
        bench_write_utf8(line);
    }
}

static void bench_write_metric(const wchar_t* label, unsigned long long value) {
    wchar_t line[256];

    if (SUCCEEDED(StringCchPrintfW(line, ARRAYSIZE(line), L"%ls\t%llu\n", label, value))) {
        bench_write_utf8(line);
    }
}

static int run_bench_status(const wchar_t* path) {
    wchar_t repo_root[MAX_PATH];
    wchar_t* output = NULL;
    DWORD exit_code = 0;
    CommitStatusEntry* entries = NULL;
    size_t entry_count = 0;
    unsigned long long start_tick;
    unsigned long long start_processes;
    unsigned long long elapsed_ms;
    unsigned long long processes;
    size_t entry_index;

    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        bench_write_utf8(L"ERROR\tnot a git repository\n");
        return 1;
    }

    start_processes = g_git_process_count;
    start_tick = GetTickCount();
    if (run_git_capture(repo_root, L"status --short -uall", &output, &exit_code) && exit_code == 0 && output) {
        collect_commit_status_entries(repo_root, output, TRUE, NULL, NULL, &entries, &entry_count);
    }
    elapsed_ms = GetTickCount() - start_tick;
    processes = g_git_process_count - start_processes;

    bench_write_utf8(L"BENCH\tstatus\n");
    bench_write_metric(L"elapsed_ms", elapsed_ms);
    bench_write_metric(L"git_processes", processes);
    bench_write_metric(L"entries", (unsigned long long)entry_count);
    for (entry_index = 0; entry_index < entry_count; ++entry_index) {
        bench_write_row(&entries[entry_index]);
    }
    bench_write_utf8(L"END\n");

    free(entries);
    free(output);
    return 0;
}

static int run_bench_log(const wchar_t* path, int commit_limit) {
    wchar_t repo_root[MAX_PATH];
    wchar_t* output = NULL;
    wchar_t* line;
    wchar_t* context;
    DWORD exit_code = 0;
    unsigned long long start_tick;
    unsigned long long start_processes;
    unsigned long long elapsed_ms;
    unsigned long long processes;
    int printed_commits = 0;
    size_t total_entries = 0;

    if (commit_limit <= 0) {
        commit_limit = 5;
    }
    if (!resolve_repo_root(path, repo_root, ARRAYSIZE(repo_root))) {
        bench_write_utf8(L"ERROR\tnot a git repository\n");
        return 1;
    }

    start_processes = g_git_process_count;
    start_tick = GetTickCount();
    if (!run_git_capture(repo_root, L"log --all --pretty=format:%H -n 300", &output, &exit_code) || exit_code != 0 || !output) {
        bench_write_utf8(L"ERROR\tunable to read git log\n");
        free(output);
        return 1;
    }

    context = NULL;
    line = wcstok_s(output, L"\r\n", &context);
    while (line && printed_commits < commit_limit) {
        CommitStatusEntry* entries = NULL;
        size_t entry_count = 0;
        size_t entry_index;

        if (line[0]) {
            bench_write_utf8(L"COMMIT\t");
            bench_write_utf8(line);
            bench_write_utf8(L"\n");
            if (collect_commit_history_entries(repo_root, line, TRUE, &entries, &entry_count)) {
                for (entry_index = 0; entry_index < entry_count; ++entry_index) {
                    bench_write_row(&entries[entry_index]);
                }
                total_entries += entry_count;
            }
            ++printed_commits;
        }
        free(entries);
        line = wcstok_s(NULL, L"\r\n", &context);
    }
    free(output);

    elapsed_ms = GetTickCount() - start_tick;
    processes = g_git_process_count - start_processes;

    bench_write_utf8(L"BENCH\tlog\n");
    bench_write_metric(L"elapsed_ms", elapsed_ms);
    bench_write_metric(L"git_processes", processes);
    bench_write_metric(L"commits", (unsigned long long)printed_commits);
    bench_write_metric(L"entries", (unsigned long long)total_entries);
    bench_write_utf8(L"END\n");
    return 0;
}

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
