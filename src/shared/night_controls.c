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

