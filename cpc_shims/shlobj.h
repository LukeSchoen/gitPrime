#ifndef GITPRIME_CPC_SHIM_SHLOBJ_H
#define GITPRIME_CPC_SHIM_SHLOBJ_H

#include <windows.h>
#include "objbase.h"

typedef struct _ITEMIDLIST ITEMIDLIST;
typedef ITEMIDLIST* LPITEMIDLIST;
typedef const ITEMIDLIST* LPCITEMIDLIST;

#ifndef CLIPFORMAT
typedef WORD CLIPFORMAT;
#endif

typedef struct tagFORMATETC {
    CLIPFORMAT cfFormat;
    void* ptd;
    DWORD dwAspect;
    LONG lindex;
    DWORD tymed;
} FORMATETC;

typedef struct tagSTGMEDIUM {
    DWORD tymed;
    HGLOBAL hGlobal;
    IUnknown* pUnkForRelease;
} STGMEDIUM;

#define TYMED_HGLOBAL 1
#define DVASPECT_CONTENT 1
#define CMF_DEFAULTONLY 0x00000001
#define SHCNE_ASSOCCHANGED 0x08000000L
#define SHCNF_IDLIST 0x0000

typedef struct IDataObject IDataObject;
typedef struct IDataObjectVtbl {
    HRESULT(STDMETHODCALLTYPE* QueryInterface)(IDataObject*, REFIID, void**);
    ULONG(STDMETHODCALLTYPE* AddRef)(IDataObject*);
    ULONG(STDMETHODCALLTYPE* Release)(IDataObject*);
    HRESULT(STDMETHODCALLTYPE* GetData)(IDataObject*, FORMATETC*, STGMEDIUM*);
} IDataObjectVtbl;
struct IDataObject {
    const IDataObjectVtbl* lpVtbl;
};

#define IDataObject_GetData(This,f,m) ((This)->lpVtbl->GetData((This),(f),(m)))

typedef struct IShellExtInit IShellExtInit;
typedef struct IShellExtInitVtbl {
    HRESULT(STDMETHODCALLTYPE* QueryInterface)(IShellExtInit*, REFIID, void**);
    ULONG(STDMETHODCALLTYPE* AddRef)(IShellExtInit*);
    ULONG(STDMETHODCALLTYPE* Release)(IShellExtInit*);
    HRESULT(STDMETHODCALLTYPE* Initialize)(IShellExtInit*, LPCITEMIDLIST, IDataObject*, HKEY);
} IShellExtInitVtbl;
struct IShellExtInit {
    const IShellExtInitVtbl* lpVtbl;
};

static const IID IID_IShellExtInit = { 0x000214e8, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

#define IShellExtInit_QueryInterface(This,riid,ppv) ((This)->lpVtbl->QueryInterface((This),(riid),(ppv)))
#define IShellExtInit_AddRef(This) ((This)->lpVtbl->AddRef((This)))
#define IShellExtInit_Release(This) ((This)->lpVtbl->Release((This)))

typedef struct IContextMenu IContextMenu;
typedef struct CMINVOKECOMMANDINFO {
    DWORD cbSize;
    DWORD fMask;
    HWND hwnd;
    LPCSTR lpVerb;
    LPCSTR lpParameters;
    LPCSTR lpDirectory;
    int nShow;
    DWORD dwHotKey;
    HANDLE hIcon;
    LPCWSTR lpTitle;
    LPCWSTR lpVerbW;
    LPCWSTR lpParametersW;
    LPCWSTR lpDirectoryW;
    LPCWSTR lpTitleW;
    POINT ptInvoke;
} CMINVOKECOMMANDINFO;

typedef struct IContextMenuVtbl {
    HRESULT(STDMETHODCALLTYPE* QueryInterface)(IContextMenu*, REFIID, void**);
    ULONG(STDMETHODCALLTYPE* AddRef)(IContextMenu*);
    ULONG(STDMETHODCALLTYPE* Release)(IContextMenu*);
    HRESULT(STDMETHODCALLTYPE* QueryContextMenu)(IContextMenu*, HMENU, UINT, UINT, UINT, UINT);
    HRESULT(STDMETHODCALLTYPE* InvokeCommand)(IContextMenu*, CMINVOKECOMMANDINFO*);
    HRESULT(STDMETHODCALLTYPE* GetCommandString)(IContextMenu*, UINT_PTR, UINT, UINT*, CHAR*, UINT);
} IContextMenuVtbl;
struct IContextMenu {
    const IContextMenuVtbl* lpVtbl;
};

static const IID IID_IContextMenu = { 0x000214e4, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

#define IContextMenu_QueryInterface(This,riid,ppv) ((This)->lpVtbl->QueryInterface((This),(riid),(ppv)))
#define IContextMenu_AddRef(This) ((This)->lpVtbl->AddRef((This)))
#define IContextMenu_Release(This) ((This)->lpVtbl->Release((This)))

BOOL WINAPI SHGetPathFromIDListW(LPCITEMIDLIST pidl, LPWSTR pszPath);
void WINAPI SHChangeNotify(LONG wEventId, UINT uFlags, const void* dwItem1, const void* dwItem2);
void WINAPI ReleaseStgMedium(STGMEDIUM* pmedium);

#endif
