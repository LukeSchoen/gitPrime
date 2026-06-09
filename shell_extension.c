#define COBJMACROS
#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <objbase.h>
#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stddef.h>
#include <stdlib.h>
#include <strsafe.h>
#include <wchar.h>

#include "shell_extension.h"

typedef struct GitPrimeContextMenu GitPrimeContextMenu;
typedef struct GitPrimeClassFactory GitPrimeClassFactory;

static HINSTANCE g_module;
static long g_dll_ref_count;
static HBITMAP g_gitprime_menu_bitmap;
static HBITMAP g_commit_menu_bitmap;
static HBITMAP g_showlog_menu_bitmap;
static HBITMAP g_clone_menu_bitmap;
static HBITMAP g_createrepo_menu_bitmap;
static HBITMAP g_about_menu_bitmap;

static const CLSID CLSID_GitPrimeShellExtension = { 0xa4e91b5a, 0x9e77, 0x4f6c, { 0x9e, 0xc6, 0x6d, 0x7b, 0x5a, 0x8d, 0x32, 0xe1 } };

struct GitPrimeContextMenu {
    IShellExtInit IShellExtInit_iface;
    IContextMenu IContextMenu_iface;
    long ref_count;
    wchar_t folder_path[MAX_PATH];
    wchar_t repo_path[MAX_PATH];
    BOOL has_path;
    BOOL is_repo;
};

struct GitPrimeClassFactory {
    IClassFactory IClassFactory_iface;
    long ref_count;
};

enum GitPrimeCommandId {
    GITPRIME_CMD_COMMIT = 0,
    GITPRIME_CMD_SHOW_LOG = 1,
    GITPRIME_CMD_CLONE = 2,
    GITPRIME_CMD_CREATE_REPO = 3,
    GITPRIME_CMD_ABOUT = 4
};

static void dll_add_ref(void) {
    InterlockedIncrement(&g_dll_ref_count);
}

static void dll_release(void) {
    InterlockedDecrement(&g_dll_ref_count);
}

static GitPrimeContextMenu* impl_from_shell_ext_init(IShellExtInit* iface) {
    return (GitPrimeContextMenu*)((char*)iface - offsetof(GitPrimeContextMenu, IShellExtInit_iface));
}

static GitPrimeContextMenu* impl_from_context_menu(IContextMenu* iface) {
    return (GitPrimeContextMenu*)((char*)iface - offsetof(GitPrimeContextMenu, IContextMenu_iface));
}

static GitPrimeClassFactory* impl_from_class_factory(IClassFactory* iface) {
    return (GitPrimeClassFactory*)((char*)iface - offsetof(GitPrimeClassFactory, IClassFactory_iface));
}

static BOOL build_sibling_path(const wchar_t* file_name, wchar_t* output, size_t output_count) {
    wchar_t path[MAX_PATH];

    if (GetModuleFileNameW(g_module, path, ARRAYSIZE(path)) == 0) {
        return FALSE;
    }

    if (!PathRemoveFileSpecW(path)) {
        return FALSE;
    }

    return SUCCEEDED(StringCchPrintfW(output, output_count, L"%s\\%s", path, file_name));
}

