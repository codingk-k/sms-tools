#include "ui.h"
#include "../util/util.h"
#include <stdarg.h>

static HFONT g_font = NULL;

HFONT UiFont(void)
{
    if (!g_font) {
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -12;
        lf.lfCharSet = DEFAULT_CHARSET;
        wcscpy(lf.lfFaceName, L"Microsoft YaHei");
        g_font = CreateFontIndirectW(&lf);
    }
    return g_font ? g_font : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
}

void NotifyResult(HWND hwnd, int ok, const wchar_t *action, const wchar_t *detail)
{
    wchar_t msg[1024];
    if (detail && detail[0])
        _snwprintf(msg, 1024, L"%s%s\n\n%s", action, ok ? L"：成功" : L"：失败", detail);
    else
        _snwprintf(msg, 1024, L"%s%s", action, ok ? L"：成功" : L"：失败");
    MessageBoxW(hwnd ? hwnd : g_app.hwndMain, msg,
                ok ? L"操作结果" : L"操作失败",
                MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONERROR));
}

HWND AddCtrl(HWND parent, const wchar_t *cls, const wchar_t *text, DWORD style,
             int x, int y, int w, int hh, int id)
{
    HWND h = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                             x, y, w, hh, parent, (HMENU)(INT_PTR)id, g_app.hInst, NULL);
    if (h) SendMessageW(h, WM_SETFONT, (WPARAM)UiFont(), TRUE);
    return h;
}

HWND AddLabel(HWND parent, const wchar_t *text, int x, int y, int w, int h)
{
    return AddCtrl(parent, L"Static", text, SS_NOTIFY, x, y, w, h, 0);
}

HWND AddEdit(HWND parent, const wchar_t *text, int x, int y, int w, int h, int id, DWORD exStyle)
{
    return AddCtrl(parent, L"Edit", text, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL | exStyle,
                   x, y, w, h, id);
}

HWND AddButton(HWND parent, const wchar_t *text, int x, int y, int w, int h, int id)
{
    return AddCtrl(parent, L"Button", text, WS_TABSTOP | BS_PUSHBUTTON, x, y, w, h, id);
}

HWND AddCombo(HWND parent, int x, int y, int w, int h, int id, DWORD style)
{
    return AddCtrl(parent, L"ComboBox", L"", WS_TABSTOP | CBS_DROPDOWNLIST | style, x, y, w, h, id);
}

void ComboAdd(HWND combo, const wchar_t *text, DWORD data)
{
    int i = (int)SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)text);
    SendMessageW(combo, CB_SETITEMDATA, i, (LPARAM)data);
}

int ComboCurData(HWND combo)
{
    int i = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (i < 0) return 0;
    return (int)SendMessageW(combo, CB_GETITEMDATA, i, 0);
}

void SetEditInt(HWND edit, int v)
{
    wchar_t buf[32];
    _snwprintf(buf, 32, L"%d", v);
    SetWindowTextW(edit, buf);
}

int GetEditInt(HWND edit)
{
    wchar_t buf[64];
    GetWindowTextW(edit, buf, 64);
    return _wtoi(buf);
}

void SetEditTextA(HWND edit, const char *text)
{
    wchar_t buf[FIELD_BUF];
    if (!text) text = "";
    ACPToW(text, -1, buf, FIELD_BUF);
    SetWindowTextW(edit, buf);
}

void GetEditTextA(HWND edit, char *out, int cap)
{
    wchar_t buf[FIELD_BUF];
    GetWindowTextW(edit, buf, FIELD_BUF);
    WToACP(buf, out, cap);
}

void GetEditTextW(HWND edit, wchar_t *out, int cap)
{
    GetWindowTextW(edit, out, cap);
}

void SetCheck(HWND hwnd, int checked)
{
    SendMessageW(hwnd, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
}

int IsChecked(HWND hwnd)
{
    return SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void LVAddColumn(HWND lv, int idx, const wchar_t *text, int width)
{
    LVCOLUMNW col;
    memset(&col, 0, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.pszText = (LPWSTR)text;
    col.cx = width;
    col.iSubItem = idx;
    SendMessageW(lv, LVM_INSERTCOLUMNW, idx, (LPARAM)&col);
}

int LVAddRow(HWND lv, int image, const wchar_t *col0, ...)
{
    LVITEMW item;
    int row;
    va_list ap;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT | LVIF_IMAGE;
    item.iItem = 0;
    item.iSubItem = 0;
    item.pszText = (LPWSTR)col0;
    item.iImage = image;
    row = (int)SendMessageW(lv, LVM_INSERTITEMW, 0, (LPARAM)&item);
    if (row < 0) return -1;

    va_start(ap, col0);
    {
        const wchar_t *s;
        int col = 1;
        while ((s = va_arg(ap, const wchar_t *)) != NULL) {
            LVITEMW sub;
            memset(&sub, 0, sizeof(sub));
            sub.mask = LVIF_TEXT;
            sub.iItem = row;
            sub.iSubItem = col++;
            sub.pszText = (LPWSTR)s;
            SendMessageW(lv, LVM_SETITEMTEXTW, row, (LPARAM)&sub);
        }
    }
    va_end(ap);
    return row;
}

void LVSetRow(HWND lv, int row, int col, const wchar_t *text)
{
    LVITEMW item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.iSubItem = col;
    item.pszText = (LPWSTR)text;
    SendMessageW(lv, LVM_SETITEMTEXTW, row, (LPARAM)&item);
}
