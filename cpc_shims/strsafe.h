#ifndef GITPRIME_CPC_SHIM_STRSAFE_H
#define GITPRIME_CPC_SHIM_STRSAFE_H

#include <windows.h>
#include <stdarg.h>
#include <wchar.h>
#include <stdio.h>

#ifndef STRSAFE_E_INSUFFICIENT_BUFFER
#define STRSAFE_E_INSUFFICIENT_BUFFER ((HRESULT)0x8007007AL)
#endif

static __inline HRESULT StringCchCopyW(LPWSTR dst, size_t cchDst, LPCWSTR src) {
    size_t i = 0;
    if (!dst || cchDst == 0) return E_INVALIDARG;
    if (!src) src = L"";
    for (; src[i] && i + 1 < cchDst; ++i) dst[i] = src[i];
    dst[i] = L'\0';
    return src[i] ? STRSAFE_E_INSUFFICIENT_BUFFER : S_OK;
}

static __inline HRESULT StringCchCopyNW(LPWSTR dst, size_t cchDst, LPCWSTR src, size_t cchToCopy) {
    size_t i = 0;
    if (!dst || cchDst == 0) return E_INVALIDARG;
    if (!src) src = L"";
    for (; src[i] && i < cchToCopy && i + 1 < cchDst; ++i) dst[i] = src[i];
    dst[i] = L'\0';
    return (i < cchToCopy && src[i] == L'\0') ? S_OK : (i + 1 < cchDst ? S_OK : STRSAFE_E_INSUFFICIENT_BUFFER);
}

static __inline HRESULT StringCchCatW(LPWSTR dst, size_t cchDst, LPCWSTR src) {
    size_t len = wcslen(dst);
    if (len >= cchDst) return STRSAFE_E_INSUFFICIENT_BUFFER;
    return StringCchCopyW(dst + len, cchDst - len, src);
}

static __inline HRESULT StringCchPrintfW(LPWSTR dst, size_t cchDst, LPCWSTR fmt, ...) {
    int written;
    va_list ap;
    if (!dst || cchDst == 0 || !fmt) return E_INVALIDARG;
    va_start(ap, fmt);
    written = _vsnwprintf(dst, cchDst, fmt, ap);
    va_end(ap);
    if (written < 0 || (size_t)written >= cchDst) {
        dst[cchDst - 1] = L'\0';
        return STRSAFE_E_INSUFFICIENT_BUFFER;
    }
    return S_OK;
}

#endif
