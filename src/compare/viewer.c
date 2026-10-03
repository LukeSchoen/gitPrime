/* gitPrime - gitPrime's own compare / diff viewer.
 *
 * This module replaces the TortoiseGitMerge / TortoiseGitIDiff launches that
 * the compare paths used to shell out to.  It is a read-only, side-by-side
 * diff viewer with gitPrime's own night colour scheme, line numbers, whitespace
 * handling, whitespace visualisation, word wrap, a unified view, difference
 * navigation and a repository file list.
 *
 * It is part of the src/main.c unity build and is included after the commit and
 * log modules so it can reuse their shared helpers (fonts, colours, process
 * runners, temp files, path quoting).
 */

#include <string.h>

#define DIFF_MSG_RELOAD (WM_APP + 400)

#define IDC_DIFF_PREV 1401
#define IDC_DIFF_NEXT 1402
#define IDC_DIFF_RELOAD 1403
#define IDC_DIFF_IGNORE_WS 1404
#define IDC_DIFF_IGNORE_ALL_WS 1405
#define IDC_DIFF_IGNORE_CASE 1406
#define IDC_DIFF_SHOW_WS 1407
#define IDC_DIFF_WORD_WRAP 1408
#define IDC_DIFF_UNIFIED 1409
#define IDC_DIFF_FILELIST 1410
#define IDC_DIFF_STATUS 1411
#define IDC_DIFF_VIEW 1412
#define IDC_DIFF_COPY 1413

#define DIFF_TAB_WIDTH 4
#define DIFF_TOOLBAR_HEIGHT 36
#define DIFF_STATUS_HEIGHT 24
#define DIFF_LIST_MIN_WIDTH 180
#define DIFF_MAX_FILE_BYTES (64u * 1024u * 1024u)
#define DIFF_DP_CELL_LIMIT 4000000
#define DIFF_MAX_RECURSION 200

/* gitPrime's own diff palette.  It stays inside the app's night theme so the
   compare window reads as part of gitPrime, but the change tints are chosen so
   the two sides stay distinguishable at a glance. */
#define DIFF_COLOR_BG RGB(10, 10, 10)
#define DIFF_COLOR_SURFACE RGB(16, 16, 16)
#define DIFF_COLOR_FILLER RGB(22, 22, 22)
#define DIFF_COLOR_DIVIDER RGB(44, 44, 44)
#define DIFF_COLOR_TEXT RGB(198, 198, 198)
#define DIFF_COLOR_MUTED RGB(96, 96, 96)
#define DIFF_COLOR_GUTTER_TEXT RGB(74, 74, 74)
#define DIFF_COLOR_ADD_BG RGB(20, 44, 26)
#define DIFF_COLOR_ADD_TEXT RGB(176, 232, 188)
#define DIFF_COLOR_DEL_BG RGB(52, 24, 24)
#define DIFF_COLOR_DEL_TEXT RGB(240, 178, 178)
#define DIFF_COLOR_CHANGE_BG RGB(52, 44, 18)
#define DIFF_COLOR_CHANGE_TEXT RGB(240, 224, 152)
#define DIFF_COLOR_WS_BG RGB(22, 34, 48)
#define DIFF_COLOR_WS_TEXT RGB(168, 206, 240)
#define DIFF_COLOR_CURRENT RGB(96, 176, 224)
#define DIFF_COLOR_SELECTED RGB(64, 64, 64)
#define DIFF_COLOR_CURSOR RGB(150, 150, 150)

#define DIFF_KIND_SAME 0
#define DIFF_KIND_ADD 1
#define DIFF_KIND_DEL 2
#define DIFF_KIND_CHANGE 3

#define DIFF_MODE_FILES 0
#define DIFF_MODE_REPO 1

typedef struct {
    wchar_t* text;
    int text_len;
    int* line_off;
    int* line_len;
    int line_count;
    BOOL binary;
    BOOL too_large;
    BOOL final_newline;
    unsigned long long byte_size;
} DiffDoc;

typedef struct {
    wchar_t* buf;
    int* off;
    int* len;
    unsigned int* hash;
    int count;
} DiffKeys;

typedef struct {
    int left;
    int right;
    int kind;
} DiffRow;

typedef struct {
    DiffRow* rows;
    int row_count;
    int row_capacity;
    int change_rows;
    BOOL binary;
    int* anchors;
    int* anchor_ends;
    int anchor_count;
    int anchor_capacity;
} DiffResult;

typedef struct {
    BOOL ignore_ws;
    BOOL ignore_all_ws;
    BOOL ignore_case;
} DiffOptions;

typedef struct {
    wchar_t status[8];
    wchar_t old_path[2048];
    wchar_t new_path[2048];
    wchar_t display[2400];
} DiffRepoFile;

typedef struct DiffWindowState DiffWindowState;

struct DiffWindowState {
    HWND hwnd;
    HWND owner;
    HWND view;
    HWND prev_button;
    HWND next_button;
    HWND reload_button;
    HWND copy_button;
    HWND ignore_ws_button;
    HWND ignore_all_ws_button;
    HWND ignore_case_button;
    HWND show_ws_button;
    HWND word_wrap_button;
    HWND unified_button;
    HWND file_list;
    HWND status;
    int mode;
    wchar_t left_file[4096];
    wchar_t right_file[4096];
    wchar_t left_name[256];
    wchar_t right_name[256];
    wchar_t owned_left[4096];
    wchar_t owned_right[4096];
    DiffDoc left_doc;
    DiffDoc right_doc;
    DiffResult diff;
    DiffOptions options;
    BOOL word_wrap;
    BOOL show_ws;
    BOOL unified;
    BOOL binary_notice;
    BOOL splitter_drag;
    int splitter_origin_x;
    int splitter_origin_width;
    int scroll_y;
    int scroll_col;
    int divider_x;
    int list_width;
    int current_anchor;
    int selected_row;
    int line_height;
    int char_width;
    int left_digits;
    int right_digits;
    int* row_top;
    int content_height;
    int content_cols;
    int view_width;
    int view_height;
    int wrap_cols_left;
    int wrap_cols_right;
    int gutter_left;
    int gutter_right;
    wchar_t* expand_left;
    int expand_left_cap;
    wchar_t* expand_right;
    int expand_right_cap;
    HBITMAP back_bitmap;
    int back_width;
    int back_height;
    BOOL cleanup_done;
    wchar_t repo_path[MAX_PATH];
    wchar_t commit_hash[65];
    DiffRepoFile* files;
    int file_count;
    int file_index;
};

typedef struct {
    unsigned int hash;
    int a_index;
    int count_a;
    int count_b;
    int b_index;
    int used;
} DiffHashSlot;

typedef struct {
    int a;
    int b;
} DiffAnchorPair;

static HFONT g_diff_font;
static int g_diff_font_height;
static int g_diff_char_width;

/* ---------------------------------------------------------------------------
 * Document loading
 * ------------------------------------------------------------------------- */

static void diff_doc_free(DiffDoc* doc) {
    if (!doc) {
        return;
    }
    free(doc->text);
    free(doc->line_off);
    free(doc->line_len);
    ZeroMemory(doc, sizeof(*doc));
}

static BOOL diff_split_lines(DiffDoc* doc) {
    int capacity;
    int count;
    int i;
    int* off;
    int* len;

    if (!doc->text || doc->text_len <= 0) {
        doc->line_count = 0;
        return TRUE;
    }

    capacity = 16;
    off = (int*)malloc((size_t)capacity * sizeof(int));
    len = (int*)malloc((size_t)capacity * sizeof(int));
    if (!off || !len) {
        free(off);
        free(len);
        return FALSE;
    }

    doc->final_newline = (doc->text[doc->text_len - 1] == L'\n' || doc->text[doc->text_len - 1] == L'\r');
    count = 0;
    i = 0;
    while (i < doc->text_len) {
        int start = i;
        if (count == capacity) {
            int next_capacity = capacity * 2;
            int* next_off = (int*)realloc(off, (size_t)next_capacity * sizeof(int));
            int* next_len = (int*)realloc(len, (size_t)next_capacity * sizeof(int));
            if (!next_off || !next_len) {
                free(next_off ? next_off : off);
                free(next_len ? next_len : len);
                return FALSE;
            }
            off = next_off;
            len = next_len;
            capacity = next_capacity;
        }
        while (i < doc->text_len && doc->text[i] != L'\n' && doc->text[i] != L'\r') {
            ++i;
        }
        off[count] = start;
        len[count] = i - start;
        ++count;
        if (i < doc->text_len) {
            if (doc->text[i] == L'\r' && i + 1 < doc->text_len && doc->text[i + 1] == L'\n') {
                i += 2;
            } else {
                ++i;
            }
        }
    }

    doc->line_off = off;
    doc->line_len = len;
    doc->line_count = count;
    return TRUE;
}

static wchar_t* diff_decode_bytes(const unsigned char* data, size_t size, int* out_len, BOOL* binary) {
    wchar_t* wide;
    int wide_len;
    int i;
    size_t start;
    size_t limit;

    *binary = FALSE;
    *out_len = 0;

    if (size >= 2 && data[0] == 0xFF && data[1] == 0xFE) {
        wide_len = (int)((size - 2) / 2);
        wide = (wchar_t*)malloc(((size_t)wide_len + 1) * sizeof(wchar_t));
        if (!wide) {
            return NULL;
        }
        for (i = 0; i < wide_len; ++i) {
            wide[i] = (wchar_t)((unsigned int)data[2 + i * 2] | ((unsigned int)data[3 + i * 2] << 8));
        }
        wide[wide_len] = L'\0';
        *out_len = wide_len;
        return wide;
    }

    if (size >= 2 && data[0] == 0xFE && data[1] == 0xFF) {
        wide_len = (int)((size - 2) / 2);
        wide = (wchar_t*)malloc(((size_t)wide_len + 1) * sizeof(wchar_t));
        if (!wide) {
            return NULL;
        }
        for (i = 0; i < wide_len; ++i) {
            wide[i] = (wchar_t)(((unsigned int)data[2 + i * 2] << 8) | (unsigned int)data[3 + i * 2]);
        }
        wide[wide_len] = L'\0';
        *out_len = wide_len;
        return wide;
    }

    start = 0;
    if (size >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) {
        start = 3;
    }

    limit = size < 8192 ? size : 8192;
    for (i = (int)start; (size_t)i < limit; ++i) {
        if (data[i] == 0) {
            *binary = TRUE;
            return NULL;
        }
    }

    if (size <= start) {
        return NULL;
    }

    {
        const char* bytes = (const char*)data + start;
        int byte_count = (int)(size - start);
        wide_len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, byte_count, NULL, 0);
        if (wide_len <= 0) {
            wide_len = MultiByteToWideChar(CP_UTF8, 0, bytes, byte_count, NULL, 0);
        }
        if (wide_len <= 0) {
            wide_len = MultiByteToWideChar(CP_ACP, 0, bytes, byte_count, NULL, 0);
        }
        if (wide_len <= 0) {
            *binary = TRUE;
            return NULL;
        }
        wide = (wchar_t*)malloc(((size_t)wide_len + 1) * sizeof(wchar_t));
        if (!wide) {
            return NULL;
        }
        MultiByteToWideChar(CP_UTF8, 0, bytes, byte_count, wide, wide_len);
        if (wide_len > 0 && wide[0] == 0xFEFF) {
            MoveMemory(wide, wide + 1, (size_t)wide_len * sizeof(wchar_t));
            --wide_len;
        }
        wide[wide_len] = L'\0';
        *out_len = wide_len;
        return wide;
    }
}

