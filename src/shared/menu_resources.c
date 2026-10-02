static HBITMAP create_app_menu_bitmap_from_icon(const wchar_t* icon_relative_path) {
    wchar_t icon_path[MAX_PATH];
    int size;
    HICON icon;
    HDC screen_dc;
    HDC memory_dc;
    BITMAPINFO bitmap_info;
    void* bits = NULL;
    HBITMAP bitmap;
    HBITMAP old_bitmap;

    if (!build_app_sibling_path(icon_relative_path, icon_path, ARRAYSIZE(icon_path))) {
        return NULL;
    }
    size = GetSystemMetrics(SM_CXMENUCHECK);
    if (size <= 0) {
        size = 16;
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

static HBITMAP get_app_menu_bitmap(HBITMAP* cache, const wchar_t* icon_relative_path) {
    if (!cache) {
        return NULL;
    }
    if (!*cache) {
        *cache = create_app_menu_bitmap_from_icon(icon_relative_path);
    }
    return *cache;
}

static void append_icon_menu_item(HMENU menu, UINT id, const wchar_t* text, UINT flags, HBITMAP bitmap) {
    MENUITEMINFOW item;
    if (!menu) {
        return;
    }
    ZeroMemory(&item, sizeof(item));
    item.cbSize = sizeof(item);
    item.fMask = MIIM_ID | MIIM_STRING | MIIM_FTYPE | MIIM_STATE;
    item.fType = MFT_STRING;
    item.fState = (flags & MF_GRAYED) ? MFS_GRAYED : MFS_ENABLED;
    item.wID = id;
    item.dwTypeData = (LPWSTR)text;
    InsertMenuItemW(menu, GetMenuItemCount(menu), TRUE, &item);
    if (bitmap) {
        ZeroMemory(&item, sizeof(item));
        item.cbSize = sizeof(item);
        item.fMask = MIIM_BITMAP;
        item.hbmpItem = bitmap;
        SetMenuItemInfoW(menu, id, FALSE, &item);
    }
}

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

