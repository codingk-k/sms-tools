#include "ui.h"
#include "../util/util.h"

static HWND hPage;
static HWND hLogList, hLogFilter, hLogLevel;

HWND UI_CreateLogPage(HWND parent)
{
    hPage = AddCtrl(parent, L"Static", L"", 0, 0, 0, 1000, 600, 0);
    AddLabel(hPage, L"关键字：", 16, 12, 70, 20);
    hLogFilter = AddEdit(hPage, L"", 80, 10, 250, 22, IDC_LOG_FILTER, 0);
    AddLabel(hPage, L"级别：", 350, 12, 60, 20);
    hLogLevel = AddCombo(hPage, 410, 10, 120, 100, IDC_LOG_LEVEL, 0);
    ComboAdd(hLogLevel, L"全部", 0);
    ComboAdd(hLogLevel, L"信息", 1);
    ComboAdd(hLogLevel, L"警告", 2);
    ComboAdd(hLogLevel, L"错误", 3);
    ComboAdd(hLogLevel, L"报文", 4);
    SendMessageW(hLogLevel, CB_SETCURSEL, 0, 0);
    AddButton(hPage, L"清空", 550, 8, 80, 26, IDC_BTN_LOGCLR);
    AddButton(hPage, L"保存为...", 640, 8, 100, 26, IDC_BTN_LOGSAVE);

    hLogList = AddCtrl(hPage, L"SysListView32", L"",
                       LVS_REPORT | LVS_SINGLESEL | WS_BORDER | WS_TABSTOP,
                       16, 42, 968, 520, IDC_LOG_LIST);
    SendMessageW(hLogList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    LVAddColumn(hLogList, 0, L"时间", 100);
    LVAddColumn(hLogList, 1, L"级别", 80);
    LVAddColumn(hLogList, 2, L"内容", 780);
    return hPage;
}

void UI_RefreshLog(void)
{
    int i;
    SendMessageW(hLogList, LVM_DELETEALLITEMS, 0, 0);
    for (i = 0; i < g_app.logCount; i++) {
        int idx = (g_app.logHead - 1 - i + 256) % 256;
        LVAddRow(hLogList, 0, L"", L"", L"", NULL);
    }
}

/* called by Log() in main.c via new log line notification */
void UI_LogAddLine(const char *time, const char *level, const char *content)
{
    wchar_t wt[32], wl[16], wc[MAX_LOG_LINE];
    if (!hLogList) return;
    ACPToW(time, -1, wt, 32);
    ACPToW(level, -1, wl, 16);
    ACPToW(content, -1, wc, MAX_LOG_LINE);
    LVAddRow(hLogList, 0, wt, wl, wc, NULL);
    if (g_app.cfg.autoScroll) {
        int n = (int)SendMessageW(hLogList, LVM_GETITEMCOUNT, 0, 0);
        if (n > 0) SendMessageW(hLogList, LVM_ENSUREVISIBLE, n - 1, (LPARAM)TRUE);
    }
}

void UI_Log_OnCommand(HWND hwnd, int id)
{
    switch (id) {
    case IDC_BTN_LOGCLR: {
        int n = g_app.logCount;
        SendMessageW(hLogList, LVM_DELETEALLITEMS, 0, 0);
        g_app.logCount = 0; g_app.logHead = 0;
        {
            wchar_t d[64];
            _snwprintf(d, 64, L"已清空 %d 条日志", n);
            NotifyResult(hwnd, 1, L"清空日志", d);
        }
        break;
    }
    case IDC_BTN_LOGSAVE: {
        wchar_t wpath[MAX_PATH] = L"smgp.log";
        OPENFILENAMEW ofn;
        memset(&ofn, 0, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = wpath;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = L"文本文件 (*.txt)\0*.txt\0";
        ofn.Flags = OFN_OVERWRITEPROMPT;
        if (GetSaveFileNameW(&ofn)) {
            char path[MAX_PATH];
            FILE *f;
            int i;
            WToACP(wpath, path, MAX_PATH);
            f = fopen(path, "w");
            if (f) {
                for (i = 0; i < g_app.logCount; i++) {
                    int idx = (g_app.logHead - 1 - i + 256) % 256;
                    fprintf(f, "%s\n", g_app.logLines[idx]);
                }
                fclose(f);
                {
                    wchar_t d[128];
                    _snwprintf(d, 128, L"已保存 %d 条日志到 %S", g_app.logCount, path);
                    NotifyResult(hwnd, 1, L"保存日志", d);
                }
            } else {
                NotifyResult(hwnd, 0, L"保存日志", L"无法写入文件，请检查路径与权限");
            }
        }
        break;
    }
    }
}
