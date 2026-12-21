#include "ui.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"

static HWND hDlg;
static HWND hMsgId, hSubmitDate, hDoneDate, hStat, hErr, hText, hPreview;

static void UpdatePreview(void)
{
    char msgid[64], sd[32], dd[32], stat[16], text[256], out[512];
    int err;
    wchar_t wout[512];
    GetEditTextA(hMsgId, msgid, sizeof(msgid));
    GetEditTextA(hSubmitDate, sd, sizeof(sd));
    GetEditTextA(hDoneDate, dd, sizeof(dd));
    GetEditTextA(hStat, stat, sizeof(stat));
    err = GetEditInt(hErr);
    GetEditTextA(hText, text, sizeof(text));
    StatusReport_Build(msgid, sd, dd, stat, err, text, out, sizeof(out));
    ACPToW(out, -1, wout, 512);
    SetWindowTextW(hPreview, wout);
}

static void OnDlgCommand(HWND hwnd, int id)
{
    switch (id) {
    case IDC_REPORT_MSGID:
    case IDC_REPORT_SUBMITDATE:
    case IDC_REPORT_DONEDATE:
    case IDC_REPORT_TEXT:
        UpdatePreview();
        break;
    case IDOK: {
        char out[512];
        wchar_t wout[512];
        char msgid[64], sd[32], dd[32], stat[16], text[256];
        int err;
        GetEditTextA(hMsgId, msgid, sizeof(msgid));
        GetEditTextA(hSubmitDate, sd, sizeof(sd));
        GetEditTextA(hDoneDate, dd, sizeof(dd));
        GetEditTextA(hStat, stat, sizeof(stat));
        err = GetEditInt(hErr);
        GetEditTextA(hText, text, sizeof(text));
        StatusReport_Build(msgid, sd, dd, stat, err, text, out, sizeof(out));
        ACPToW(out, -1, wout, 512);
        UI_ComposeSetContent(out);
        (void)wout;
        EnableWindow(g_app.hwndMain, TRUE);
        DestroyWindow(hwnd);
        break;
    }
    case IDCANCEL:
        EnableWindow(g_app.hwndMain, TRUE);
        DestroyWindow(hwnd);
        break;
    }
}

static LRESULT CALLBACK ReportDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        AddLabel(hwnd, L"MsgID：", 16, 20, 90, 20);
        hMsgId = AddEdit(hwnd, L"A1B2C3D4E5", 110, 18, 220, 22, IDC_REPORT_MSGID, 0);
        AddLabel(hwnd, L"提交时间：", 16, 52, 90, 20);
        hSubmitDate = AddEdit(hwnd, L"2603211630", 110, 50, 160, 22, IDC_REPORT_SUBMITDATE, 0);
        AddLabel(hwnd, L"下发时间：", 290, 52, 90, 20);
        hDoneDate = AddEdit(hwnd, L"2603211631", 380, 50, 160, 22, IDC_REPORT_DONEDATE, 0);
        AddLabel(hwnd, L"状态 stat：", 16, 84, 90, 20);
        hStat = AddCombo(hwnd, 110, 82, 160, 160, IDC_REPORT_STAT, CBS_DROPDOWN);
        {
            int i;
            for (i = 0; g_delivStatus[i].code; i++)
                ComboAdd(hStat, g_delivStatus[i].text, (DWORD)i);
        }
        SendMessageW(hStat, CB_SETCURSEL, 0, 0);
        AddLabel(hwnd, L"错误 err：", 290, 84, 90, 20);
        hErr = AddEdit(hwnd, L"0", 380, 82, 70, 22, IDC_REPORT_ERR, 0);
        AddLabel(hwnd, L"文本 Text：", 16, 116, 90, 20);
        hText = AddEdit(hwnd, L"发送成功", 110, 114, 430, 22, IDC_REPORT_TEXT, 0);
        AddLabel(hwnd, L"预览：", 16, 152, 60, 20);
        hPreview = AddEdit(hwnd, L"", 16, 174, 520, 80, IDC_REPORT_PREVIEW, ES_MULTILINE | ES_READONLY);
        AddButton(hwnd, L"填入构造页", 200, 270, 120, 30, IDOK);
        AddButton(hwnd, L"取消", 340, 270, 90, 30, IDCANCEL);
        UpdatePreview();
        return 0;
    }
    case WM_COMMAND:
        OnDlgCommand(hwnd, LOWORD(wParam));
        return 0;
    case WM_CLOSE:
        EnableWindow(g_app.hwndMain, TRUE);
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static int g_registered = 0;

void UI_ShowReportBuilder(void)
{
    HWND dlg;
    if (!g_registered) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = ReportDlgProc;
        wc.hInstance = g_app.hInst;
        wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"SMGPReportDlg";
        RegisterClassW(&wc);
        g_registered = 1;
    }
    dlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"SMGPReportDlg", L"构造状态报告",
                          WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                          CW_USEDEFAULT, CW_USEDEFAULT, 570, 340,
                          g_app.hwndMain, NULL, g_app.hInst, NULL);
    if (dlg) EnableWindow(g_app.hwndMain, FALSE);
}
