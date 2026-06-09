#ifndef GITPRIME_CPC_SHIM_SHLWAPI_H
#define GITPRIME_CPC_SHIM_SHLWAPI_H

#include <windows.h>

BOOL WINAPI PathRemoveFileSpecW(LPWSTR pszPath);
BOOL WINAPI PathIsRootW(LPCWSTR pszPath);
BOOL WINAPI PathIsDirectoryW(LPCWSTR pszPath);
LPWSTR WINAPI PathCombineW(LPWSTR pszDest, LPCWSTR pszDir, LPCWSTR pszFile);
LPCWSTR WINAPI PathFindFileNameW(LPCWSTR pszPath);

#endif
