#ifndef GITPRIME_CPC_SHIM_WINDOWSX_H
#define GITPRIME_CPC_SHIM_WINDOWSX_H

#include <windows.h>

#ifndef WC_EDITW
#define WC_EDITW L"Edit"
#endif
#ifndef WC_BUTTONW
#define WC_BUTTONW L"Button"
#endif
#ifndef WC_STATICW
#define WC_STATICW L"Static"
#endif
#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif

#endif