static BOOL diff_load_document(const wchar_t* path, DiffDoc* doc) {
    FILE* file;
    long size;
    unsigned char* data;
    size_t read_count;
    wchar_t* wide;
    int wide_len;
    BOOL binary;

    ZeroMemory(doc, sizeof(*doc));

    file = _wfopen(path, L"rb");
    if (!file) {
        /* A missing file compares as empty; that is what added and deleted
           file comparisons need. */
        return TRUE;
    }

    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return FALSE;
    }

    doc->byte_size = (unsigned long long)size;
    if ((unsigned long long)size > DIFF_MAX_FILE_BYTES) {
        doc->too_large = TRUE;
        fclose(file);
        return TRUE;
    }
    if (size == 0) {
        fclose(file);
        return TRUE;
    }

    data = (unsigned char*)malloc((size_t)size);
    if (!data) {
        fclose(file);
        return FALSE;
    }
    read_count = fread(data, 1, (size_t)size, file);
    fclose(file);
    if (read_count != (size_t)size) {
        free(data);
        return FALSE;
    }

    wide = diff_decode_bytes(data, (size_t)size, &wide_len, &binary);
    free(data);
    doc->binary = binary;
    if (binary || !wide) {
        return TRUE;
    }
    doc->text = wide;
    doc->text_len = wide_len;
    return diff_split_lines(doc);
}

/* ---------------------------------------------------------------------------
 * Normalised line keys
 * ------------------------------------------------------------------------- */

static unsigned int diff_hash_text(const wchar_t* text, int len) {
    unsigned int hash = 2166136261u;
    int i;
    for (i = 0; i < len; ++i) {
        hash ^= (unsigned int)text[i];
        hash *= 16777619u;
    }
    return hash;
}

static int diff_normalize_line(const wchar_t* text, int len, const DiffOptions* options, wchar_t* out) {
    int i;
    int n = 0;
    BOOL pending_space = FALSE;

    for (i = 0; i < len; ++i) {
        wchar_t ch = text[i];
        if (ch == L' ' || ch == L'\t' || ch == L'\v' || ch == L'\f') {
            if (options->ignore_all_ws) {
                continue;
            }
            if (options->ignore_ws) {
                pending_space = TRUE;
                continue;
            }
        }
        if (options->ignore_ws && pending_space && n > 0) {
            out[n++] = L' ';
        }
        pending_space = FALSE;
        if (options->ignore_case) {
            ch = (wchar_t)towlower(ch);
        }
        out[n++] = ch;
    }
    return n;
}

static BOOL diff_build_keys(const DiffDoc* doc, const DiffOptions* options, DiffKeys* keys) {
    int capacity;
    int i;
    int pos;

    ZeroMemory(keys, sizeof(*keys));
    if (doc->line_count <= 0) {
        return TRUE;
    }

    capacity = doc->text_len + doc->line_count + 2;
    keys->buf = (wchar_t*)malloc((size_t)capacity * sizeof(wchar_t));
    keys->off = (int*)malloc((size_t)doc->line_count * sizeof(int));
    keys->len = (int*)malloc((size_t)doc->line_count * sizeof(int));
    keys->hash = (unsigned int*)malloc((size_t)doc->line_count * sizeof(unsigned int));
    if (!keys->buf || !keys->off || !keys->len || !keys->hash) {
        free(keys->buf);
        free(keys->off);
        free(keys->len);
        free(keys->hash);
        ZeroMemory(keys, sizeof(*keys));
        return FALSE;
    }

    pos = 0;
    for (i = 0; i < doc->line_count; ++i) {
        keys->off[i] = pos;
        keys->len[i] = diff_normalize_line(doc->text + doc->line_off[i], doc->line_len[i], options, keys->buf + pos);
        pos += keys->len[i];
        keys->hash[i] = diff_hash_text(keys->buf + keys->off[i], keys->len[i]);
    }
    keys->count = doc->line_count;
    return TRUE;
}

static void diff_keys_free(DiffKeys* keys) {
    if (!keys) {
        return;
    }
    free(keys->buf);
    free(keys->off);
    free(keys->len);
    free(keys->hash);
    ZeroMemory(keys, sizeof(*keys));
}

typedef struct {
    const wchar_t* buf;
    const int* off;
    const int* len;
    const unsigned int* hash;
    int count;
} DiffSide;

static BOOL diff_side_eq(const DiffSide* a, int i, const DiffSide* b, int j) {
    int k;
    if (a->hash[i] != b->hash[j] || a->len[i] != b->len[j]) {
        return FALSE;
    }
    for (k = 0; k < a->len[i]; ++k) {
        if (a->buf[a->off[i] + k] != b->buf[b->off[j] + k]) {
            return FALSE;
        }
    }
    return TRUE;
}

/* ---------------------------------------------------------------------------
 * Diff result
 * ------------------------------------------------------------------------- */

static void diff_result_free(DiffResult* result) {
    if (!result) {
        return;
    }
    free(result->rows);
    free(result->anchors);
    free(result->anchor_ends);
    ZeroMemory(result, sizeof(*result));
}

static BOOL diff_result_append(DiffResult* result, int left, int right, int kind) {
    if (result->row_count == result->row_capacity) {
        int next_capacity = result->row_capacity ? result->row_capacity * 2 : 512;
        DiffRow* next = (DiffRow*)realloc(result->rows, (size_t)next_capacity * sizeof(DiffRow));
        if (!next) {
            return FALSE;
        }
        result->rows = next;
        result->row_capacity = next_capacity;
    }
    result->rows[result->row_count].left = left;
    result->rows[result->row_count].right = right;
    result->rows[result->row_count].kind = kind;
    ++result->row_count;
    if (kind != DIFF_KIND_SAME) {
        ++result->change_rows;
    }
    return TRUE;
}

/* ---------------------------------------------------------------------------
 * Patience-style anchor finder
 * ------------------------------------------------------------------------- */

static int diff_anchor_pair_compare(const void* left, const void* right) {
    const DiffAnchorPair* a = (const DiffAnchorPair*)left;
    const DiffAnchorPair* b = (const DiffAnchorPair*)right;
    if (a->a != b->a) {
        return a->a < b->a ? -1 : 1;
    }
    return a->b < b->b ? -1 : (a->b > b->b ? 1 : 0);
}

static int diff_find_anchors(
    const DiffSide* a, int a0, int a1,
    const DiffSide* b, int b0, int b1,
    int** out_a, int** out_b) {
    int n_a = a1 - a0;
    int n_b = b1 - b0;
    int size;
    int i;
    int j;
    int slot;
    DiffHashSlot* table;
    DiffAnchorPair* candidates;
    int candidate_count;
    int* tails;
    int* parents;
    int* result_a;
    int* result_b;
    int lis_len;
    int count;

    *out_a = NULL;
    *out_b = NULL;
    if (n_a <= 0 || n_b <= 0) {
        return 0;
    }

    size = 16;
    while (size < (n_a + n_b) * 2) {
        size <<= 1;
    }

    table = (DiffHashSlot*)calloc((size_t)size, sizeof(DiffHashSlot));
    candidates = (DiffAnchorPair*)malloc((size_t)n_a * sizeof(DiffAnchorPair));
    if (!table || !candidates) {
        free(table);
        free(candidates);
        return 0;
    }

    for (i = a0; i < a1; ++i) {
        unsigned int hash = a->hash[i];
        slot = (int)(hash & (unsigned int)(size - 1));
        while (table[slot].used && !(table[slot].hash == hash && diff_side_eq(a, i, a, table[slot].a_index))) {
            slot = (slot + 1) & (size - 1);
        }
        if (!table[slot].used) {
            table[slot].used = 1;
            table[slot].hash = hash;
            table[slot].a_index = i;
            table[slot].count_a = 1;
            table[slot].b_index = -1;
        } else {
            ++table[slot].count_a;
        }
    }

    for (j = b0; j < b1; ++j) {
        unsigned int hash = b->hash[j];
        slot = (int)(hash & (unsigned int)(size - 1));
        while (table[slot].used && !(table[slot].hash == hash && diff_side_eq(a, table[slot].a_index, b, j))) {
            slot = (slot + 1) & (size - 1);
        }
        if (table[slot].used) {
            ++table[slot].count_b;
            if (table[slot].count_b == 1) {
                table[slot].b_index = j;
            }
        }
    }

    candidate_count = 0;
    for (slot = 0; slot < size; ++slot) {
        if (table[slot].used && table[slot].count_a == 1 && table[slot].count_b == 1) {
            candidates[candidate_count].a = table[slot].a_index;
            candidates[candidate_count].b = table[slot].b_index;
            ++candidate_count;
        }
    }
    free(table);

    if (candidate_count == 0) {
        free(candidates);
        return 0;
    }

    qsort(candidates, (size_t)candidate_count, sizeof(DiffAnchorPair), diff_anchor_pair_compare);

    tails = (int*)malloc((size_t)candidate_count * sizeof(int));
    parents = (int*)malloc((size_t)candidate_count * sizeof(int));
    result_a = (int*)malloc((size_t)candidate_count * sizeof(int));
    result_b = (int*)malloc((size_t)candidate_count * sizeof(int));
    if (!tails || !parents || !result_a || !result_b) {
        free(tails);
        free(parents);
        free(result_a);
        free(result_b);
        free(candidates);
        return 0;
    }

    lis_len = 0;
    for (i = 0; i < candidate_count; ++i) {
        int lo = 0;
        int hi = lis_len;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (candidates[tails[mid]].b < candidates[i].b) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        tails[lo] = i;
        parents[i] = lo > 0 ? tails[lo - 1] : -1;
        if (lo == lis_len) {
            ++lis_len;
        }
    }

    count = lis_len;
    {
        int index = lis_len > 0 ? tails[lis_len - 1] : -1;
        int k = count - 1;
        while (index >= 0 && k >= 0) {
            result_a[k] = candidates[index].a;
            result_b[k] = candidates[index].b;
            index = parents[index];
            --k;
        }
    }

    free(tails);
    free(parents);
    free(candidates);
    *out_a = result_a;
    *out_b = result_b;
    return count;
}

/* ---------------------------------------------------------------------------
 * Recursive diff
 * ------------------------------------------------------------------------- */

static void diff_emit_replace(const DiffSide* a, int a0, int a1, const DiffSide* b, int b0, int b1, DiffResult* result) {
    int i;
    for (i = a0; i < a1; ++i) {
        diff_result_append(result, i, -1, DIFF_KIND_DEL);
    }
    for (i = b0; i < b1; ++i) {
        diff_result_append(result, -1, i, DIFF_KIND_ADD);
    }
}

static void diff_align_dp(
    const DiffSide* a, int a0, int a1,
    const DiffSide* b, int b0, int b1,
    DiffResult* result) {
    int n = a1 - a0;
    int m = b1 - b0;
    int i;
    int j;
    int* dp;

    if (n <= 0) {
        for (j = b0; j < b1; ++j) {
            diff_result_append(result, -1, j, DIFF_KIND_ADD);
        }
        return;
    }
    if (m <= 0) {
        for (i = a0; i < a1; ++i) {
            diff_result_append(result, i, -1, DIFF_KIND_DEL);
        }
        return;
    }
    if ((double)n * (double)m > (double)DIFF_DP_CELL_LIMIT) {
        diff_emit_replace(a, a0, a1, b, b0, b1, result);
        return;
    }

    dp = (int*)malloc(((size_t)n + 1) * ((size_t)m + 1) * sizeof(int));
    if (!dp) {
        diff_emit_replace(a, a0, a1, b, b0, b1, result);
        return;
    }

    for (i = n; i >= 0; --i) {
        for (j = m; j >= 0; --j) {
            if (i == n || j == m) {
                dp[i * (m + 1) + j] = 0;
            } else if (diff_side_eq(a, a0 + i, b, b0 + j)) {
                dp[i * (m + 1) + j] = 1 + dp[(i + 1) * (m + 1) + (j + 1)];
            } else {
                int down = dp[(i + 1) * (m + 1) + j];
                int right = dp[i * (m + 1) + (j + 1)];
                dp[i * (m + 1) + j] = down >= right ? down : right;
            }
        }
    }

    i = 0;
    j = 0;
    while (i < n && j < m) {
        if (diff_side_eq(a, a0 + i, b, b0 + j)) {
            diff_result_append(result, a0 + i, b0 + j, DIFF_KIND_SAME);
            ++i;
            ++j;
        } else if (dp[(i + 1) * (m + 1) + j] >= dp[i * (m + 1) + (j + 1)]) {
            diff_result_append(result, a0 + i, -1, DIFF_KIND_DEL);
            ++i;
        } else {
            diff_result_append(result, -1, b0 + j, DIFF_KIND_ADD);
            ++j;
        }
    }
    while (i < n) {
        diff_result_append(result, a0 + i, -1, DIFF_KIND_DEL);
        ++i;
    }
    while (j < m) {
        diff_result_append(result, -1, b0 + j, DIFF_KIND_ADD);
        ++j;
    }

    free(dp);
}