static HBITMAP create_menu_bitmap_from_icon(const wchar_t* icon_relative_path, int size) {
    wchar_t icon_path[MAX_PATH];
    HICON icon;
    HDC screen_dc;
    HDC memory_dc;
    BITMAPINFO bitmap_info;
    void* bits;
    HBITMAP bitmap;
    HBITMAP old_bitmap;

    if (!build_sibling_path(icon_relative_path, icon_path, ARRAYSIZE(icon_path))) {
        return NULL;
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

    bits = NULL;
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

static HBITMAP get_menu_bitmap(HBITMAP* cache, const wchar_t* icon_relative_path) {
    int icon_size;

    if (*cache) {
        return *cache;
    }

    icon_size = GetSystemMetrics(SM_CXMENUCHECK);
    if (icon_size <= 0) {
        icon_size = 16;
    }

    *cache = create_menu_bitmap_from_icon(icon_relative_path, icon_size);
    return *cache;
}

static BOOL folder_has_git_dir(const wchar_t* folder_path) {
    wchar_t git_path[MAX_PATH];
    wchar_t head_path[MAX_PATH];
    DWORD attributes;

    if (FAILED(StringCchPrintfW(git_path, ARRAYSIZE(git_path), L"%s\\.git", folder_path))) {
        return FALSE;
    }

    attributes = GetFileAttributesW(git_path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        return FALSE;
    }

    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        return TRUE;
    }

    if (FAILED(StringCchPrintfW(head_path, ARRAYSIZE(head_path), L"%s\\HEAD", git_path))) {
        return FALSE;
    }
    return GetFileAttributesW(head_path) != INVALID_FILE_ATTRIBUTES;
}

static BOOL detect_repo_path(const wchar_t* folder_path, wchar_t* repo_path, size_t repo_path_count) {
    wchar_t candidate[MAX_PATH];

    if (!folder_path || !folder_path[0]) {
        return FALSE;
    }

    if (FAILED(StringCchCopyW(candidate, ARRAYSIZE(candidate), folder_path))) {
        return FALSE;
    }

    while (candidate[0]) {
        if (folder_has_git_dir(candidate)) {
            return SUCCEEDED(StringCchCopyW(repo_path, repo_path_count, candidate));
        }

        if (PathIsRootW(candidate) || !PathRemoveFileSpecW(candidate)) {
            break;
        }
    }

    repo_path[0] = L'\0';
    return FALSE;
}

static BOOL load_path_from_data_object(IDataObject* data_object, wchar_t* path, size_t path_count) {
    FORMATETC format;
    STGMEDIUM medium;
    HDROP drop;
    UINT file_count;
    UINT length;
    BOOL ok;

    if (!data_object) {
        return FALSE;
    }

    format.cfFormat = CF_HDROP;
    format.ptd = NULL;
    format.dwAspect = DVASPECT_CONTENT;
    format.lindex = -1;
    format.tymed = TYMED_HGLOBAL;

    if (FAILED(IDataObject_GetData(data_object, &format, &medium))) {
        return FALSE;
    }

    drop = (HDROP)GlobalLock(medium.hGlobal);
    if (!drop) {
        ReleaseStgMedium(&medium);
        return FALSE;
    }

    file_count = DragQueryFileW(drop, 0xFFFFFFFF, NULL, 0);
    ok = FALSE;
    if (file_count == 1) {
        length = DragQueryFileW(drop, 0, path, (UINT)path_count);
        ok = length > 0 && length < path_count;
    }

    GlobalUnlock(medium.hGlobal);
    ReleaseStgMedium(&medium);
    return ok;
}

static BOOL resolve_target_folder(GitPrimeContextMenu* self, LPCITEMIDLIST pidl_folder, IDataObject* data_object) {
    DWORD attributes;

    self->has_path = FALSE;
    self->is_repo = FALSE;
    self->folder_path[0] = L'\0';
    self->repo_path[0] = L'\0';

    if (load_path_from_data_object(data_object, self->folder_path, ARRAYSIZE(self->folder_path))) {
        self->has_path = TRUE;
    } else if (pidl_folder && SHGetPathFromIDListW(pidl_folder, self->folder_path)) {
        self->has_path = TRUE;
    }

    if (!self->has_path) {
        return FALSE;
    }

    attributes = GetFileAttributesW(self->folder_path);
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        self->has_path = FALSE;
        self->folder_path[0] = L'\0';
        return FALSE;
    }

    self->is_repo = detect_repo_path(self->folder_path, self->repo_path, ARRAYSIZE(self->repo_path));
    return TRUE;
}

static HRESULT launch_gitprime_command(const wchar_t* verb, const wchar_t* folder_path) {
    wchar_t exe_path[MAX_PATH];
    wchar_t parameters[(MAX_PATH * 2) + 64];
    SHELLEXECUTEINFOW execute_info;

    if (!build_sibling_path(L"gitPrime.exe", exe_path, ARRAYSIZE(exe_path))) {
        return E_FAIL;
    }

    if (folder_path && folder_path[0]) {
        if (FAILED(StringCchPrintfW(parameters, ARRAYSIZE(parameters), L"%s \"%s\"", verb, folder_path))) {
            return E_FAIL;
        }
    } else if (FAILED(StringCchPrintfW(parameters, ARRAYSIZE(parameters), L"%s", verb))) {
        return E_FAIL;
    }

    ZeroMemory(&execute_info, sizeof(execute_info));
    execute_info.cbSize = sizeof(execute_info);
    execute_info.fMask = SEE_MASK_FLAG_NO_UI;
    execute_info.lpFile = exe_path;
    execute_info.lpParameters = parameters;
    execute_info.nShow = SW_SHOWNORMAL;

    return ShellExecuteExW(&execute_info) ? S_OK : HRESULT_FROM_WIN32(GetLastError());
}

