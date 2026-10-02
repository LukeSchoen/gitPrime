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