static void diff_rec(
    const DiffSide* a, int a0, int a1,
    const DiffSide* b, int b0, int b1,
    DiffResult* result, int depth) {
    int sa1;
    int sb1;
    int i;
    int j;
    int* anchor_a;
    int* anchor_b;
    int anchor_count;

    while (a0 < a1 && b0 < b1 && diff_side_eq(a, a0, b, b0)) {
        diff_result_append(result, a0, b0, DIFF_KIND_SAME);
        ++a0;
        ++b0;
    }

    sa1 = a1;
    sb1 = b1;
    while (sa1 > a0 && sb1 > b0 && diff_side_eq(a, sa1 - 1, b, sb1 - 1)) {
        --sa1;
        --sb1;
    }

    if (a0 == sa1) {
        for (j = b0; j < sb1; ++j) {
            diff_result_append(result, -1, j, DIFF_KIND_ADD);
        }
    } else if (b0 == sb1) {
        for (i = a0; i < sa1; ++i) {
            diff_result_append(result, i, -1, DIFF_KIND_DEL);
        }
    } else if (depth >= DIFF_MAX_RECURSION) {
        diff_emit_replace(a, a0, sa1, b, b0, sb1, result);
    } else {
        anchor_a = NULL;
        anchor_b = NULL;
        anchor_count = diff_find_anchors(a, a0, sa1, b, b0, sb1, &anchor_a, &anchor_b);
        if (anchor_count > 0) {
            int prev_a = a0;
            int prev_b = b0;
            int k;
            for (k = 0; k < anchor_count; ++k) {
                diff_rec(a, prev_a, anchor_a[k], b, prev_b, anchor_b[k], result, depth + 1);
                diff_result_append(result, anchor_a[k], anchor_b[k], DIFF_KIND_SAME);
                prev_a = anchor_a[k] + 1;
                prev_b = anchor_b[k] + 1;
            }
            diff_rec(a, prev_a, sa1, b, prev_b, sb1, result, depth + 1);
            free(anchor_a);
            free(anchor_b);
        } else {
            diff_align_dp(a, a0, sa1, b, b0, sb1, result);
        }
    }

    for (i = sa1, j = sb1; i < a1 && j < b1; ++i, ++j) {
        diff_result_append(result, i, j, DIFF_KIND_SAME);
    }
}

/* A removed run followed by an added run is one changed block on screen, so
   pair those lines up instead of leaving them as separate delete/add rows. */
static void diff_pair_change_runs(DiffResult* result) {
    int i = 0;

    while (i < result->row_count) {
        int start;
        int end;
        int del_count;
        int add_count;
        int* del_left;
        int* add_right;
        int d;
        int a;
        int pair;
        int k;

        if (result->rows[i].kind == DIFF_KIND_SAME) {
            ++i;
            continue;
        }

        start = i;
        while (i < result->row_count && result->rows[i].kind != DIFF_KIND_SAME) {
            ++i;
        }
        end = i;

        del_count = 0;
        add_count = 0;
        for (k = start; k < end; ++k) {
            if (result->rows[k].kind == DIFF_KIND_DEL) {
                ++del_count;
            } else if (result->rows[k].kind == DIFF_KIND_ADD) {
                ++add_count;
            }
        }
        if (del_count == 0 || add_count == 0) {
            continue;
        }

        del_left = (int*)malloc((size_t)del_count * sizeof(int));
        add_right = (int*)malloc((size_t)add_count * sizeof(int));
        if (!del_left || !add_right) {
            free(del_left);
            free(add_right);
            continue;
        }
        d = 0;
        a = 0;
        for (k = start; k < end; ++k) {
            if (result->rows[k].kind == DIFF_KIND_DEL) {
                del_left[d++] = result->rows[k].left;
            } else if (result->rows[k].kind == DIFF_KIND_ADD) {
                add_right[a++] = result->rows[k].right;
            }
        }

        pair = del_count < add_count ? del_count : add_count;
        k = start;
        for (d = 0; d < pair; ++d) {
            result->rows[k].left = del_left[d];
            result->rows[k].right = add_right[d];
            result->rows[k].kind = DIFF_KIND_CHANGE;
            ++k;
        }
        for (d = pair; d < del_count; ++d) {
            result->rows[k].left = del_left[d];
            result->rows[k].right = -1;
            result->rows[k].kind = DIFF_KIND_DEL;
            ++k;
        }
        for (a = pair; a < add_count; ++a) {
            result->rows[k].left = -1;
            result->rows[k].right = add_right[a];
            result->rows[k].kind = DIFF_KIND_ADD;
            ++k;
        }

        free(del_left);
        free(add_right);
    }
}

static BOOL diff_build_anchors(DiffResult* result) {
    int capacity = result->row_count / 2 + 2;
    int count = 0;
    int i = 0;

    result->anchors = (int*)malloc((size_t)capacity * sizeof(int));
    result->anchor_ends = (int*)malloc((size_t)capacity * sizeof(int));
    if (!result->anchors || !result->anchor_ends) {
        free(result->anchors);
        free(result->anchor_ends);
        result->anchors = NULL;
        result->anchor_ends = NULL;
        return FALSE;
    }
    result->anchor_capacity = capacity;

    while (i < result->row_count) {
        int start;
        if (result->rows[i].kind == DIFF_KIND_SAME) {
            ++i;
            continue;
        }
        start = i;
        while (i < result->row_count && result->rows[i].kind != DIFF_KIND_SAME) {
            ++i;
        }
        if (count == result->anchor_capacity) {
            int next_capacity = result->anchor_capacity * 2;
            int* next_starts = (int*)realloc(result->anchors, (size_t)next_capacity * sizeof(int));
            int* next_ends = (int*)realloc(result->anchor_ends, (size_t)next_capacity * sizeof(int));
            if (!next_starts || !next_ends) {
                free(next_starts ? next_starts : result->anchors);
                free(next_ends ? next_ends : result->anchor_ends);
                result->anchors = NULL;
                result->anchor_ends = NULL;
                result->anchor_count = 0;
                result->anchor_capacity = 0;
                return FALSE;
            }
            result->anchors = next_starts;
            result->anchor_ends = next_ends;
            result->anchor_capacity = next_capacity;
        }
        result->anchors[count] = start;
        result->anchor_ends[count] = i;
        ++count;
    }

    result->anchor_count = count;
    return TRUE;
}

static BOOL diff_compute(const DiffDoc* left, const DiffDoc* right, const DiffOptions* options, DiffResult* result) {
    DiffKeys left_keys;
    DiffKeys right_keys;
    DiffSide left_side;
    DiffSide right_side;

    ZeroMemory(result, sizeof(*result));
    ZeroMemory(&left_keys, sizeof(left_keys));
    ZeroMemory(&right_keys, sizeof(right_keys));

    if (left->binary || right->binary || left->too_large || right->too_large) {
        result->binary = TRUE;
        return TRUE;
    }

    if (!diff_build_keys(left, options, &left_keys) || !diff_build_keys(right, options, &right_keys)) {
        diff_keys_free(&left_keys);
        diff_keys_free(&right_keys);
        return FALSE;
    }

    left_side.buf = left_keys.buf;
    left_side.off = left_keys.off;
    left_side.len = left_keys.len;
    left_side.hash = left_keys.hash;
    left_side.count = left_keys.count;
    right_side.buf = right_keys.buf;
    right_side.off = right_keys.off;
    right_side.len = right_keys.len;
    right_side.hash = right_keys.hash;
    right_side.count = right_keys.count;

    diff_rec(&left_side, 0, left_side.count, &right_side, 0, right_side.count, result, 0);
    diff_pair_change_runs(result);
    diff_build_anchors(result);

    diff_keys_free(&left_keys);
    diff_keys_free(&right_keys);
    return TRUE;
}

/* ---------------------------------------------------------------------------
 * Text expansion, wrapping and layout
 * ------------------------------------------------------------------------- */

static void diff_ensure_fonts(void) {
    HDC dc;
    TEXTMETRICW metrics;
    LOGFONTW log_font;

    if (g_diff_font) {
        return;
    }

    ZeroMemory(&log_font, sizeof(log_font));
    log_font.lfHeight = -12;
    log_font.lfWeight = FW_NORMAL;
    log_font.lfCharSet = DEFAULT_CHARSET;
    log_font.lfOutPrecision = OUT_DEFAULT_PRECIS;
    log_font.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    log_font.lfQuality = CLEARTYPE_QUALITY;
    log_font.lfPitchAndFamily = FIXED_PITCH | FF_MODERN;
    StringCchCopyW(log_font.lfFaceName, ARRAYSIZE(log_font.lfFaceName), L"Consolas");
    g_diff_font = CreateFontIndirectW(&log_font);
    if (!g_diff_font) {
        g_diff_font = (HFONT)GetStockObject(ANSI_FIXED_FONT);
    }

    dc = GetDC(NULL);
    if (dc) {
        HGDIOBJ old_font = SelectObject(dc, g_diff_font);
        ZeroMemory(&metrics, sizeof(metrics));
        if (GetTextMetricsW(dc, &metrics)) {
            g_diff_font_height = metrics.tmHeight + 2;
            g_diff_char_width = metrics.tmAveCharWidth > 0 ? metrics.tmAveCharWidth : 7;
        }
        SelectObject(dc, old_font);
        ReleaseDC(NULL, dc);
    }
    if (g_diff_font_height <= 0) {
        g_diff_font_height = 16;
    }
    if (g_diff_char_width <= 0) {
        g_diff_char_width = 7;
    }
}

static int diff_expand_columns(const wchar_t* text, int len) {
    int col = 0;
    int i;
    for (i = 0; i < len; ++i) {
        wchar_t ch = text[i];
        if (ch == L'\t') {
            col += DIFF_TAB_WIDTH - (col % DIFF_TAB_WIDTH);
        } else {
            ++col;
        }
    }
    return col;
}

static wchar_t* diff_grow_expand(wchar_t** buffer, int* capacity, int needed) {
    if (*capacity < needed) {
        int next = *capacity ? *capacity : 256;
        wchar_t* grown;
        while (next < needed) {
            next *= 2;
        }
        grown = (wchar_t*)realloc(*buffer, (size_t)next * sizeof(wchar_t));
        if (!grown) {
            return NULL;
        }
        *buffer = grown;
        *capacity = next;
    }
    return *buffer;
}

static int diff_expand_line(const wchar_t* text, int len, BOOL show_ws, wchar_t* out) {
    int i;
    int col = 0;
    for (i = 0; i < len; ++i) {
        wchar_t ch = text[i];
        if (ch == L'\t') {
            int width = DIFF_TAB_WIDTH - (col % DIFF_TAB_WIDTH);
            int k;
            out[col++] = show_ws ? (wchar_t)L'\x2192' : L' ';
            for (k = 1; k < width; ++k) {
                out[col++] = show_ws ? (wchar_t)L'\x00B7' : L' ';
            }
        } else if (show_ws && ch == L' ') {
            out[col++] = (wchar_t)L'\x00B7';
        } else {
            out[col++] = ch;
        }
    }
    return col;
}

static int diff_wrap_next(const wchar_t* text, int len, int start, int width) {
    int limit;
    int k;
    int br;

    if (width <= 0 || len - start <= width) {
        return len;
    }
    limit = start + width;
    br = limit;
    for (k = start; k < limit; ++k) {
        if (text[k] == L' ' || text[k] == (wchar_t)L'\x00B7') {
            br = k + 1;
        }
    }
    if (br <= start) {
        br = limit;
    }
    return br;
}

