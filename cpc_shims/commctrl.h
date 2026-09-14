#ifndef GITPRIME_CPC_SHIM_COMMCTRL_H
#define GITPRIME_CPC_SHIM_COMMCTRL_H

#include <windows.h>

typedef HANDLE HIMAGELIST;

typedef struct tagINITCOMMONCONTROLSEX {
    DWORD dwSize;
    DWORD dwICC;
} INITCOMMONCONTROLSEX, *LPINITCOMMONCONTROLSEX;

#define ICC_LISTVIEW_CLASSES 0x00000001
#define ICC_STANDARD_CLASSES 0x00004000
#define WC_LISTVIEWW L"SysListView32"
#define LVSIL_STATE 2
#define ILC_MASK 0x00000001
#define ILC_COLOR32 0x00000020
#define LVM_FIRST 0x1000
#define LVM_SETIMAGELIST (LVM_FIRST + 3)
#define LVM_INSERTITEMW (LVM_FIRST + 77)
#define LVM_SETITEMW (LVM_FIRST + 76)
#define LVM_SETITEMTEXTW (LVM_FIRST + 116)
#define LVM_SETITEMSTATE (LVM_FIRST + 43)
#define LVM_DELETEALLITEMS (LVM_FIRST + 9)
#define LVM_INSERTCOLUMNW (LVM_FIRST + 97)
#define LVM_SETEXTENDEDLISTVIEWSTYLE (LVM_FIRST + 54)

#define LVIF_TEXT 0x0001
#define LVIS_FOCUSED 0x0001
#define LVIS_SELECTED 0x0002
#define LVS_EX_FULLROWSELECT 0x00000020
#define LVS_EX_DOUBLEBUFFER 0x00010000
#define LVS_REPORT 0x0001
#define LVS_SINGLESEL 0x0004
#define LVS_SHOWSELALWAYS 0x0008
#define LVN_FIRST (0U-100U)
#define LVN_ITEMCHANGED (LVN_FIRST-1)

typedef struct tagNMLISTVIEW {
    NMHDR hdr;
    int iItem;
    int iSubItem;
    UINT uNewState;
    UINT uOldState;
    UINT uChanged;
    POINT ptAction;
    LPARAM lParam;
} NMLISTVIEW;

typedef struct tagNMLVCUSTOMDRAW {
    NMHDR hdr;
    DWORD dwDrawStage;
    HDC hdc;
    RECT rc;
    DWORD_PTR dwItemSpec;
    UINT uItemState;
    LPARAM lItemlParam;
} NMLVCUSTOMDRAW, *LPNMLVCUSTOMDRAW;

typedef struct tagLVITEMW {
    UINT mask;
    int iItem;
    int iSubItem;
    UINT state;
    UINT stateMask;
    LPWSTR pszText;
    int cchTextMax;
    int iImage;
    LPARAM lParam;
    int iIndent;
    int iGroupId;
    UINT cColumns;
    PUINT puColumns;
    int* piColFmt;
    int iGroup;
} LVITEMW;

typedef struct tagLVCOLUMNW {
    UINT mask;
    int fmt;
    int cx;
    LPWSTR pszText;
    int cchTextMax;
    int iSubItem;
    int iImage;
    int iOrder;
    int cxMin;
    int cxDefault;
    int cxIdeal;
} LVCOLUMNW;

#define LVCF_FMT 0x0001
#define LVCF_WIDTH 0x0002
#define LVCF_TEXT 0x0004
#define LVCF_SUBITEM 0x0008
#define LVCFMT_LEFT 0x0000

typedef LRESULT (CALLBACK *SUBCLASSPROC)(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
BOOL WINAPI SetWindowSubclass(HWND hwnd, SUBCLASSPROC proc, UINT_PTR id, DWORD_PTR data);
BOOL WINAPI RemoveWindowSubclass(HWND hwnd, SUBCLASSPROC proc, UINT_PTR id);
LRESULT WINAPI DefSubclassProc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param);
BOOL WINAPI _TrackMouseEvent(LPTRACKMOUSEEVENT tracking);

BOOL WINAPI InitCommonControlsEx(const INITCOMMONCONTROLSEX* lpInitCtrls);
HIMAGELIST WINAPI ImageList_Create(int cx, int cy, UINT flags, int cInitial, int cGrow);
int WINAPI ImageList_AddMasked(HIMAGELIST himl, HBITMAP hbmImage, COLORREF crMask);
BOOL WINAPI ImageList_Destroy(HIMAGELIST himl);

#ifndef ListView_SetImageList
#define ListView_SetImageList(hwnd, himl, iImageList) \
    (HIMAGELIST)SendMessageW((hwnd), LVM_SETIMAGELIST, (WPARAM)(iImageList), (LPARAM)(HIMAGELIST)(himl))
#endif
#ifndef ListView_DeleteAllItems
#define ListView_DeleteAllItems(hwnd) ((BOOL)SendMessageW((hwnd), LVM_DELETEALLITEMS, 0, 0))
#endif
#ifndef ListView_SetItemText
#define ListView_SetItemText(hwnd, i, iSubItem_, pszText_) do { \
    LVITEMW _lvi; ZeroMemory(&_lvi, sizeof(_lvi)); _lvi.iSubItem = (iSubItem_); _lvi.pszText = (pszText_); \
    SendMessageW((hwnd), LVM_SETITEMTEXTW, (WPARAM)(i), (LPARAM)&_lvi); \
} while (0)
#endif
#ifndef ListView_SetItemState
#define ListView_SetItemState(hwnd, i, data, mask) do { \
    LVITEMW _lvi; ZeroMemory(&_lvi, sizeof(_lvi)); _lvi.stateMask = (mask); _lvi.state = (data); \
    SendMessageW((hwnd), LVM_SETITEMSTATE, (WPARAM)(i), (LPARAM)&_lvi); \
} while (0)
#endif
#ifndef ListView_InsertColumn
#define ListView_InsertColumn(hwnd, iCol, pcol) ((int)SendMessageW((hwnd), LVM_INSERTCOLUMNW, (WPARAM)(iCol), (LPARAM)(const LVCOLUMNW*)(pcol)))
#endif
#ifndef ListView_SetExtendedListViewStyle
#define ListView_SetExtendedListViewStyle(hwnd, ex) ((DWORD)SendMessageW((hwnd), LVM_SETEXTENDEDLISTVIEWSTYLE, 0, (LPARAM)(DWORD)(ex)))
#endif

#endif
