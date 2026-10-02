static int commit_changes_header_height(void) {
    return 30;
}

static int commit_changes_header_hit_divider(ChangesHeaderState* state, int x) {
    int i;
    int edge = 0;
    if (!state) {
        return -1;
    }
    x += state->horizontal_offset;
    for (i = 0; i < state->column_count; ++i) {
        edge += state->columns[i].width;
        if (x >= edge - 4 && x <= edge + 4) {
            return i;
        }
    }
    return -1;
}

static int commit_changes_header_hit_column(ChangesHeaderState* state, int x) {
    int i;
    int left = 0;
    if (!state) {
        return -1;
    }
    x += state->horizontal_offset;
    for (i = 0; i < state->column_count; ++i) {
        int right = left + state->columns[i].width;
        if (x >= left && x < right) {
            return i;
        }
        left = right;
    }
    return -1;
}

static void commit_changes_header_paint(HWND hwnd, ChangesHeaderState* state, HDC dc) {
    RECT rect;
    int i;
    int left = state ? -state->horizontal_offset : 0;
    HBRUSH bg = CreateSolidBrush(g_commit_header_bg_color);
    HBRUSH border = CreateSolidBrush(g_commit_header_divider_color);
    GetClientRect(hwnd, &rect);
    FillRect(dc, &rect, bg);
    DeleteObject(bg);

    SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, g_changes_header_text_color);
    for (i = 0; state && i < state->column_count; ++i) {
        RECT text_rect;
        text_rect.left = left + 8;
        text_rect.top = rect.top - 2;
        text_rect.right = left + state->columns[i].width - 8;
        text_rect.bottom = rect.bottom - 2;
        DrawTextW(dc, state->columns[i].title, -1, &text_rect, (i >= 3 ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (state->sort_column == i) {
            RECT marker = text_rect;
            marker.left = marker.right - 12;
            DrawTextW(dc, state->sort_ascending ? L"^" : L"v", -1, &marker, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        left += state->columns[i].width;
        if (i < state->column_count) {
            RECT divider = { left - 1, rect.top + 6, left, rect.bottom - 6 };
            FillRect(dc, &divider, border);
        }
    }
    DeleteObject(border);
}

static LRESULT CALLBACK commit_changes_header_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    ChangesHeaderState* state = (ChangesHeaderState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (message) {
    case WM_NCCREATE:
    {
        ChangesHeaderState* created = (ChangesHeaderState*)calloc(1, sizeof(ChangesHeaderState));
        if (!created) {
            return FALSE;
        }
        created->sort_column = 0;
        created->sort_ascending = TRUE;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)created);
        return TRUE;
    }
    case WM_SETCURSOR:
        if (LOWORD(l_param) == HTCLIENT && state) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (commit_changes_header_hit_divider(state, pt.x) >= 0) {
                SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state) {
            int divider = commit_changes_header_hit_divider(state, GET_X_LPARAM(l_param));
            if (divider >= 0) {
                state->resize_column = divider;
                state->resize_origin_x = GET_X_LPARAM(l_param);
                state->resize_origin_width = state->columns[divider].width;
                state->resize_pending_width = state->resize_origin_width;
                state->mouse_captured = TRUE;
                SetCapture(hwnd);
                return 0;
            }
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->mouse_captured && state->resize_column >= 0) {
            int new_width = state->resize_origin_width + (GET_X_LPARAM(l_param) - state->resize_origin_x);
            if (new_width < 60) {
                new_width = 60;
            }
            state->resize_pending_width = new_width;
            state->columns[state->resize_column].width = new_width;
            InvalidateRect(hwnd, NULL, TRUE);
            SendMessageW(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(IDC_COMMIT_CHANGES_HEADER, 0), 0);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && state->mouse_captured) {
            if (state->resize_column >= 0) {
                state->columns[state->resize_column].width = state->resize_pending_width;
                InvalidateRect(hwnd, NULL, TRUE);
                SendMessageW(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(IDC_COMMIT_CHANGES_HEADER, 0), 0);
            }
            state->mouse_captured = FALSE;
            state->resize_column = -1;
            ReleaseCapture();
            return 0;
        } else if (state) {
            int clicked_column = commit_changes_header_hit_column(state, GET_X_LPARAM(l_param));
            if (clicked_column >= 0) {
                if (state->sort_column == clicked_column) {
                    state->sort_ascending = !state->sort_ascending;
                } else {
                    state->sort_column = clicked_column;
                    state->sort_ascending = TRUE;
                }
                InvalidateRect(hwnd, NULL, TRUE);
                SendMessageW(GetParent(hwnd), CHV_MSG_COLUMN_CLICKED, (WPARAM)clicked_column, 0);
                return 0;
            }
        }
        break;
    case CHV_MSG_SET_COLUMNS:
        if (state && l_param) {
            ChangesHeaderColumn* columns = (ChangesHeaderColumn*)l_param;
            int i;
            state->column_count = (int)w_param;
            if (state->column_count > CHV_MAX_COLUMNS) {
                state->column_count = CHV_MAX_COLUMNS;
            }
            for (i = 0; i < state->column_count; ++i) {
                state->columns[i] = columns[i];
            }
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    case CHV_MSG_SET_SORT:
        if (state) {
            state->sort_column = LOWORD(w_param);
            state->sort_ascending = HIWORD(w_param) ? TRUE : FALSE;
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    case CHV_MSG_GET_HEIGHT:
        return commit_changes_header_height();
    case CHV_MSG_GET_COLUMN_WIDTH:
        if (state && (int)w_param >= 0 && (int)w_param < state->column_count) {
            return state->columns[(int)w_param].width;
        }
        return 0;
    case CHV_MSG_SET_HOFFSET:
        if (state) {
            int offset = (int)w_param;
            if (offset < 0) {
                offset = 0;
            }
            if (state->horizontal_offset != offset) {
                state->horizontal_offset = offset;
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        return 0;
    case CHV_MSG_GET_TOTAL_WIDTH:
        if (state) {
            int total = 0;
            int idx;
            for (idx = 0; idx < state->column_count; ++idx) {
                total += state->columns[idx].width;
            }
            return total;
        }
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        commit_changes_header_paint(hwnd, state, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        free(state);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, w_param, l_param);
}

#define COMMIT_CHANGES_DEFAULT_ROW_HEIGHT 30