static int diff_wrap_count(const wchar_t* text, int len, int width) {
    int start = 0;
    int lines = 0;
    if (len <= 0) {
        return 1;
    }
    while (start < len) {
        start = diff_wrap_next(text, len, start, width);
        ++lines;
    }
    return lines > 0 ? lines : 1;
}

static int diff_row_display_lines(DiffWindowState* state, int row_index) {
    const DiffRow* row = &state->diff.rows[row_index];
    int left_lines = 1;
    int right_lines = 1;

    if (state->unified) {
        return row->kind == DIFF_KIND_CHANGE ? 2 : 1;
    }
    if (!state->word_wrap) {
        return 1;
    }

    if (row->left >= 0) {
        int len = state->left_doc.line_len[row->left];
        int cols = diff_expand_columns(state->left_doc.text + state->left_doc.line_off[row->left], len);
        wchar_t* buffer = diff_grow_expand(&state->expand_left, &state->expand_left_cap, cols + 1);
        int expanded;
        if (buffer) {
            expanded = diff_expand_line(state->left_doc.text + state->left_doc.line_off[row->left], len, state->show_ws, buffer);
            left_lines = diff_wrap_count(buffer, expanded, state->wrap_cols_left);
        }
    }
    if (row->right >= 0) {
        int len = state->right_doc.line_len[row->right];
        int cols = diff_expand_columns(state->right_doc.text + state->right_doc.line_off[row->right], len);
        wchar_t* buffer = diff_grow_expand(&state->expand_right, &state->expand_right_cap, cols + 1);
        int expanded;
        if (buffer) {
            expanded = diff_expand_line(state->right_doc.text + state->right_doc.line_off[row->right], len, state->show_ws, buffer);
            right_lines = diff_wrap_count(buffer, expanded, state->wrap_cols_right);
        }
    }
    return left_lines > right_lines ? left_lines : right_lines;
}

static void diff_recompute_layout(DiffWindowState* state) {
    int i;
    int content_cols = 0;
    int digits;
    int pane_left;
    int pane_right;

    diff_ensure_fonts();
    state->line_height = g_diff_font_height > 0 ? g_diff_font_height : 16;
    state->char_width = g_diff_char_width > 0 ? g_diff_char_width : 7;

    state->left_digits = 1;
    digits = state->left_doc.line_count > 0 ? state->left_doc.line_count : 1;
    while (digits >= 10) {
        digits /= 10;
        ++state->left_digits;
    }
    state->right_digits = 1;
    digits = state->right_doc.line_count > 0 ? state->right_doc.line_count : 1;
    while (digits >= 10) {
        digits /= 10;
        ++state->right_digits;
    }

    state->gutter_left = (state->left_digits + 1) * state->char_width + 8;
    state->gutter_right = (state->right_digits + 1) * state->char_width + 8;

    pane_left = state->divider_x;
    pane_right = state->view_width - state->divider_x - 1;
    if (pane_left < 80) {
        pane_left = 80;
    }
    if (pane_right < 80) {
        pane_right = 80;
    }
    state->wrap_cols_left = (pane_left - state->gutter_left - 10) / state->char_width;
    state->wrap_cols_right = (pane_right - state->gutter_right - 10) / state->char_width;
    if (state->wrap_cols_left < 8) {
        state->wrap_cols_left = 8;
    }
    if (state->wrap_cols_right < 8) {
        state->wrap_cols_right = 8;
    }

    free(state->row_top);
    state->row_top = NULL;
    state->content_height = 0;
    state->content_cols = 0;

    if (state->diff.row_count <= 0) {
        state->row_top = (int*)malloc(sizeof(int));
        if (state->row_top) {
            state->row_top[0] = 0;
        }
        return;
    }

    state->row_top = (int*)malloc(((size_t)state->diff.row_count + 1) * sizeof(int));
    if (!state->row_top) {
        return;
    }
    state->row_top[0] = 0;
    for (i = 0; i < state->diff.row_count; ++i) {
        int lines = diff_row_display_lines(state, i);
        state->row_top[i + 1] = state->row_top[i] + lines * state->line_height;
        if (!state->word_wrap && !state->unified) {
            int left_cols = 0;
            int right_cols = 0;
            if (state->diff.rows[i].left >= 0) {
                int index = state->diff.rows[i].left;
                left_cols = diff_expand_columns(state->left_doc.text + state->left_doc.line_off[index], state->left_doc.line_len[index]);
            }
            if (state->diff.rows[i].right >= 0) {
                int index = state->diff.rows[i].right;
                right_cols = diff_expand_columns(state->right_doc.text + state->right_doc.line_off[index], state->right_doc.line_len[index]);
            }
            if (left_cols > content_cols) {
                content_cols = left_cols;
            }
            if (right_cols > content_cols) {
                content_cols = right_cols;
            }
        } else if (state->unified) {
            int index = state->diff.rows[i].left >= 0 ? state->diff.rows[i].left : state->diff.rows[i].right;
            int cols = 0;
            if (index >= 0) {
                const DiffDoc* doc = state->diff.rows[i].left >= 0 ? &state->left_doc : &state->right_doc;
                cols = diff_expand_columns(doc->text + doc->line_off[index], doc->line_len[index]) + 2;
            }
            if (cols > content_cols) {
                content_cols = cols;
            }
        }
    }
    state->content_height = state->row_top[state->diff.row_count];
    state->content_cols = content_cols;
    if (state->unified) {
        state->content_cols += 2;
    }
}

/* ---------------------------------------------------------------------------
 * View painting
 * ------------------------------------------------------------------------- */

static void diff_fill_rect(HDC dc, const RECT* rect, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    if (brush) {
        FillRect(dc, rect, brush);
        DeleteObject(brush);
    }
}

static void diff_draw_chrome(HDC dc, const RECT* rect, COLORREF color) {
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ old_pen = NULL;
    HGDIOBJ old_brush = NULL;
    if (pen) {
        old_pen = SelectObject(dc, pen);
        old_brush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, rect->left, rect->top, rect->right, rect->bottom);
        if (old_brush) {
            SelectObject(dc, old_brush);
        }
        if (old_pen) {
            SelectObject(dc, old_pen);
        }
        DeleteObject(pen);
    }
}

static COLORREF diff_row_background(int kind, BOOL has_line) {
    if (!has_line) {
        return DIFF_COLOR_FILLER;
    }
    if (kind == DIFF_KIND_ADD) {
        return DIFF_COLOR_ADD_BG;
    }
    if (kind == DIFF_KIND_DEL) {
        return DIFF_COLOR_DEL_BG;
    }
    if (kind == DIFF_KIND_CHANGE) {
        return DIFF_COLOR_CHANGE_BG;
    }
    return DIFF_COLOR_BG;
}

static COLORREF diff_row_text_color(int kind, BOOL has_line) {
    if (!has_line) {
        return DIFF_COLOR_FILLER;
    }
    if (kind == DIFF_KIND_ADD) {
        return DIFF_COLOR_ADD_TEXT;
    }
    if (kind == DIFF_KIND_DEL) {
        return DIFF_COLOR_DEL_TEXT;
    }
    if (kind == DIFF_KIND_CHANGE) {
        return DIFF_COLOR_CHANGE_TEXT;
    }
    return DIFF_COLOR_TEXT;
}

static void diff_draw_line_number(HDC dc, int number, int x, int right_edge, int y, COLORREF color) {
    wchar_t text[32];
    SIZE size;
    int length;

    if (number <= 0) {
        return;
    }
    StringCchPrintfW(text, ARRAYSIZE(text), L"%d", number);
    length = (int)wcslen(text);
    GetTextExtentPoint32W(dc, text, length, &size);
    SetTextColor(dc, color);
    TextOutW(dc, right_edge - 4 - size.cx, y, text, length);
}

static void diff_paint_side(
    DiffWindowState* state, HDC dc, int pane_left, int pane_right,
    int row_index, int row_y, int row_height, int display_line, BOOL is_left) {
    const DiffRow* row = &state->diff.rows[row_index];
    int index = is_left ? row->left : row->right;
    const DiffDoc* doc = is_left ? &state->left_doc : &state->right_doc;
    int gutter = is_left ? state->gutter_left : state->gutter_right;
    int wrap_cols = is_left ? state->wrap_cols_left : state->wrap_cols_right;
    COLORREF background = diff_row_background(row->kind, index >= 0);
    COLORREF text_color = diff_row_text_color(row->kind, index >= 0);
    wchar_t* expanded;
    int expanded_len;
    int text_x;
    RECT cell;
    RECT gutter_rect;

    cell.left = pane_left;
    cell.top = row_y;
    cell.right = pane_right;
    cell.bottom = row_y + row_height;
    diff_fill_rect(dc, &cell, background);

    gutter_rect.left = pane_left;
    gutter_rect.top = row_y;
    gutter_rect.right = pane_left + gutter;
    gutter_rect.bottom = row_y + row_height;
    diff_fill_rect(dc, &gutter_rect, DIFF_COLOR_SURFACE);
    if (index >= 0) {
        diff_draw_line_number(dc, index + 1, pane_left + 2, pane_left + gutter - 2, row_y + 1, DIFF_COLOR_GUTTER_TEXT);
    }

    text_x = pane_left + gutter + 4;
    if (index < 0) {
        return;
    }

    {
        int len = doc->line_len[index];
        int cols = diff_expand_columns(doc->text + doc->line_off[index], len);
        expanded = diff_grow_expand(
            is_left ? &state->expand_left : &state->expand_right,
            is_left ? &state->expand_left_cap : &state->expand_right_cap,
            cols + 2);
        if (!expanded) {
            return;
        }
        expanded_len = diff_expand_line(doc->text + doc->line_off[index], len, state->show_ws, expanded);
    }

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, text_color);
    {
        int y = row_y + (state->word_wrap || state->unified ? 0 : 1) + display_line * state->line_height;
        if (state->word_wrap && !state->unified) {
            int start = 0;
            while (start < expanded_len) {
                int end = diff_wrap_next(expanded, expanded_len, start, wrap_cols);
                TextOutW(dc, text_x, y, expanded + start, end - start);
                start = end;
                y += state->line_height;
            }
        } else {
            int offset_cols = state->word_wrap ? 0 : state->scroll_col;
            TextOutW(dc, text_x - offset_cols * state->char_width, y, expanded, expanded_len);
        }
    }
}

