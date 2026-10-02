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