static HRESULT STDMETHODCALLTYPE gitprime_shell_ext_init_query_interface(IShellExtInit* iface, REFIID riid, void** object);
static ULONG STDMETHODCALLTYPE gitprime_shell_ext_init_add_ref(IShellExtInit* iface);
static ULONG STDMETHODCALLTYPE gitprime_shell_ext_init_release(IShellExtInit* iface);
static HRESULT STDMETHODCALLTYPE gitprime_shell_ext_init_initialize(IShellExtInit* iface, LPCITEMIDLIST pidl_folder, IDataObject* data_object, HKEY prog_id);
static HRESULT STDMETHODCALLTYPE gitprime_context_menu_query_interface(IContextMenu* iface, REFIID riid, void** object);
static ULONG STDMETHODCALLTYPE gitprime_context_menu_add_ref(IContextMenu* iface);
static ULONG STDMETHODCALLTYPE gitprime_context_menu_release(IContextMenu* iface);
static HRESULT STDMETHODCALLTYPE gitprime_context_menu_query_context_menu(IContextMenu* iface, HMENU menu, UINT index_menu, UINT id_cmd_first, UINT id_cmd_last, UINT flags);
static HRESULT STDMETHODCALLTYPE gitprime_context_menu_invoke_command(IContextMenu* iface, CMINVOKECOMMANDINFO* command_info);
static HRESULT STDMETHODCALLTYPE gitprime_context_menu_get_command_string(IContextMenu* iface, UINT_PTR command_id, UINT type, UINT* reserved, CHAR* name, UINT max_count);
static HRESULT STDMETHODCALLTYPE gitprime_class_factory_query_interface(IClassFactory* iface, REFIID riid, void** object);
static ULONG STDMETHODCALLTYPE gitprime_class_factory_add_ref(IClassFactory* iface);
static ULONG STDMETHODCALLTYPE gitprime_class_factory_release(IClassFactory* iface);
static HRESULT STDMETHODCALLTYPE gitprime_class_factory_create_instance(IClassFactory* iface, IUnknown* outer, REFIID riid, void** object);
static HRESULT STDMETHODCALLTYPE gitprime_class_factory_lock_server(IClassFactory* iface, BOOL lock);

static IShellExtInitVtbl g_shell_ext_init_vtbl = {
    gitprime_shell_ext_init_query_interface,
    gitprime_shell_ext_init_add_ref,
    gitprime_shell_ext_init_release,
    gitprime_shell_ext_init_initialize
};

static IContextMenuVtbl g_context_menu_vtbl = {
    gitprime_context_menu_query_interface,
    gitprime_context_menu_add_ref,
    gitprime_context_menu_release,
    gitprime_context_menu_query_context_menu,
    gitprime_context_menu_invoke_command,
    gitprime_context_menu_get_command_string
};

static IClassFactoryVtbl g_class_factory_vtbl = {
    gitprime_class_factory_query_interface,
    gitprime_class_factory_add_ref,
    gitprime_class_factory_release,
    gitprime_class_factory_create_instance,
    gitprime_class_factory_lock_server
};

static GitPrimeContextMenu* create_context_menu_instance(void) {
    GitPrimeContextMenu* self = (GitPrimeContextMenu*)calloc(1, sizeof(GitPrimeContextMenu));
    if (!self) {
        return NULL;
    }

    self->IShellExtInit_iface.lpVtbl = &g_shell_ext_init_vtbl;
    self->IContextMenu_iface.lpVtbl = &g_context_menu_vtbl;
    self->ref_count = 1;
    dll_add_ref();
    return self;
}