static void diff_paint_view(DiffWindowState* state, HDC dc, const RECT* client) {
    int first_row;
    int last_row;
    int i;
    int y;
    HGDIOBJ old_font;

    diff_fill_rect(dc, client, DIFF_COLOR_BG);

    if (state->binary_notice) {
        wchar_t message[1024];
        RECT text_rect = *client;
        const wchar_t* reason = L"Files are binary or too large to diff as text.";
        if (state->left_doc.too_large || state->right_doc.too_large) {
            reason = L"One or both files are larger than 64 MB and are not diffed.";
        }
        StringCchPrintfW(
            message,
            ARRAYSIZE(message),
            L"%s\r\n\r\nLeft:  %s  (%llu bytes)\r\nRight: %s  (%llu bytes)",
            reason,
            state->left_name,
            state->left_doc.byte_size,
            state->right_name,
            state->right_doc.byte_size);
        old_font = SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, DIFF_COLOR_TEXT);
        DrawTextW(dc, message, -1, &text_rect, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old_font);
        return;
    }

    if (!state->row_top || state->diff.row_count <= 0 || state->line_height <= 0) {
        RECT text_rect = *client;
        old_font = SelectObject(dc, g_ui_font ? g_ui_font : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, DIFF_COLOR_MUTED);
        DrawTextW(dc, L"No differences.", -1, &text_rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, old_font);
        return;
    }

    old_font = SelectObject(dc, g_diff_font);

    first_row = 0;
    {
        int lo = 0;
        int hi = state->diff.row_count;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (state->row_top[mid + 1] <= state->scroll_y) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        first_row = lo;
    }
    last_row = first_row;
    while (last_row < state->diff.row_count && state->row_top[last_row] < state->scroll_y + client->bottom) {
        ++last_row;
    }
    if (last_row < state->diff.row_count) {
        ++last_row;
    }

    for (i = first_row; i < last_row; ++i) {
        const DiffRow* row = &state->diff.rows[i];
        int row_y = state->row_top[i] - state->scroll_y;
        int row_height = state->row_top[i + 1] - state->row_top[i];
        BOOL is_current = FALSE;
        if (state->current_anchor >= 0 && state->current_anchor < state->diff.anchor_count) {
            is_current = i >= state->diff.anchors[state->current_anchor] && i < state->diff.anchor_ends[state->current_anchor];
        }

        if (state->unified) {
            int line = 0;
            int line_count = row->kind == DIFF_KIND_CHANGE ? 2 : 1;
            for (line = 0; line < line_count; ++line) {
                int sub_y = row_y + line * state->line_height;
                RECT sub;
                BOOL use_left = (line == 0) || row->right < 0;
                int sub_index = use_left ? row->left : row->right;
                const DiffDoc* doc = use_left ? &state->left_doc : &state->right_doc;
                const wchar_t* prefix = row->kind == DIFF_KIND_CHANGE ? (use_left ? L"- " : L"+ ") : NULL;
                COLORREF bg = row->kind == DIFF_KIND_CHANGE ? (use_left ? DIFF_COLOR_DEL_BG : DIFF_COLOR_ADD_BG) : diff_row_background(row->kind, TRUE);
                COLORREF fg = row->kind == DIFF_KIND_CHANGE ? (use_left ? DIFF_COLOR_DEL_TEXT : DIFF_COLOR_ADD_TEXT) : diff_row_text_color(row->kind, TRUE);
                sub.left = 0;
                sub.top = sub_y;
                sub.right = client->right;
                sub.bottom = sub_y + state->line_height;
                diff_fill_rect(dc, &sub, bg);
                if (prefix) {
                    SetTextColor(dc, fg);
                    TextOutW(dc, 4, sub_y + 1, prefix, 2);
                }
                if (sub_index >= 0) {
                    int len = doc->line_len[sub_index];
                    int cols = diff_expand_columns(doc->text + doc->line_off[sub_index], len);
                    wchar_t* buffer = diff_grow_expand(&state->expand_left, &state->expand_left_cap, cols + 2);
                    int expanded_len;
                    if (buffer) {
                        expanded_len = diff_expand_line(doc->text + doc->line_off[sub_index], len, state->show_ws, buffer);
                        SetBkMode(dc, TRANSPARENT);
                        SetTextColor(dc, fg);
                        TextOutW(dc, 4 + 2 * state->char_width - state->scroll_col * state->char_width, sub_y + 1, buffer, expanded_len);
                    }
                }
            }
        } else {
            diff_paint_side(state, dc, 0, state->divider_x, i, row_y, row_height, 0, TRUE);
            {
                RECT divider;
                divider.left = state->divider_x;
                divider.top = row_y;
                divider.right = state->divider_x + 1;
                divider.bottom = row_y + row_height;
                diff_fill_rect(dc, &divider, DIFF_COLOR_DIVIDER);
            }
            diff_paint_side(state, dc, state->divider_x + 1, client->right, i, row_y, row_height, 0, FALSE);
        }

        if (is_current) {
            RECT marker;
            marker.left = 0;
            marker.top = row_y;
            marker.right = 3;
            marker.bottom = row_y + row_height;
            diff_fill_rect(dc, &marker, DIFF_COLOR_CURRENT);
        }
        if (state->selected_row == i) {
            RECT selection;
            selection.left = 0;
            selection.top = row_y;
            selection.right = client->right;
            selection.bottom = row_y + row_height;
            diff_draw_chrome(dc, &selection, DIFF_COLOR_SELECTED);
        }
    }

    SelectObject(dc, old_font);
}

static void diff_sync_scrollbars(DiffWindowState* state) {
    SCROLLINFO info;

    if (!state->view) {
        return;
    }
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    info.nMin = 0;
    info.nMax = state->content_height > 0 ? state->content_height - 1 : 0;
    info.nPage = state->view_height > 0 ? state->view_height : 1;
    info.nPos = state->scroll_y;
    SetScrollInfo(state->view, SB_VERT, &info, TRUE);

    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    info.nMin = 0;
    if (state->word_wrap || state->unified) {
        info.nMax = 0;
        info.nPage = 1;
        info.nPos = 0;
        state->scroll_col = 0;
    } else {
        int page_cols = (state->view_width - state->gutter_left - state->gutter_right - 20) / (state->char_width > 0 ? state->char_width : 7);
        if (page_cols < 1) {
            page_cols = 1;
        }
        info.nMax = state->content_cols > 0 ? state->content_cols - 1 : 0;
        info.nPage = page_cols;
        info.nPos = state->scroll_col;
    }
    SetScrollInfo(state->view, SB_HORZ, &info, TRUE);
}

static void diff_scroll_to_row(DiffWindowState* state, int row) {
    int top;
    if (!state->row_top || row < 0 || row >= state->diff.row_count) {
        return;
    }
    top = state->row_top[row];
    if (top < state->scroll_y) {
        state->scroll_y = top;
    } else if (top + state->line_height > state->scroll_y + state->view_height) {
        state->scroll_y = top + state->line_height - state->view_height;
    }
    if (state->scroll_y < 0) {
        state->scroll_y = 0;
    }
    if (state->content_height > state->view_height && state->scroll_y > state->content_height - state->view_height) {
        state->scroll_y = state->content_height - state->view_height;
    }
}

static void diff_update_status(DiffWindowState* state) {
    wchar_t text[1024];
    int differences = state->diff.anchor_count;
    wchar_t position[64];

    if (!state->status) {
        return;
    }
    if (differences <= 0) {
        StringCchCopyW(position, ARRAYSIZE(position), L"no differences");
    } else {
        StringCchPrintfW(position, ARRAYSIZE(position), L"difference %d of %d", state->current_anchor + 1, differences);
    }
    StringCchPrintfW(
        text,
        ARRAYSIZE(text),
        L"%s  \x2022  %s    %s%s%s%s",
        state->left_name,
        state->right_name,
        position,
        state->options.ignore_ws ? L"    [whitespace ignored]" : L"",
        state->options.ignore_all_ws ? L"    [all whitespace ignored]" : L"",
        state->options.ignore_case ? L"    [case ignored]" : L"");
    SetWindowTextW(state->status, text);
}

static void diff_view_invalidate(DiffWindowState* state) {
    if (state->view) {
        InvalidateRect(state->view, NULL, FALSE);
    }
}

static void diff_refresh_after_options(DiffWindowState* state) {
    DiffResult result;
    if (!state->hwnd) {
        return;
    }
    if (diff_compute(&state->left_doc, &state->right_doc, &state->options, &result)) {
        diff_result_free(&state->diff);
        state->diff = result;
    }
    state->binary_notice = state->diff.binary;
    state->scroll_y = 0;
    state->scroll_col = 0;
    state->selected_row = -1;
    state->current_anchor = state->diff.anchor_count > 0 ? 0 : -1;
    diff_recompute_layout(state);
    diff_sync_scrollbars(state);
    diff_update_status(state);
    diff_view_invalidate(state);
}

/* ---------------------------------------------------------------------------
 * View window procedure
 * ------------------------------------------------------------------------- */

