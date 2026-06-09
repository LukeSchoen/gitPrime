#ifndef GITPRIME_CPC_SHIM_OBJBASE_H
#define GITPRIME_CPC_SHIM_OBJBASE_H

#include <windows.h>
#ifndef REFGUID
typedef const GUID* REFGUID;
#endif
#ifndef REFIID
typedef const IID* REFIID;
#endif
#ifndef REFCLSID
typedef const CLSID* REFCLSID;
#endif

#ifndef STDMETHODCALLTYPE
#define STDMETHODCALLTYPE __stdcall
#endif

typedef struct IUnknown IUnknown;
typedef struct IUnknownVtbl {
    HRESULT(STDMETHODCALLTYPE* QueryInterface)(IUnknown* This, REFIID riid, void** ppvObject);
    ULONG(STDMETHODCALLTYPE* AddRef)(IUnknown* This);
    ULONG(STDMETHODCALLTYPE* Release)(IUnknown* This);
} IUnknownVtbl;
struct IUnknown {
    const IUnknownVtbl* lpVtbl;
};

typedef struct IClassFactory IClassFactory;
typedef struct IClassFactoryVtbl {
    HRESULT(STDMETHODCALLTYPE* QueryInterface)(IClassFactory* This, REFIID riid, void** ppvObject);
    ULONG(STDMETHODCALLTYPE* AddRef)(IClassFactory* This);
    ULONG(STDMETHODCALLTYPE* Release)(IClassFactory* This);
    HRESULT(STDMETHODCALLTYPE* CreateInstance)(IClassFactory* This, IUnknown* pUnkOuter, REFIID riid, void** ppvObject);
    HRESULT(STDMETHODCALLTYPE* LockServer)(IClassFactory* This, BOOL fLock);
} IClassFactoryVtbl;
struct IClassFactory {
    const IClassFactoryVtbl* lpVtbl;
};

static const IID IID_IUnknown = { 0x00000000, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID IID_IClassFactory = { 0x00000001, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

#define IUnknown_QueryInterface(This,riid,ppv) ((This)->lpVtbl->QueryInterface((This),(riid),(ppv)))
#define IUnknown_AddRef(This) ((This)->lpVtbl->AddRef((This)))
#define IUnknown_Release(This) ((This)->lpVtbl->Release((This)))

#define IClassFactory_QueryInterface(This,riid,ppv) ((This)->lpVtbl->QueryInterface((This),(riid),(ppv)))
#define IClassFactory_AddRef(This) ((This)->lpVtbl->AddRef((This)))
#define IClassFactory_Release(This) ((This)->lpVtbl->Release((This)))
#define IClassFactory_CreateInstance(This,outer,riid,ppv) ((This)->lpVtbl->CreateInstance((This),(outer),(riid),(ppv)))
#define IClassFactory_LockServer(This,lock) ((This)->lpVtbl->LockServer((This),(lock)))

#ifndef IsEqualIID
#define IsEqualIID(riid1, riid2) (InlineIsEqualGUID(*(riid1), *(riid2)))
#endif
#ifndef IsEqualCLSID
#define IsEqualCLSID(rclsid1, rclsid2) IsEqualIID((rclsid1), (rclsid2))
#endif

#endif