static GitPrimeClassFactory* create_class_factory_instance(void) {
    GitPrimeClassFactory* self = (GitPrimeClassFactory*)calloc(1, sizeof(GitPrimeClassFactory));
    if (!self) {
        return NULL;
    }

    self->IClassFactory_iface.lpVtbl = &g_class_factory_vtbl;
    self->ref_count = 1;
    dll_add_ref();
    return self;
}

static HRESULT STDMETHODCALLTYPE gitprime_shell_ext_init_query_interface(IShellExtInit* iface, REFIID riid, void** object) {
    GitPrimeContextMenu* self = impl_from_shell_ext_init(iface);
    return IContextMenu_QueryInterface(&self->IContextMenu_iface, riid, object);
}

static ULONG STDMETHODCALLTYPE gitprime_shell_ext_init_add_ref(IShellExtInit* iface) {
    GitPrimeContextMenu* self = impl_from_shell_ext_init(iface);
    return (ULONG)InterlockedIncrement(&self->ref_count);
}

static ULONG STDMETHODCALLTYPE gitprime_shell_ext_init_release(IShellExtInit* iface) {
    GitPrimeContextMenu* self = impl_from_shell_ext_init(iface);
    long ref_count = InterlockedDecrement(&self->ref_count);
    if (ref_count == 0) {
        free(self);
        dll_release();
    }
    return (ULONG)ref_count;
}

static HRESULT STDMETHODCALLTYPE gitprime_shell_ext_init_initialize(IShellExtInit* iface, LPCITEMIDLIST pidl_folder, IDataObject* data_object, HKEY prog_id) {
    GitPrimeContextMenu* self = impl_from_shell_ext_init(iface);
    (void)prog_id;
    return resolve_target_folder(self, pidl_folder, data_object) ? S_OK : E_FAIL;
}

static HRESULT STDMETHODCALLTYPE gitprime_context_menu_query_interface(IContextMenu* iface, REFIID riid, void** object) {
    GitPrimeContextMenu* self = impl_from_context_menu(iface);

    if (!object) {
        return E_POINTER;
    }

    *object = NULL;
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IContextMenu)) {
        *object = &self->IContextMenu_iface;
    } else if (IsEqualIID(riid, &IID_IShellExtInit)) {
        *object = &self->IShellExtInit_iface;
    } else {
        return E_NOINTERFACE;
    }

    IContextMenu_AddRef(&self->IContextMenu_iface);
    return S_OK;
}

static ULONG STDMETHODCALLTYPE gitprime_context_menu_add_ref(IContextMenu* iface) {
    GitPrimeContextMenu* self = impl_from_context_menu(iface);
    return (ULONG)InterlockedIncrement(&self->ref_count);
}

static ULONG STDMETHODCALLTYPE gitprime_context_menu_release(IContextMenu* iface) {
    GitPrimeContextMenu* self = impl_from_context_menu(iface);
    long ref_count = InterlockedDecrement(&self->ref_count);
    if (ref_count == 0) {
        free(self);
        dll_release();
    }
    return (ULONG)ref_count;
}