static LRESULT CALLBACK diff_view_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    DiffWindowState* state = (DiffWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return TRUE;
    case WM_SIZE:
        if (state) {
            state->view_width = LOWORD(l_param);
            state->view_height = HIWORD(l_param);
            diff_recompute_layout(state);
            diff_sync_scrollbars(state);
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        RECT client;
        if (!state) {
            break;
        }
        dc = BeginPaint(hwnd, &ps);
        GetClientRect(hwnd, &client);
        if (client.right <= 0 || client.bottom <= 0) {
            EndPaint(hwnd, &ps);
            return 0;
        }
        if (!state->back_bitmap || state->back_width != client.right || state->back_height != client.bottom) {
            HDC screen = GetDC(hwnd);
            if (state->back_bitmap) {
                DeleteObject(state->back_bitmap);
            }
            state->back_bitmap = CreateCompatibleBitmap(screen, client.right, client.bottom);
            state->back_width = client.right;
            state->back_height = client.bottom;
            ReleaseDC(hwnd, screen);
        }
        if (state->back_bitmap) {
            HDC memory = CreateCompatibleDC(dc);
            HGDIOBJ old_bitmap = SelectObject(memory, state->back_bitmap);
            diff_paint_view(state, memory, &client);
            BitBlt(dc, 0, 0, client.right, client.bottom, memory, 0, 0, SRCCOPY);
            SelectObject(memory, old_bitmap);
            DeleteDC(memory);
        } else {
            diff_paint_view(state, dc, &client);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_VSCROLL:
        if (state) {
            int line = state->line_height > 0 ? state->line_height : 16;
            switch (LOWORD(w_param)) {
            case SB_LINEUP: state->scroll_y -= line; break;
            case SB_LINEDOWN: state->scroll_y += line; break;
            case SB_PAGEUP: state->scroll_y -= state->view_height; break;
            case SB_PAGEDOWN: state->scroll_y += state->view_height; break;
            case SB_TOP: state->scroll_y = 0; break;
            case SB_BOTTOM: state->scroll_y = state->content_height; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION: {
                SCROLLINFO info;
                ZeroMemory(&info, sizeof(info));
                info.cbSize = sizeof(info);
                info.fMask = SIF_TRACKPOS;
                GetScrollInfo(hwnd, SB_VERT, &info);
                state->scroll_y = info.nTrackPos;
                break;
            }
            default: break;
            }
            if (state->scroll_y < 0) {
                state->scroll_y = 0;
            }
            if (state->content_height > state->view_height && state->scroll_y > state->content_height - state->view_height) {
                state->scroll_y = state->content_height - state->view_height;
            }
            diff_sync_scrollbars(state);
            diff_view_invalidate(state);
        }
        return 0;
    case WM_HSCROLL:
        if (state) {
            switch (LOWORD(w_param)) {
            case SB_LINELEFT: state->scroll_col -= 1; break;
            case SB_LINERIGHT: state->scroll_col += 1; break;
            case SB_PAGELEFT: state->scroll_col -= 8; break;
            case SB_PAGERIGHT: state->scroll_col += 8; break;
            case SB_LEFT: state->scroll_col = 0; break;
            case SB_RIGHT: state->scroll_col = state->content_cols; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION: {
                SCROLLINFO info;
                ZeroMemory(&info, sizeof(info));
                info.cbSize = sizeof(info);
                info.fMask = SIF_TRACKPOS;
                GetScrollInfo(hwnd, SB_HORZ, &info);
                state->scroll_col = info.nTrackPos;
                break;
            }
            default: break;
            }
            if (state->scroll_col < 0) {
                state->scroll_col = 0;
            }
            diff_sync_scrollbars(state);
            diff_view_invalidate(state);
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (state) {
            int delta = GET_WHEEL_DELTA_WPARAM(w_param);
            int lines = -delta / WHEEL_DELTA * 3;
            state->scroll_y += lines * (state->line_height > 0 ? state->line_height : 16);
            if (state->scroll_y < 0) {
                state->scroll_y = 0;
            }
            if (state->content_height > state->view_height && state->scroll_y > state->content_height - state->view_height) {
                state->scroll_y = state->content_height - state->view_height;
            }
            diff_sync_scrollbars(state);
            diff_view_invalidate(state);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (state) {
            int y = state->scroll_y + GET_Y_LPARAM(l_param);
            int lo = 0;
            int hi = state->diff.row_count;
            while (lo < hi) {
                int mid = (lo + hi) / 2;
                if (state->row_top[mid + 1] <= y) {
                    lo = mid + 1;
                } else {
                    hi = mid;
                }
            }
            if (lo >= 0 && lo < state->diff.row_count) {
                state->selected_row = lo;
                diff_view_invalidate(state);
            }
            SetFocus(hwnd);
        }
        return 0;
    case WM_KEYDOWN:
        if (state) {
            HWND parent = GetParent(hwnd);
            if (w_param == VK_ESCAPE) {
                if (parent) {
                    PostMessageW(parent, WM_CLOSE, 0, 0);
                }
                return 0;
            }
            if (w_param == VK_F5) {
                if (parent) {
                    PostMessageW(parent, DIFF_MSG_RELOAD, 0, 0);
                }
                return 0;
            }
            if (w_param == VK_NEXT) {
                PostMessageW(hwnd, WM_VSCROLL, MAKEWPARAM(SB_PAGEDOWN, 0), 0);
                return 0;
            }
            if (w_param == VK_PRIOR) {
                PostMessageW(hwnd, WM_VSCROLL, MAKEWPARAM(SB_PAGEUP, 0), 0);
                return 0;
            }
            if (w_param == VK_HOME) {
                PostMessageW(hwnd, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
                return 0;
            }
            if (w_param == VK_END) {
                PostMessageW(hwnd, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
                return 0;
            }
            if (w_param == VK_F7 && parent) {
                SendMessageW(parent, WM_COMMAND, MAKEWPARAM(IDC_DIFF_PREV, BN_CLICKED), (LPARAM)state->prev_button);
                return 0;
            }
            if (w_param == VK_F8 && parent) {
                SendMessageW(parent, WM_COMMAND, MAKEWPARAM(IDC_DIFF_NEXT, BN_CLICKED), (LPARAM)state->next_button);
                return 0;
            }
        }
        break;
    case WM_DESTROY:
        if (state) {
            if (state->back_bitmap) {
                DeleteObject(state->back_bitmap);
                state->back_bitmap = NULL;
            }
        }
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

/* ---------------------------------------------------------------------------
 * Compare window
 * ------------------------------------------------------------------------- */

static void diff_release_owned(DiffWindowState* state) {
    if (state->owned_left[0]) {
        DeleteFileW(state->owned_left);
        state->owned_left[0] = L'\0';
    }
    if (state->owned_right[0]) {
        DeleteFileW(state->owned_right);
        state->owned_right[0] = L'\0';
    }
}

/* Idempotent: it runs from WM_DESTROY and again from the launcher, which is
   what makes the create-failure path safe to clean up twice. */
static void diff_state_cleanup(DiffWindowState* state) {
    if (!state || state->cleanup_done) {
        return;
    }
    state->cleanup_done = TRUE;
    diff_release_owned(state);
    diff_doc_free(&state->left_doc);
    diff_doc_free(&state->right_doc);
    diff_result_free(&state->diff);
    free(state->row_top);
    state->row_top = NULL;
    free(state->expand_left);
    state->expand_left = NULL;
    state->expand_left_cap = 0;
    free(state->expand_right);
    state->expand_right = NULL;
    state->expand_right_cap = 0;
    free(state->files);
    state->files = NULL;
    if (state->back_bitmap) {
        DeleteObject(state->back_bitmap);
        state->back_bitmap = NULL;
    }
}

static BOOL diff_apply_pair(
    DiffWindowState* state,
    const wchar_t* left_path, const wchar_t* left_name,
    const wchar_t* right_path, const wchar_t* right_name) {
    DiffResult result;

    diff_doc_free(&state->left_doc);
    diff_doc_free(&state->right_doc);
    if (!diff_load_document(left_path, &state->left_doc) || !diff_load_document(right_path, &state->right_doc)) {
        return FALSE;
    }
    StringCchCopyW(state->left_file, ARRAYSIZE(state->left_file), left_path ? left_path : L"");
    StringCchCopyW(state->right_file, ARRAYSIZE(state->right_file), right_path ? right_path : L"");
    StringCchCopyW(state->left_name, ARRAYSIZE(state->left_name), left_name && left_name[0] ? left_name : L"Left");
    StringCchCopyW(state->right_name, ARRAYSIZE(state->right_name), right_name && right_name[0] ? right_name : L"Right");

    if (!diff_compute(&state->left_doc, &state->right_doc, &state->options, &result)) {
        return FALSE;
    }
    diff_result_free(&state->diff);
    state->diff = result;
    state->binary_notice = state->diff.binary;
    state->scroll_y = 0;
    state->scroll_col = 0;
    state->selected_row = -1;
    state->current_anchor = state->diff.anchor_count > 0 ? 0 : -1;
    diff_recompute_layout(state);
    diff_sync_scrollbars(state);
    diff_update_status(state);
    return TRUE;
}

static void diff_navigate(DiffWindowState* state, int direction) {
    if (!state || state->diff.anchor_count <= 0) {
        return;
    }
    if (direction > 0) {
        if (state->current_anchor + 1 < state->diff.anchor_count) {
            ++state->current_anchor;
        }
    } else {
        if (state->current_anchor > 0) {
            --state->current_anchor;
        }
    }
    diff_scroll_to_row(state, state->diff.anchors[state->current_anchor]);
    diff_sync_scrollbars(state);
    diff_update_status(state);
    diff_view_invalidate(state);
}

static void diff_lay_out(DiffWindowState* state) {
    RECT client;
    int top;
    int bottom;
    int list_width;
    int x;
    int gap = 6;
    int button_height = 24;
    int toggle_width;
    HWND toggles[6];
    int toggle_count = 0;
    int i;

    if (!state || !state->hwnd) {
        return;
    }
    GetClientRect(state->hwnd, &client);
    top = DIFF_TOOLBAR_HEIGHT + 4;
    bottom = client.bottom - DIFF_STATUS_HEIGHT;
    if (bottom < top) {
        bottom = top;
    }

    x = 8;
    MoveWindow(state->prev_button, x, 6, 74, button_height, TRUE);
    x += 74 + gap;
    MoveWindow(state->next_button, x, 6, 74, button_height, TRUE);
    x += 74 + gap;
    MoveWindow(state->reload_button, x, 6, 74, button_height, TRUE);
    x += 74 + gap;
    MoveWindow(state->copy_button, x, 6, 74, button_height, TRUE);
    x += 74 + gap * 2;

    toggles[0] = state->ignore_ws_button;
    toggles[1] = state->ignore_all_ws_button;
    toggles[2] = state->ignore_case_button;
    toggles[3] = state->show_ws_button;
    toggles[4] = state->word_wrap_button;
    toggles[5] = state->unified_button;
    for (i = 0; i < 6; ++i) {
        if (toggles[i]) {
            ++toggle_count;
        }
    }
    toggle_width = 120;
    for (i = 0; i < 6; ++i) {
        if (!toggles[i]) {
            continue;
        }
        if (x + toggle_width > client.right - 8) {
            toggle_width = 96;
        }
        MoveWindow(toggles[i], x, 6, toggle_width, button_height, TRUE);
        x += toggle_width + gap;
    }
    (void)toggle_count;

    list_width = state->mode == DIFF_MODE_REPO ? state->list_width : 0;
    if (state->mode == DIFF_MODE_REPO && state->file_list) {
        list_width = state->list_width;
        if (list_width < DIFF_LIST_MIN_WIDTH) {
            list_width = DIFF_LIST_MIN_WIDTH;
        }
        MoveWindow(state->file_list, 0, top, list_width, bottom - top, TRUE);
    } else {
        list_width = 0;
    }

    if (state->view) {
        MoveWindow(state->view, list_width, top, client.right - list_width, bottom - top, TRUE);
    }
    if (state->status) {
        MoveWindow(state->status, 8, client.bottom - DIFF_STATUS_HEIGHT + 3, client.right - 16, DIFF_STATUS_HEIGHT - 6, TRUE);
    }
}

static void diff_reload(DiffWindowState* state) {
    if (!state) {
        return;
    }
    if (state->mode == DIFF_MODE_REPO) {
        int index = state->file_index;
        state->file_index = -1;
        if (index >= 0 && index < state->file_count) {
            PostMessageW(state->hwnd, WM_COMMAND, MAKEWPARAM(IDC_DIFF_FILELIST, LBN_SELCHANGE), 0);
        }
        return;
    }
    {
        wchar_t left[4096];
        wchar_t right[4096];
        wchar_t left_name[256];
        wchar_t right_name[256];
        StringCchCopyW(left, ARRAYSIZE(left), state->left_file);
        StringCchCopyW(right, ARRAYSIZE(right), state->right_file);
        StringCchCopyW(left_name, ARRAYSIZE(left_name), state->left_name);
        StringCchCopyW(right_name, ARRAYSIZE(right_name), state->right_name);
        diff_apply_pair(state, left, left_name, right, right_name);
    }
    diff_view_invalidate(state);
}

static void diff_register_view_class(void) {
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = diff_view_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeDiffView";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);
}

static HWND diff_make_toggle(DiffWindowState* state, int id, const wchar_t* text) {
    return CreateWindowExW(
        0,
        L"gitPrimeCommitToggleButton",
        text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        0, 0, 0, 0,
        state->hwnd,
        (HMENU)(INT_PTR)id,
        g_instance,
        NULL);
}

static HWND diff_make_button(DiffWindowState* state, int id, const wchar_t* text) {
    return CreateWindowExW(
        0,
        WC_BUTTONW,
        text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0,
        state->hwnd,
        (HMENU)(INT_PTR)id,
        g_instance,
        NULL);
}

static void diff_set_toggle(HWND button, BOOL checked) {
    if (button) {
        SendMessageW(button, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

static void diff_sync_toggles(DiffWindowState* state) {
    diff_set_toggle(state->ignore_ws_button, state->options.ignore_ws);
    diff_set_toggle(state->ignore_all_ws_button, state->options.ignore_all_ws);
    diff_set_toggle(state->ignore_case_button, state->options.ignore_case);
    diff_set_toggle(state->show_ws_button, state->show_ws);
    diff_set_toggle(state->word_wrap_button, state->word_wrap);
    diff_set_toggle(state->unified_button, state->unified);
}

static BOOL diff_load_repo_file(DiffWindowState* state, int index) {
    DiffRepoFile* file;
    wchar_t worktree[MAX_PATH * 2];
    wchar_t left_path[4096];
    wchar_t right_path[4096];
    wchar_t left_name[256];
    wchar_t right_name[256];
    wchar_t object[4096];
    wchar_t quoted[4200];
    wchar_t args[4600];
    wchar_t temp_path[MAX_PATH];
    wchar_t temp_file[MAX_PATH];
    DWORD attributes;
    DWORD exit_code;
    BOOL have_left;
    BOOL have_right;

    if (!state || index < 0 || index >= state->file_count) {
        return FALSE;
    }
    file = &state->files[index];
    left_path[0] = L'\0';
    right_path[0] = L'\0';
    StringCchPrintfW(left_name, ARRAYSIZE(left_name), L"%.8s (base)", state->commit_hash);
    StringCchCopyW(right_name, ARRAYSIZE(right_name), L"Working Tree");

    diff_release_owned(state);

    have_left = FALSE;
    if (file->status[0] != L'A') {
        if (GetTempPathW(ARRAYSIZE(temp_path), temp_path) != 0 && GetTempFileNameW(temp_path, L"gpl", 0, temp_file) != 0) {
            replace_path_extension(temp_file, ARRAYSIZE(temp_file), L".txt");
            if (FAILED(StringCchPrintfW(object, ARRAYSIZE(object), L"%s:%s", state->commit_hash, file->old_path))
                || !quote_argument(object, quoted, ARRAYSIZE(quoted))
                || FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"show %s", quoted))
                || !run_git_redirect_files(state->repo_path, args, NULL, temp_file, &exit_code)
                || exit_code != 0) {
                if (!write_wide_text_file_utf8(temp_file, L"")) {
                    DeleteFileW(temp_file);
                    return FALSE;
                }
            }
            StringCchCopyW(left_path, ARRAYSIZE(left_path), temp_file);
            StringCchCopyW(state->owned_left, ARRAYSIZE(state->owned_left), temp_file);
            have_left = TRUE;
        }
    }
    if (!have_left) {
        if (GetTempPathW(ARRAYSIZE(temp_path), temp_path) == 0 || GetTempFileNameW(temp_path, L"gpl", 0, temp_file) == 0) {
            return FALSE;
        }
        replace_path_extension(temp_file, ARRAYSIZE(temp_file), L".txt");
        if (!write_wide_text_file_utf8(temp_file, L"")) {
            DeleteFileW(temp_file);
            return FALSE;
        }
        StringCchCopyW(left_path, ARRAYSIZE(left_path), temp_file);
        StringCchCopyW(state->owned_left, ARRAYSIZE(state->owned_left), temp_file);
    }

    have_right = FALSE;
    if (file->status[0] != L'D') {
        StringCchPrintfW(worktree, ARRAYSIZE(worktree), L"%s\\%s", state->repo_path, file->new_path);
        attributes = GetFileAttributesW(worktree);
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            StringCchCopyW(right_path, ARRAYSIZE(right_path), worktree);
            have_right = TRUE;
        }
    }
    if (!have_right) {
        if (GetTempPathW(ARRAYSIZE(temp_path), temp_path) == 0 || GetTempFileNameW(temp_path, L"gpr", 0, temp_file) == 0) {
            return FALSE;
        }
        replace_path_extension(temp_file, ARRAYSIZE(temp_file), L".txt");
        if (!write_wide_text_file_utf8(temp_file, L"")) {
            DeleteFileW(temp_file);
            return FALSE;
        }
        StringCchCopyW(right_path, ARRAYSIZE(right_path), temp_file);
        StringCchCopyW(state->owned_right, ARRAYSIZE(state->owned_right), temp_file);
    }

    state->file_index = index;
    diff_apply_pair(state, left_path, left_name, right_path, right_name);
    return TRUE;
}

static LRESULT CALLBACK diff_window_proc(HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param) {
    DiffWindowState* state = (DiffWindowState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l_param)->lpCreateParams);
        return apply_creation_window_title(hwnd, l_param);
    case WM_CREATE: {
        int i;
        state = (DiffWindowState*)((CREATESTRUCTW*)l_param)->lpCreateParams;
        state->hwnd = hwnd;
        apply_native_dark_mode(hwnd);
        if (!g_commit_background_brush) {
            g_commit_background_brush = CreateSolidBrush(g_commit_background_color);
        }
        register_commit_toggle_button_class();
        diff_register_view_class();
        diff_ensure_fonts();

        state->prev_button = diff_make_button(state, IDC_DIFF_PREV, L"\x25C0 Prev");
        state->next_button = diff_make_button(state, IDC_DIFF_NEXT, L"Next \x25B6");
        state->reload_button = diff_make_button(state, IDC_DIFF_RELOAD, L"Reload");
        state->copy_button = diff_make_button(state, IDC_DIFF_COPY, L"Copy");
        state->ignore_ws_button = diff_make_toggle(state, IDC_DIFF_IGNORE_WS, L"Ignore whitespace");
        state->ignore_all_ws_button = diff_make_toggle(state, IDC_DIFF_IGNORE_ALL_WS, L"Ignore all ws");
        state->ignore_case_button = diff_make_toggle(state, IDC_DIFF_IGNORE_CASE, L"Ignore case");
        state->show_ws_button = diff_make_toggle(state, IDC_DIFF_SHOW_WS, L"Show whitespace");
        state->word_wrap_button = diff_make_toggle(state, IDC_DIFF_WORD_WRAP, L"Word wrap");
        state->unified_button = diff_make_toggle(state, IDC_DIFF_UNIFIED, L"Unified");
        if (state->mode == DIFF_MODE_REPO) {
            state->file_list = CreateWindowExW(
                0,
                L"ListBox",
                L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                0, 0, 0, 0,
                hwnd,
                (HMENU)(INT_PTR)IDC_DIFF_FILELIST,
                g_instance,
                NULL);
            for (i = 0; i < state->file_count; ++i) {
                SendMessageW(state->file_list, LB_ADDSTRING, 0, (LPARAM)state->files[i].display);
            }
        }
        state->status = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)IDC_DIFF_STATUS, g_instance, NULL);
        state->view = CreateWindowExW(
            0,
            L"gitPrimeDiffView",
            L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL,
            0, 0, 0, 0,
            hwnd,
            (HMENU)(INT_PTR)IDC_DIFF_VIEW,
            g_instance,
            state);

        apply_ui_font(hwnd);
        apply_dark_theme_to_control(state->file_list, L"DarkMode_Explorer");
        apply_dark_theme_to_control(state->view, L"DarkMode_Explorer");
        diff_sync_toggles(state);
        diff_lay_out(state);

        if (state->mode == DIFF_MODE_REPO) {
            if (state->file_count > 0) {
                SendMessageW(state->file_list, LB_SETCURSEL, 0, 0);
                diff_load_repo_file(state, 0);
            } else {
                state->binary_notice = FALSE;
                state->diff.row_count = 0;
                diff_recompute_layout(state);
                diff_update_status(state);
            }
        } else {
            diff_apply_pair(state, state->left_file, state->left_name, state->right_file, state->right_name);
        }
        InvalidateRect(state->view, NULL, FALSE);
        return 0;
    }
    case WM_SIZE:
        if (state) {
            diff_lay_out(state);
        }
        return 0;
    case DIFF_MSG_RELOAD:
        if (state) {
            diff_reload(state);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && state->mode == DIFF_MODE_REPO && LOWORD(l_param) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (state->splitter_drag || (pt.x >= state->list_width - 6 && pt.x <= state->list_width + 6)) {
                SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (state && state->mode == DIFF_MODE_REPO && GET_X_LPARAM(l_param) >= state->list_width - 6 && GET_X_LPARAM(l_param) <= state->list_width + 6) {
            SetFocus(hwnd);
            state->splitter_drag = TRUE;
            state->splitter_origin_x = GET_X_LPARAM(l_param);
            state->splitter_origin_width = state->list_width;
            SetCapture(hwnd);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->splitter_drag && GetCapture() == hwnd) {
            int dx = GET_X_LPARAM(l_param) - state->splitter_origin_x;
            RECT client;
            GetClientRect(hwnd, &client);
            state->list_width = state->splitter_origin_width + dx;
            if (state->list_width < DIFF_LIST_MIN_WIDTH) {
                state->list_width = DIFF_LIST_MIN_WIDTH;
            }
            if (state->list_width > client.right - 240) {
                state->list_width = client.right - 240;
            }
            diff_lay_out(state);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && state->splitter_drag) {
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            state->splitter_drag = FALSE;
            return 0;
        }
        break;
    case WM_CANCELMODE:
        if (state && state->splitter_drag) {
            state->splitter_drag = FALSE;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
        }
        break;
    case WM_COMMAND:
        if (!state) {
            break;
        }
        switch (LOWORD(w_param)) {
        case IDC_DIFF_PREV:
            diff_navigate(state, -1);
            return 0;
        case IDC_DIFF_NEXT:
            diff_navigate(state, 1);
            return 0;
        case IDC_DIFF_RELOAD:
            diff_reload(state);
            return 0;
        case IDC_DIFF_COPY: {
            const wchar_t* text = NULL;
            wchar_t line[4096];
            if (state->selected_row >= 0 && state->selected_row < state->diff.row_count) {
                const DiffRow* row = &state->diff.rows[state->selected_row];
                int left_len = row->left >= 0 ? state->left_doc.line_len[row->left] : 0;
                int right_len = row->right >= 0 ? state->right_doc.line_len[row->right] : 0;
                wchar_t* out = line;
                int pos = 0;
                if (left_len > 0 && pos + left_len + 2 < (int)ARRAYSIZE(line)) {
                    MoveMemory(out + pos, state->left_doc.text + state->left_doc.line_off[row->left], (size_t)left_len * sizeof(wchar_t));
                    pos += left_len;
                }
                out[pos++] = L'\t';
                if (right_len > 0 && pos + right_len + 1 < (int)ARRAYSIZE(line)) {
                    MoveMemory(out + pos, state->right_doc.text + state->right_doc.line_off[row->right], (size_t)right_len * sizeof(wchar_t));
                    pos += right_len;
                }
                out[pos] = L'\0';
                text = line;
            } else if (state->row_top) {
                text = L"";
            }
            if (text) {
                copy_text_to_clipboard(hwnd, text);
            }
            return 0;
        }
        case IDC_DIFF_IGNORE_WS:
            state->options.ignore_ws = SendMessageW(state->ignore_ws_button, BM_GETCHECK, 0, 0) == BST_CHECKED;
            diff_refresh_after_options(state);
            return 0;
        case IDC_DIFF_IGNORE_ALL_WS:
            state->options.ignore_all_ws = SendMessageW(state->ignore_all_ws_button, BM_GETCHECK, 0, 0) == BST_CHECKED;
            diff_refresh_after_options(state);
            return 0;
        case IDC_DIFF_IGNORE_CASE:
            state->options.ignore_case = SendMessageW(state->ignore_case_button, BM_GETCHECK, 0, 0) == BST_CHECKED;
            diff_refresh_after_options(state);
            return 0;
        case IDC_DIFF_SHOW_WS:
            state->show_ws = SendMessageW(state->show_ws_button, BM_GETCHECK, 0, 0) == BST_CHECKED;
            diff_recompute_layout(state);
            diff_view_invalidate(state);
            return 0;
        case IDC_DIFF_WORD_WRAP:
            state->word_wrap = SendMessageW(state->word_wrap_button, BM_GETCHECK, 0, 0) == BST_CHECKED;
            diff_recompute_layout(state);
            diff_sync_scrollbars(state);
            diff_view_invalidate(state);
            return 0;
        case IDC_DIFF_UNIFIED:
            state->unified = SendMessageW(state->unified_button, BM_GETCHECK, 0, 0) == BST_CHECKED;
            diff_recompute_layout(state);
            diff_sync_scrollbars(state);
            diff_view_invalidate(state);
            return 0;
        case IDC_DIFF_FILELIST:
            if (HIWORD(w_param) == LBN_SELCHANGE) {
                int index = (int)SendMessageW(state->file_list, LB_GETCURSEL, 0, 0);
                if (index >= 0 && index != state->file_index) {
                    diff_load_repo_file(state, index);
                    diff_view_invalidate(state);
                }
            }
            return 0;
        default:
            break;
        }
        return 0;
    case WM_DRAWITEM:
        draw_dark_button((const DRAWITEMSTRUCT*)l_param);
        return TRUE;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORLISTBOX:
        {
            HDC dc = (HDC)w_param;
            HWND control = (HWND)l_param;
            SetTextColor(dc, message == WM_CTLCOLORSTATIC ? DIFF_COLOR_MUTED : g_commit_text_color);
            if (message == WM_CTLCOLORLISTBOX) {
                SetBkColor(dc, DIFF_COLOR_SURFACE);
                return (LRESULT)(g_commit_filter_idle_brush ? g_commit_filter_idle_brush : (HBRUSH)GetStockObject(BLACK_BRUSH));
            }
            SetBkColor(dc, g_commit_background_color);
            (void)control;
            return (LRESULT)(g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
        }
    case WM_ERASEBKGND:
        {
            RECT rect;
            GetClientRect(hwnd, &rect);
            FillRect((HDC)w_param, &rect, g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1));
            return 1;
        }
    case WM_DESTROY:
        if (state) {
            /* The launcher frees the state after the window loop returns; here
               we only release everything the state owns so it cannot be freed
               twice on the create-failure path. */
            diff_state_cleanup(state);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, w_param, l_param);
}

static BOOL diff_create_window(DiffWindowState* state, const wchar_t* title) {
    WNDCLASSW wc;
    HWND hwnd;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = diff_window_proc;
    wc.hInstance = g_instance;
    wc.lpszClassName = L"gitPrimeDiffWindow";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_commit_background_brush ? g_commit_background_brush : (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW(&wc);

    hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        title,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 760,
        NULL, NULL, g_instance, state);
    if (!hwnd) {
        return FALSE;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return TRUE;
}

/* ---------------------------------------------------------------------------
 * Entry points
 * ------------------------------------------------------------------------- */

static BOOL show_diff_files_window(
    HWND owner,
    const wchar_t* left_file, const wchar_t* left_name,
    const wchar_t* right_file, const wchar_t* right_name,
    BOOL delete_left, BOOL delete_right) {
    DiffWindowState* state;
    wchar_t title[512];

    state = (DiffWindowState*)calloc(1, sizeof(DiffWindowState));
    if (!state) {
        show_error_message(owner, APP_TITLE, L"Out of memory.");
        return FALSE;
    }
    state->owner = owner;
    state->mode = DIFF_MODE_FILES;
    state->divider_x = 560;
    state->list_width = 300;
    state->selected_row = -1;
    state->current_anchor = -1;
    StringCchCopyW(state->left_file, ARRAYSIZE(state->left_file), left_file ? left_file : L"");
    StringCchCopyW(state->right_file, ARRAYSIZE(state->right_file), right_file ? right_file : L"");
    StringCchCopyW(state->left_name, ARRAYSIZE(state->left_name), left_name && left_name[0] ? left_name : L"Left");
    StringCchCopyW(state->right_name, ARRAYSIZE(state->right_name), right_name && right_name[0] ? right_name : L"Right");
    if (delete_left && left_file && left_file[0]) {
        StringCchCopyW(state->owned_left, ARRAYSIZE(state->owned_left), left_file);
    }
    if (delete_right && right_file && right_file[0]) {
        StringCchCopyW(state->owned_right, ARRAYSIZE(state->owned_right), right_file);
    }

    StringCchPrintfW(title, ARRAYSIZE(title), L"gitPrime Compare - %s vs %s", state->left_name, state->right_name);
    if (!diff_create_window(state, title)) {
        diff_state_cleanup(state);
        free(state);
        show_error_message(owner, APP_TITLE, L"Unable to create the compare window.");
        return FALSE;
    }
    (void)run_window_loop();
    diff_state_cleanup(state);
    free(state);
    return TRUE;
}

static BOOL show_repo_diff_window(HWND owner, const wchar_t* repo_path, const wchar_t* commit_hash) {
    DiffWindowState* state;
    wchar_t* output = NULL;
    DWORD exit_code;
    wchar_t args[256];
    wchar_t hash[65];
    wchar_t title[MAX_PATH + 64];
    int count = 0;
    int capacity = 16;
    wchar_t* line;
    wchar_t* next;

    if (!repo_path || !repo_path[0]) {
        return FALSE;
    }
    hash[0] = L'\0';
    if (commit_hash && commit_hash[0]) {
        StringCchCopyW(hash, ARRAYSIZE(hash), commit_hash);
    } else {
        StringCchCopyW(hash, ARRAYSIZE(hash), L"HEAD");
    }
    if (FAILED(StringCchPrintfW(args, ARRAYSIZE(args), L"diff --name-status -M %s", hash))) {
        return FALSE;
    }
    if (!run_git_capture(repo_path, args, &output, &exit_code) || exit_code != 0) {
        free(output);
        return FALSE;
    }

    state = (DiffWindowState*)calloc(1, sizeof(DiffWindowState));
    if (!state) {
        free(output);
        show_error_message(owner, APP_TITLE, L"Out of memory.");
        return FALSE;
    }
    state->owner = owner;
    state->mode = DIFF_MODE_REPO;
    state->divider_x = 560;
    state->list_width = 320;
    state->selected_row = -1;
    state->current_anchor = -1;
    state->file_index = -1;
    StringCchCopyW(state->repo_path, ARRAYSIZE(state->repo_path), repo_path);
    StringCchCopyW(state->commit_hash, ARRAYSIZE(state->commit_hash), hash);
    state->files = (DiffRepoFile*)malloc((size_t)capacity * sizeof(DiffRepoFile));
    if (!state->files) {
        free(state);
        free(output);
        show_error_message(owner, APP_TITLE, L"Out of memory.");
        return FALSE;
    }

    line = output;
    while (line && line[0]) {
        wchar_t* tab;
        wchar_t* tab2;
        DiffRepoFile* file;
        next = wcschr(line, L'\n');
        if (next) {
            *next = L'\0';
            ++next;
        }
        {
            size_t length = wcslen(line);
            while (length > 0 && (line[length - 1] == L'\r' || line[length - 1] == L' ')) {
                line[--length] = L'\0';
            }
        }
        if (!line[0]) {
            line = next;
            continue;
        }
        if (count == capacity) {
            int next_capacity = capacity * 2;
            DiffRepoFile* grown = (DiffRepoFile*)realloc(state->files, (size_t)next_capacity * sizeof(DiffRepoFile));
            if (!grown) {
                break;
            }
            state->files = grown;
            capacity = next_capacity;
        }
        file = &state->files[count];
        ZeroMemory(file, sizeof(*file));
        tab = wcschr(line, L'\t');
        if (tab) {
            *tab = L'\0';
            StringCchCopyW(file->status, ARRAYSIZE(file->status), line);
            tab2 = wcschr(tab + 1, L'\t');
            if (tab2) {
                *tab2 = L'\0';
                unquote_git_status_path(tab + 1, file->old_path, ARRAYSIZE(file->old_path));
                unquote_git_status_path(tab2 + 1, file->new_path, ARRAYSIZE(file->new_path));
            } else {
                unquote_git_status_path(tab + 1, file->old_path, ARRAYSIZE(file->old_path));
                StringCchCopyW(file->new_path, ARRAYSIZE(file->new_path), file->old_path);
            }
        } else {
            StringCchCopyW(file->status, ARRAYSIZE(file->status), L"?");
            unquote_git_status_path(line, file->old_path, ARRAYSIZE(file->old_path));
            StringCchCopyW(file->new_path, ARRAYSIZE(file->new_path), file->old_path);
        }
        StringCchPrintfW(file->display, ARRAYSIZE(file->display), L"%s  %s", file->status, file->new_path[0] ? file->new_path : file->old_path);
        ++count;
        line = next;
    }
    free(output);
    state->file_count = count;

    StringCchPrintfW(title, ARRAYSIZE(title), L"gitPrime Compare - %.8s vs Working Tree", hash);
    if (!diff_create_window(state, title)) {
        diff_state_cleanup(state);
        free(state);
        show_error_message(owner, APP_TITLE, L"Unable to create the compare window.");
        return FALSE;
    }
    (void)run_window_loop();
    diff_state_cleanup(state);
    free(state);
    return TRUE;
}

static int show_diff_command(const wchar_t* left_file, const wchar_t* right_file, const wchar_t* left_name, const wchar_t* right_name) {
    if (!left_file || !left_file[0] || !right_file || !right_file[0]) {
        show_error_message(NULL, L"Compare", L"Pass two file paths to compare.");
        return 1;
    }
    if (!show_diff_files_window(NULL, left_file, left_name, right_file, right_name, FALSE, FALSE)) {
        show_error_message(NULL, L"Compare", L"Unable to open the compare window.");
        return 1;
    }
    return 0;
}

/* Headless diff summary used by the smoke tests and by scripts that want to
   check the compare engine without opening a window. */
static int run_diff_report(const wchar_t* left_file, const wchar_t* right_file, BOOL ignore_ws, BOOL ignore_all_ws) {
    DiffDoc left_doc;
    DiffDoc right_doc;
    DiffResult result;
    DiffOptions options;
    wchar_t message[512];
    int status = 1;

    if (!left_file || !left_file[0] || !right_file || !right_file[0]) {
        write_test_message_to_stdout(L"diffreport: pass two file paths.");
        return 1;
    }
    ZeroMemory(&left_doc, sizeof(left_doc));
    ZeroMemory(&right_doc, sizeof(right_doc));
    ZeroMemory(&options, sizeof(options));
    options.ignore_ws = ignore_ws;
    options.ignore_all_ws = ignore_all_ws;

    if (diff_load_document(left_file, &left_doc) && diff_load_document(right_file, &right_doc)) {
        if (diff_compute(&left_doc, &right_doc, &options, &result)) {
            StringCchPrintfW(
                message,
                ARRAYSIZE(message),
                L"diffreport: anchors=%d changeRows=%d leftLines=%d rightLines=%d binary=%d ignoreWs=%d",
                result.anchor_count,
                result.change_rows,
                left_doc.line_count,
                right_doc.line_count,
                result.binary ? 1 : 0,
                options.ignore_ws ? 1 : 0);
            write_test_message_to_stdout(message);
            diff_result_free(&result);
            status = 0;
        } else {
            write_test_message_to_stdout(L"diffreport: out of memory.");
        }
    } else {
        write_test_message_to_stdout(L"diffreport: unable to read the input files.");
    }
    diff_doc_free(&left_doc);
    diff_doc_free(&right_doc);
    return status;
}

/* ---------------------------------------------------------------------------
 * Diff engine smoke tests
 * ------------------------------------------------------------------------- */

static int diff_count_changes_for_text(const wchar_t* left_text, const wchar_t* right_text, const DiffOptions* options) {
    wchar_t temp_path[MAX_PATH];
    wchar_t left_file[MAX_PATH];
    wchar_t right_file[MAX_PATH];
    DiffDoc left_doc;
    DiffDoc right_doc;
    DiffResult result;
    int anchors = -1;

    if (GetTempPathW(ARRAYSIZE(temp_path), temp_path) == 0) {
        return -1;
    }
    if (GetTempFileNameW(temp_path, L"gpd", 0, left_file) == 0 || GetTempFileNameW(temp_path, L"gpd", 0, right_file) == 0) {
        return -1;
    }
    if (!write_wide_text_file_utf8(left_file, left_text) || !write_wide_text_file_utf8(right_file, right_text)) {
        DeleteFileW(left_file);
        DeleteFileW(right_file);
        return -1;
    }
    ZeroMemory(&left_doc, sizeof(left_doc));
    ZeroMemory(&right_doc, sizeof(right_doc));
    if (diff_load_document(left_file, &left_doc) && diff_load_document(right_file, &right_doc)) {
        if (diff_compute(&left_doc, &right_doc, options, &result)) {
            anchors = result.anchor_count;
            diff_result_free(&result);
        }
    }
    diff_doc_free(&left_doc);
    diff_doc_free(&right_doc);
    DeleteFileW(left_file);
    DeleteFileW(right_file);
    return anchors;
}

static BOOL run_diff_engine_tests(void) {
    DiffOptions options;
    int with_whitespace;
    int without_whitespace;
    int identical;

    static const wchar_t left_text[] =
        L"alpha\n"
        L"beta value\n"
        L"gamma\n"
        L"delta\n";
    static const wchar_t right_text[] =
        L"alpha\n"
        L"beta    value\n"
        L"gamma\n"
        L"delta changed\n";
    static const wchar_t same_text[] =
        L"alpha\n"
        L"beta value\n"
        L"gamma\n"
        L"delta\n";

    ZeroMemory(&options, sizeof(options));
    with_whitespace = diff_count_changes_for_text(left_text, right_text, &options);

    options.ignore_ws = TRUE;
    without_whitespace = diff_count_changes_for_text(left_text, right_text, &options);

    ZeroMemory(&options, sizeof(options));
    identical = diff_count_changes_for_text(left_text, same_text, &options);

    if (with_whitespace != 2) {
        StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Diff engine: expected 2 differences when whitespace changes count, got %d.", with_whitespace);
        return FALSE;
    }
    if (without_whitespace != 1) {
        StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Diff engine: expected 1 difference with whitespace ignored, got %d.", without_whitespace);
        return FALSE;
    }
    if (identical != 0) {
        StringCchPrintfW(g_test_failure_message, ARRAYSIZE(g_test_failure_message), L"Diff engine: identical text reported %d differences.", identical);
        return FALSE;
    }
    return TRUE;
}