static HRESULT STDMETHODCALLTYPE gitprime_context_menu_query_context_menu(IContextMenu* iface, HMENU menu, UINT index_menu, UINT id_cmd_first, UINT id_cmd_last, UINT flags) {
    GitPrimeContextMenu* self = impl_from_context_menu(iface);
    HMENU submenu;
    MENUITEMINFOW item_info;
    UINT insert_index;

    (void)id_cmd_last;

    if ((flags & CMF_DEFAULTONLY) != 0 || !self->has_path) {
        return MAKE_HRESULT(SEVERITY_SUCCESS, 0, 0);
    }

    submenu = CreatePopupMenu();
    if (!submenu) {
        return E_OUTOFMEMORY;
    }

    ZeroMemory(&item_info, sizeof(item_info));
    item_info.cbSize = sizeof(item_info);
    insert_index = index_menu;
    item_info.fMask = MIIM_FTYPE;
    item_info.fType = MFT_SEPARATOR;
    InsertMenuItemW(menu, insert_index++, TRUE, &item_info);

    ZeroMemory(&item_info, sizeof(item_info));
    item_info.cbSize = sizeof(item_info);
    item_info.fMask = MIIM_ID | MIIM_STRING | MIIM_BITMAP;

    if (self->is_repo) {
        item_info.wID = id_cmd_first + GITPRIME_CMD_COMMIT;
        item_info.dwTypeData = L"Commit";
        item_info.hbmpItem = get_menu_bitmap(&g_commit_menu_bitmap, L"icons\\commit.ico");
        InsertMenuItemW(menu, insert_index++, TRUE, &item_info);

        item_info.wID = id_cmd_first + GITPRIME_CMD_SHOW_LOG;
        item_info.dwTypeData = L"Show Log";
        item_info.hbmpItem = get_menu_bitmap(&g_showlog_menu_bitmap, L"icons\\showlog.ico");
        InsertMenuItemW(menu, insert_index++, TRUE, &item_info);
    } else {
        item_info.wID = id_cmd_first + GITPRIME_CMD_CLONE;
        item_info.dwTypeData = L"Clone...";
        item_info.hbmpItem = get_menu_bitmap(&g_clone_menu_bitmap, L"icons\\clone.ico");
        InsertMenuItemW(menu, insert_index++, TRUE, &item_info);

        item_info.wID = id_cmd_first + GITPRIME_CMD_CREATE_REPO;
        item_info.dwTypeData = L"Create Repo";
        item_info.hbmpItem = get_menu_bitmap(&g_createrepo_menu_bitmap, L"icons\\createrepo.ico");
        InsertMenuItemW(menu, insert_index++, TRUE, &item_info);
    }

    ZeroMemory(&item_info, sizeof(item_info));
    item_info.cbSize = sizeof(item_info);
    item_info.fMask = MIIM_ID | MIIM_STRING | MIIM_BITMAP;
    item_info.wID = id_cmd_first + GITPRIME_CMD_ABOUT;
    item_info.dwTypeData = L"About";
    item_info.hbmpItem = get_menu_bitmap(&g_about_menu_bitmap, L"icons\\gitPrime.ico");
    InsertMenuItemW(submenu, 0, TRUE, &item_info);

    InsertMenuW(menu, insert_index, MF_BYPOSITION | MF_POPUP | MF_STRING, (UINT_PTR)submenu, L"gitPrime");
    ZeroMemory(&item_info, sizeof(item_info));
    item_info.cbSize = sizeof(item_info);
    item_info.fMask = MIIM_BITMAP;
    item_info.hbmpItem = get_menu_bitmap(&g_gitprime_menu_bitmap, L"icons\\gitPrime.ico");
    SetMenuItemInfoW(menu, insert_index, TRUE, &item_info);
    ++insert_index;

    ZeroMemory(&item_info, sizeof(item_info));
    item_info.cbSize = sizeof(item_info);
    item_info.fMask = MIIM_FTYPE;
    item_info.fType = MFT_SEPARATOR;
    InsertMenuItemW(menu, insert_index, TRUE, &item_info);

    return MAKE_HRESULT(SEVERITY_SUCCESS, 0, GITPRIME_CMD_ABOUT + 1);
}

static HRESULT STDMETHODCALLTYPE gitprime_context_menu_invoke_command(IContextMenu* iface, CMINVOKECOMMANDINFO* command_info) {
    GitPrimeContextMenu* self = impl_from_context_menu(iface);
    UINT_PTR command_id;

    if (!self->has_path) {
        return E_FAIL;
    }

    if (HIWORD(command_info->lpVerb) != 0) {
        return E_FAIL;
    }

    command_id = LOWORD(command_info->lpVerb);
    switch (command_id) {
    case GITPRIME_CMD_COMMIT:
        return self->is_repo ? launch_gitprime_command(L"commit", self->folder_path) : E_FAIL;
    case GITPRIME_CMD_SHOW_LOG:
        return self->is_repo ? launch_gitprime_command(L"showlog", self->repo_path) : E_FAIL;
    case GITPRIME_CMD_CLONE:
        return !self->is_repo ? launch_gitprime_command(L"clone", self->folder_path) : E_FAIL;
    case GITPRIME_CMD_CREATE_REPO:
        return !self->is_repo ? launch_gitprime_command(L"createrepo", self->folder_path) : E_FAIL;
    case GITPRIME_CMD_ABOUT:
        return launch_gitprime_command(L"about", NULL);
    default:
        return E_FAIL;
    }
}

static HRESULT STDMETHODCALLTYPE gitprime_context_menu_get_command_string(IContextMenu* iface, UINT_PTR command_id, UINT type, UINT* reserved, CHAR* name, UINT max_count) {
    (void)iface;
    (void)command_id;
    (void)type;
    (void)reserved;
    (void)name;
    (void)max_count;
    return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE gitprime_class_factory_query_interface(IClassFactory* iface, REFIID riid, void** object) {
    GitPrimeClassFactory* self = impl_from_class_factory(iface);

    if (!object) {
        return E_POINTER;
    }

    *object = NULL;
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IClassFactory)) {
        *object = &self->IClassFactory_iface;
        IClassFactory_AddRef(&self->IClassFactory_iface);
        return S_OK;
    }

    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE gitprime_class_factory_add_ref(IClassFactory* iface) {
    GitPrimeClassFactory* self = impl_from_class_factory(iface);
    return (ULONG)InterlockedIncrement(&self->ref_count);
}

static ULONG STDMETHODCALLTYPE gitprime_class_factory_release(IClassFactory* iface) {
    GitPrimeClassFactory* self = impl_from_class_factory(iface);
    long ref_count = InterlockedDecrement(&self->ref_count);
    if (ref_count == 0) {
        free(self);
        dll_release();
    }
    return (ULONG)ref_count;
}

static HRESULT STDMETHODCALLTYPE gitprime_class_factory_create_instance(IClassFactory* iface, IUnknown* outer, REFIID riid, void** object) {
    GitPrimeContextMenu* instance;
    HRESULT hr;

    (void)iface;

    if (outer) {
        return CLASS_E_NOAGGREGATION;
    }

    instance = create_context_menu_instance();
    if (!instance) {
        return E_OUTOFMEMORY;
    }

    hr = IContextMenu_QueryInterface(&instance->IContextMenu_iface, riid, object);
    IContextMenu_Release(&instance->IContextMenu_iface);
    return hr;
}

static HRESULT STDMETHODCALLTYPE gitprime_class_factory_lock_server(IClassFactory* iface, BOOL lock) {
    (void)iface;
    if (lock) {
        dll_add_ref();
    } else {
        dll_release();
    }
    return S_OK;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_gitprime_menu_bitmap) {
            DeleteObject(g_gitprime_menu_bitmap);
            g_gitprime_menu_bitmap = NULL;
        }
        if (g_commit_menu_bitmap) {
            DeleteObject(g_commit_menu_bitmap);
            g_commit_menu_bitmap = NULL;
        }
        if (g_showlog_menu_bitmap) {
            DeleteObject(g_showlog_menu_bitmap);
            g_showlog_menu_bitmap = NULL;
        }
        if (g_clone_menu_bitmap) {
            DeleteObject(g_clone_menu_bitmap);
            g_clone_menu_bitmap = NULL;
        }
        if (g_createrepo_menu_bitmap) {
            DeleteObject(g_createrepo_menu_bitmap);
            g_createrepo_menu_bitmap = NULL;
        }
        if (g_about_menu_bitmap) {
            DeleteObject(g_about_menu_bitmap);
            g_about_menu_bitmap = NULL;
        }
    }
    return TRUE;
}

__declspec(dllexport) HRESULT STDMETHODCALLTYPE DllCanUnloadNow(void) {
    return g_dll_ref_count == 0 ? S_OK : S_FALSE;
}

__declspec(dllexport) HRESULT STDMETHODCALLTYPE DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* object) {
    GitPrimeClassFactory* factory;
    HRESULT hr;

    if (!IsEqualCLSID(rclsid, &CLSID_GitPrimeShellExtension)) {
        return CLASS_E_CLASSNOTAVAILABLE;
    }

    factory = create_class_factory_instance();
    if (!factory) {
        return E_OUTOFMEMORY;
    }

    hr = IClassFactory_QueryInterface(&factory->IClassFactory_iface, riid, object);
    IClassFactory_Release(&factory->IClassFactory_iface);
    return hr;
}
