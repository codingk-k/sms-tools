#include "app.h"
#include "ui/ui.h"
#include "util/util.h"
#include "core/smgp_codec.h"
#include "net/net_session.h"
#include "mock/mock_engine.h"
#include <stdarg.h>

AppCtx g_app;

/* ---------- forward ---------- */
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static void CreateMenuBar(HWND hwnd);
static void CreateStatusBar(HWND hwnd);
static void CreateTabs(HWND hwnd);
static void RegisterMainClass(HINSTANCE hInst);

/* ---------- entry ---------- */
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, PWSTR cmdLine, int show)
{
    WNDCLASSW wc;
    HWND hwnd;
    MSG msg;
    INITCOMMONCONTROLSEX icex;

    (void)hPrev; (void)cmdLine;

    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_WIN95_CLASSES | ICC_BAR_CLASSES | ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icex);

    AppInit(hInst);

    RegisterMainClass(hInst);
    hwnd = CreateWindowExW(0, L"SMGPL tester", L"SMGP V3.0 协议测试工具",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                           CW_USEDEFAULT, CW_USEDEFAULT, 1100, 760,
                           NULL, NULL, hInst, NULL);
    if (!hwnd) { MessageBoxW(NULL, L"窗口创建失败", L"错误", MB_OK | MB_ICONERROR); return 1; }
    g_app.hwndMain = hwnd;

    CreateMenuBar(hwnd);
    CreateStatusBar(hwnd);
    CreateTabs(hwnd);

    if (Net_Init() != 0) LogA(2, "Winsock 初始化失败");
    Mock_Init();
    AppLoadConfig();
    UI_RefreshConnect();
    UI_RefreshConfig();
    UI_RefreshMock();

    SetTimer(hwnd, 1, 1000, NULL);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);
    /* 窗口显示后再次强制页面可见性，确保只有一个页面显示 */
    UI_SetPage(0);

    while (GetMessageW(&msg, NULL, 0, 0)) {
        if (IsDialogMessageW(hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    KillTimer(hwnd, 1);
    Net_Shutdown();
    AppSaveConfig();
    Mock_Save();
    return (int)msg.wParam;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int show)
{
    return wWinMain(hInst, hPrev, NULL, show);
}

/* CRT entry stub: delegating to WinMain keeps the build toolchain-agnostic
   (works with MinGW default mainCRTStartup and with zig cc). */
int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    return WinMain(GetModuleHandle(NULL), NULL, GetCommandLineA(), SW_SHOWNORMAL);
}

static void RegisterMainClass(HINSTANCE hInst)
{
    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"SMGPL tester";
    RegisterClassW(&wc);
}

/* ---------- menu ---------- */
static HMENU NewMenu(void) { return CreateMenu(); }

static void AddMenuItem(HMENU menu, UINT id, const wchar_t *text)
{
    AppendMenuW(menu, MF_STRING, id, text);
}

static void CreateMenuBar(HWND hwnd)
{
    HMENU m, sub;

    m = NewMenu();
    sub = NewMenu();
    AddMenuItem(sub, IDM_PAGE_CONNECT, L"加载配置\tCtrl+O");
    AddMenuItem(sub, IDM_PAGE_CONFIG, L"保存配置\tCtrl+S");
    AddMenuItem(sub, IDM_EXIT, L"退出\tAlt+F4");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"文件(&F)");

    sub = NewMenu();
    AppendMenuW(sub, MF_STRING | MF_CHECKED, IDM_MODE_CLIENT, L"客户端");
    AddMenuItem(sub, IDM_MODE_SERVER, L"服务端");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"模式(&M)");

    sub = NewMenu();
    AddMenuItem(sub, IDM_CONNECT, L"连接 / 开始监听");
    AddMenuItem(sub, IDM_DISCONNECT, L"断开 / 停止监听");
    AddMenuItem(sub, IDM_SENDLOGIN, L"发送 Login");
    AddMenuItem(sub, IDM_ACTIVETEST, L"Active Test");
    AddMenuItem(sub, IDM_EXIT_OP, L"Exit");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"会话(&S)");

    sub = NewMenu();
    AddMenuItem(sub, IDM_COMPOSE, L"构造报文");
    AddMenuItem(sub, IDM_SENDMSG, L"发送当前报文\tCtrl+Enter");
    AddMenuItem(sub, IDM_BUILDREPORT, L"构造状态报告...");
    AddMenuItem(sub, IDM_CLEARPKTS, L"清空报文列表");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"报文(&P)");

    sub = NewMenu();
    AddMenuItem(sub, IDM_MOCKMGR, L"规则管理");
    AddMenuItem(sub, IDM_MOCKENABLEALL, L"启用所有规则");
    AddMenuItem(sub, IDM_MOCKDISABLEALL, L"禁用所有规则");
    AddMenuItem(sub, IDM_MOCKDEFAULTS, L"恢复默认模板");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"Mock(&R)");

    sub = NewMenu();
    AddMenuItem(sub, IDM_VIEWSESSION, L"会话面板");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"视图(&V)");

    sub = NewMenu();
    AddMenuItem(sub, IDM_ABOUT, L"关于...");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"帮助(&H)");

    SetMenu(hwnd, m);
}

static void CreateStatusBar(HWND hwnd)
{
    HWND sb = CreateStatusWindowW(WS_CHILD | WS_VISIBLE | CCS_BOTTOM | SBARS_SIZEGRIP,
                                  L"就绪", hwnd, 2002);
    int parts[3] = {320, 640, -1};
    SendMessageW(sb, SB_SETPARTS, 3, (LPARAM)parts);
    g_app.hwndStatus = sb;
}

static void CreateTabs(HWND hwnd)
{
    HWND tab;
    TCITEMW ti;
    int i;
    const wchar_t *names[] = { L"连接/服务端", L"报文构造", L"报文监视", L"Mock 规则", L"配置/选项", L"日志" };

    g_app.hwndTree = AddCtrl(hwnd, L"SysTreeView32", L"",
                             TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | WS_BORDER | WS_VISIBLE,
                             0, 0, 220, 700, 3001);

    tab = AddCtrl(hwnd, L"SysTabControl32", L"", TCS_TABS | TCS_MULTILINE | WS_VISIBLE | WS_CLIPCHILDREN,
                  224, 0, 860, 700, 3002);
    g_app.hwndTab = tab;

    for (i = 0; i < 6; i++) {
        memset(&ti, 0, sizeof(ti));
        ti.mask = TCIF_TEXT;
        ti.pszText = (LPWSTR)names[i];
        SendMessageW(tab, TCM_INSERTITEMW, i, (LPARAM)&ti);
    }

    /* 页面作为主窗口的子窗口（与 Tab 控件同级），避免 Tab 控件重绘/切页时
       子窗口 Z 序与可见性错乱导致多页重叠。 */
    g_app.hwndPages[0] = UI_CreateConnectPage(hwnd);
    g_app.hwndPages[1] = UI_CreateComposePage(hwnd);
    g_app.hwndPages[2] = UI_CreateTrafficPage(hwnd);
    g_app.hwndPages[3] = UI_CreateMockPage(hwnd);
    g_app.hwndPages[4] = UI_CreateConfigPage(hwnd);
    g_app.hwndPages[5] = UI_CreateLogPage(hwnd);

    /* subclass each page to forward WM_COMMAND / WM_NOTIFY to main window */
    for (i = 0; i < 6; i++) {
        SetWindowLongPtrW(g_app.hwndPages[i], GWLP_WNDPROC, (LONG_PTR)PageProc);
        ShowWindow(g_app.hwndPages[i], SW_HIDE);  /* 先全部隐藏，避免多页叠加 */
    }

    UI_SetPage(0);
}

/* 把 6 个页面移动到 Tab 显示区（主窗口客户区坐标） */
static void LayoutPages(void)
{
    RECT r;
    POINT pt1, pt2;
    int i;
    if (!g_app.hwndTab) return;
    GetWindowRect(g_app.hwndTab, &r);
    SendMessageW(g_app.hwndTab, TCM_ADJUSTRECT, FALSE, (LPARAM)&r);
    pt1.x = r.left; pt1.y = r.top;
    pt2.x = r.right; pt2.y = r.bottom;
    ScreenToClient(g_app.hwndMain, &pt1);
    ScreenToClient(g_app.hwndMain, &pt2);
    for (i = 0; i < 6; i++)
        if (g_app.hwndPages[i])
            MoveWindow(g_app.hwndPages[i], pt1.x, pt1.y,
                       pt2.x - pt1.x, pt2.y - pt1.y, FALSE);
}

static void ApplyPageVisibility(int page)
{
    int i;
    /* 先隐藏所有页面，再显示当前页并置顶，确保只有一页可见 */
    for (i = 0; i < 6; i++)
        if (g_app.hwndPages[i]) ShowWindow(g_app.hwndPages[i], SW_HIDE);
    if (g_app.hwndPages[page]) {
        ShowWindow(g_app.hwndPages[page], SW_SHOW);
        BringWindowToTop(g_app.hwndPages[page]);
    }
}

void UI_SetPage(int page)
{
    if (page < 0 || page >= 6) return;
    g_app.curPage = page;
    SendMessageW(g_app.hwndTab, TCM_SETCURSEL, page, 0);
    LayoutPages();
    ApplyPageVisibility(page);
    if (page == 0) UI_RefreshConnect();
    if (page == 2) UI_RefreshTraffic();
    if (page == 3) UI_RefreshMock();
    if (page == 4) UI_RefreshConfig();
    if (page == 5) UI_RefreshLog();
}

/* ---------- page subclass: forward control messages to main window ---------- */
static LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_COMMAND || msg == WM_NOTIFY) {
        if (g_app.hwndMain) SendMessageW(g_app.hwndMain, msg, wParam, lParam);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ---------- AppInit / config ---------- */
void AppInit(HINSTANCE hInst)
{
    memset(&g_app, 0, sizeof(g_app));
    g_app.hInst = hInst;
    g_app.listenSock = INVALID_SOCKET;
    g_app.nextSeq = 1;
    g_app.nextPacketId = 1;

    memset(&g_app.cfg, 0, sizeof(g_app.cfg));
    g_app.cfg.mode = 0;
    g_app.cfg.linkMode = 0;
    strcpy(g_app.cfg.remoteIp, "127.0.0.1"); g_app.cfg.remotePort = 8890;
    strcpy(g_app.cfg.localIp, "0.0.0.0"); g_app.cfg.localPort = 8890;
    strcpy(g_app.cfg.clientId, "SP12345"); strcpy(g_app.cfg.sharedSecret, "secret");
    g_app.cfg.loginMode = 2;
    g_app.cfg.clientVersion = 0x13; g_app.cfg.serverVersion = 0x13;
    g_app.cfg.verifyAuth = 0; g_app.cfg.autoLogin = 1;
    g_app.cfg.timeoutT = 60; g_app.cfg.retryN = 3; g_app.cfg.keepaliveC = 180; g_app.cfg.windowW = 16;
    g_app.cfg.bigEndian = 1; g_app.cfg.autoLength = 1; g_app.cfg.padZero = 1;
    g_app.cfg.recordPackets = 1; g_app.cfg.showHex = 1; g_app.cfg.showEnums = 1; g_app.cfg.autoScroll = 1;
    strcpy(g_app.cfg.logFile, "./smgp.log");
}

void AppLoadConfig(void)
{
    Config *c = &g_app.cfg;
    c->mode = CfgReadInt("Mode", c->mode);
    c->linkMode = CfgReadInt("LinkMode", c->linkMode);
    CfgReadStr("RemoteIp", c->remoteIp, c->remoteIp, sizeof(c->remoteIp));
    c->remotePort = CfgReadInt("RemotePort", c->remotePort);
    CfgReadStr("LocalIp", c->localIp, c->localIp, sizeof(c->localIp));
    c->localPort = CfgReadInt("LocalPort", c->localPort);
    CfgReadStr("ClientId", c->clientId, c->clientId, sizeof(c->clientId));
    CfgReadStr("Secret", c->sharedSecret, c->sharedSecret, sizeof(c->sharedSecret));
    c->loginMode = CfgReadInt("LoginMode", c->loginMode);
    c->clientVersion = CfgReadInt("ClientVer", c->clientVersion);
    c->serverVersion = CfgReadInt("ServerVer", c->serverVersion);
    c->verifyAuth = CfgReadInt("VerifyAuth", c->verifyAuth);
    c->autoLogin = CfgReadInt("AutoLogin", c->autoLogin);
    c->timeoutT = CfgReadInt("TimeoutT", c->timeoutT);
    c->retryN = CfgReadInt("RetryN", c->retryN);
    c->keepaliveC = CfgReadInt("KeepaliveC", c->keepaliveC);
    c->windowW = CfgReadInt("WindowW", c->windowW);
    c->bigEndian = CfgReadInt("BigEndian", c->bigEndian);
    c->autoLength = CfgReadInt("AutoLength", c->autoLength);
    c->padZero = CfgReadInt("PadZero", c->padZero);
    c->defaultStatus = CfgReadInt("DefStatus", c->defaultStatus);
    c->recordPackets = CfgReadInt("RecordPkts", c->recordPackets);
    c->showHex = CfgReadInt("ShowHex", c->showHex);
    c->showEnums = CfgReadInt("ShowEnums", c->showEnums);
    c->autoScroll = CfgReadInt("AutoScroll", c->autoScroll);
    c->logLevel = CfgReadInt("LogLevel", c->logLevel);
    CfgReadStr("LogFile", c->logFile, c->logFile, sizeof(c->logFile));
}

void AppSaveConfig(void)
{
    Config *c = &g_app.cfg;
    CfgWriteInt("Mode", c->mode);
    CfgWriteInt("LinkMode", c->linkMode);
    CfgWriteStr("RemoteIp", c->remoteIp);
    CfgWriteInt("RemotePort", c->remotePort);
    CfgWriteStr("LocalIp", c->localIp);
    CfgWriteInt("LocalPort", c->localPort);
    CfgWriteStr("ClientId", c->clientId);
    CfgWriteStr("Secret", c->sharedSecret);
    CfgWriteInt("LoginMode", c->loginMode);
    CfgWriteInt("ClientVer", c->clientVersion);
    CfgWriteInt("ServerVer", c->serverVersion);
    CfgWriteInt("VerifyAuth", c->verifyAuth);
    CfgWriteInt("AutoLogin", c->autoLogin);
    CfgWriteInt("TimeoutT", c->timeoutT);
    CfgWriteInt("RetryN", c->retryN);
    CfgWriteInt("KeepaliveC", c->keepaliveC);
    CfgWriteInt("WindowW", c->windowW);
    CfgWriteInt("BigEndian", c->bigEndian);
    CfgWriteInt("AutoLength", c->autoLength);
    CfgWriteInt("PadZero", c->padZero);
    CfgWriteInt("DefStatus", c->defaultStatus);
    CfgWriteInt("RecordPkts", c->recordPackets);
    CfgWriteInt("ShowHex", c->showHex);
    CfgWriteInt("ShowEnums", c->showEnums);
    CfgWriteInt("AutoScroll", c->autoScroll);
    CfgWriteInt("LogLevel", c->logLevel);
    CfgWriteStr("LogFile", c->logFile);
}

/* ---------- logging ---------- */
static void LogWrite(int level, const char *buf)
{
    SYSTEMTIME st;
    char time[16], full[MAX_LOG_LINE + 32];
    const char *lv;
    FILE *f;

    GetLocalTime(&st);
    _snprintf(time, sizeof(time), "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    lv = level == 2 ? "错误" : level == 1 ? "警告" : level == 3 ? "报文" : "信息";
    _snprintf(full, sizeof(full), "%s [%s] %s", time, lv, buf);

    /* ring buffer */
    {
        int idx = g_app.logHead % 256;
        strncpy(g_app.logLines[idx], full, MAX_LOG_LINE - 1);
        g_app.logLines[idx][MAX_LOG_LINE - 1] = 0;
        g_app.logHead++;
        if (g_app.logCount < 256) g_app.logCount++;
    }
    /* file */
    if (g_app.cfg.logFile[0]) {
        f = fopen(g_app.cfg.logFile, "a");
        if (f) { fprintf(f, "%s\n", full); fclose(f); }
    }
    /* UI */
    UI_LogAddLine(time, lv, buf);
}

void Log(int level, const wchar_t *fmt, ...)
{
    wchar_t wbuf[1024];
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(wbuf, 1024, fmt, ap);
    va_end(ap);
    WToACP(wbuf, buf, sizeof(buf));
    LogWrite(level, buf);
}

void LogA(int level, const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    LogWrite(level, buf);
}

/* ---------- packet callbacks ---------- */
static void RecordPacket(Session *s, BYTE *data, int len, Msg *decoded, PacketDir dir)
{
    PacketRec *rec;
    int idx;
    SYSTEMTIME st;

    if (!g_app.cfg.recordPackets) return;
    if (g_app.packetCount >= MAX_PACKETS) {
        /* drop oldest */
        for (idx = 0; idx < MAX_PACKETS - 1; idx++) g_app.packets[idx] = g_app.packets[idx + 1];
        g_app.packetCount = MAX_PACKETS - 1;
    }
    idx = g_app.packetCount++;
    rec = &g_app.packets[idx];
    memset(rec, 0, sizeof(*rec));
    rec->id = g_app.nextPacketId++;
    rec->tick = GetTickCount();
    GetLocalTime(&st);
    _snprintf(rec->timeStr, sizeof(rec->timeStr), "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    rec->dir = dir;
    rec->sessionIndex = s ? (int)(s - g_app.sessions) : -1;
    rec->reqId = decoded ? decoded->reqId : (len >= 12 && data ? ReadU32(data + 4, g_app.cfg.bigEndian) : 0);
    rec->seqId = decoded ? decoded->seqId : (len >= 12 && data ? ReadU32(data + 8, g_app.cfg.bigEndian) : 0);
    rec->len = len;
    rec->status = -1;
    if (decoded) {
        const MsgDef *md = MsgDef_ByReqId(decoded->reqId);
        int i;
        for (i = 0; i < (md ? md->fieldCount : 0); i++)
            if (strcmp(md->fields[i].name, "Status") == 0) { rec->status = (int)decoded->fields[i].u; break; }
        if (md) _snprintf(rec->summary, sizeof(rec->summary), "%s", md->name);
        if (decoded->raw) {
            rec->raw = (BYTE *)malloc(decoded->rawLen ? decoded->rawLen : 1);
            if (rec->raw) { memcpy(rec->raw, decoded->raw, decoded->rawLen); rec->rawLen = decoded->rawLen; }
        }
        memcpy(&rec->decoded, decoded, sizeof(Msg));
        rec->decoded.raw = rec->raw;  /* point to owned copy */
        rec->hasDecode = 1;
    } else if (data && len > 0) {
        rec->raw = (BYTE *)malloc(len);
        if (rec->raw) { memcpy(rec->raw, data, len); rec->rawLen = len; }
    }
    if (g_app.packetCount == 1 || g_app.cfg.autoScroll)
        UI_OnPacketAdded(rec);
}

void Net_OnSend(Session *s, BYTE *data, int len, Msg *decoded)
{
    RecordPacket(s, data, len, decoded, PDIR_SEND);
    if (decoded) {
        const MsgDef *md = MsgDef_ByReqId(decoded->reqId);
        LogA(3, "发送 %s Seq=%lu Len=%d", md ? md->name : "?", decoded->seqId, len ? len : 12);
    }
}

void Net_OnRecv(Session *s, BYTE *data, int len, Msg *decoded)
{
    RecordPacket(s, data, len, decoded, PDIR_RECV);
    if (decoded) {
        const MsgDef *md = MsgDef_ByReqId(decoded->reqId);
        LogA(3, "接收 %s Seq=%lu Len=%d", md ? md->name : "?", decoded->seqId, len);
    }
}

/* ---------- window procedure ---------- */
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        return 0;

    case WM_SIZE: {
        HWND sb = g_app.hwndStatus;
        int w = LOWORD(lParam), h = HIWORD(lParam);
        RECT r;
        int tabTop = 0, tabH, i;
        if (sb) { SendMessageW(sb, WM_SIZE, 0, 0); }
        tabH = h - tabTop - 24;
        if (g_app.hwndTree) MoveWindow(g_app.hwndTree, 0, tabTop, 220, tabH, TRUE);
        if (g_app.hwndTab) {
            MoveWindow(g_app.hwndTab, 224, tabTop, w - 224, tabH, TRUE);
            LayoutPages();
            ApplyPageVisibility(g_app.curPage);
        }
        (void)r; (void)i;
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        HWND ctrl = (HWND)lParam;
        if (ctrl) {
            HWND p = GetParent(ctrl);
            int pi;
            for (pi = 0; pi < 6; pi++) {
                if (p == g_app.hwndPages[pi]) {
                    switch (pi) {
                    case 0: UI_Connect_OnCommand(hwnd, id); break;
                    case 1: UI_Compose_OnCommand(hwnd, id); break;
                    case 2: UI_Traffic_OnCommand(hwnd, id); break;
                    case 3: UI_Mock_OnCommand(hwnd, id); break;
                    case 4: UI_Config_OnCommand(hwnd, id); break;
                    case 5: UI_Log_OnCommand(hwnd, id); break;
                    }
                    return 0;
                }
            }
        }
        switch (id) {
        case IDM_EXIT: PostQuitMessage(0); break;
        case IDM_MODE_CLIENT:
            g_app.cfg.mode = 0; AppSaveConfig(); UI_RefreshConnect();
            CheckMenuItem(GetMenu(hwnd), IDM_MODE_CLIENT, MF_CHECKED);
            CheckMenuItem(GetMenu(hwnd), IDM_MODE_SERVER, MF_UNCHECKED);
            break;
        case IDM_MODE_SERVER:
            g_app.cfg.mode = 1; AppSaveConfig(); UI_RefreshConnect();
            CheckMenuItem(GetMenu(hwnd), IDM_MODE_CLIENT, MF_UNCHECKED);
            CheckMenuItem(GetMenu(hwnd), IDM_MODE_SERVER, MF_CHECKED);
            break;
        case IDM_CONNECT: UI_Connect_OnCommand(hwnd, IDC_BTN_CONNECT); break;
        case IDM_DISCONNECT:
            Net_CloseAll(); Net_StopServer();
            NotifyResult(hwnd, 1, L"断开连接", L"所有会话已关闭，监听已停止");
            break;
        case IDM_SENDLOGIN: UI_Connect_OnCommand(hwnd, IDC_BTN_LOGIN); break;
        case IDM_ACTIVETEST: UI_Connect_OnCommand(hwnd, IDC_BTN_TEST); break;
        case IDM_EXIT_OP: UI_Connect_OnCommand(hwnd, IDC_BTN_EXIT); break;
        case IDM_BUILDREPORT: UI_ShowReportBuilder(); break;
        case IDM_SENDMSG: UI_Compose_OnCommand(hwnd, IDC_BTN_SEND); break;
        case IDM_CLEARPKTS: UI_Traffic_OnCommand(hwnd, IDC_BTN_CLEARPKT); break;
        case IDM_MOCKMGR: UI_SetPage(3); break;
        case IDM_MOCKDEFAULTS:
            Mock_ResetDefaults(); Mock_Save(); UI_RefreshMock();
            NotifyResult(hwnd, 1, L"恢复默认模板", L"已恢复 10 条内置 Mock 规则");
            break;
        case IDM_MOCKENABLEALL: {
            int i; for (i = 0; i < g_app.ruleCount; i++) g_app.rules[i].enabled = 1;
            Mock_Save(); UI_RefreshMock();
            NotifyResult(hwnd, 1, L"启用所有规则", L"全部规则已启用");
            break;
        }
        case IDM_MOCKDISABLEALL: {
            int i; for (i = 0; i < g_app.ruleCount; i++) g_app.rules[i].enabled = 0;
            Mock_Save(); UI_RefreshMock();
            NotifyResult(hwnd, 1, L"禁用所有规则", L"全部规则已禁用");
            break;
        }
        case IDM_VIEWSESSION: ShowWindow(g_app.hwndTree, IsWindowVisible(g_app.hwndTree) ? SW_HIDE : SW_SHOW); break;
        case IDM_PAGE_CONNECT: AppLoadConfig(); UI_RefreshConnect(); UI_SetPage(0); break;
        case IDM_PAGE_CONFIG: AppSaveConfig(); UI_SetPage(4); break;
        case IDM_ABOUT:
            MessageBoxW(hwnd, L"SMGP V3.0 协议测试工具\n基于原生 Win32 SDK\n支持客户端/服务端与自定义 Mock 规则", L"关于", MB_OK | MB_ICONINFORMATION);
            break;
        }
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lParam;
        if (!nm) break;
        if (nm->idFrom == 3002 && nm->code == TCN_SELCHANGE) {
            int sel = (int)SendMessageW(g_app.hwndTab, TCM_GETCURSEL, 0, 0);
            UI_SetPage(sel);
        } else if (nm->idFrom == IDC_PKT_LIST) {
            UI_Traffic_OnNotify(hwnd, (int)nm->idFrom, nm);
        } else if (nm->idFrom == IDC_RULE_LIST || nm->idFrom == IDC_COND_LIST) {
            UI_Mock_OnNotify(hwnd, (int)nm->idFrom, nm);
        } else if (nm->idFrom == IDC_CMD_COMBO || nm->idFrom >= 2000) {
            UI_Compose_OnNotify(hwnd, (int)nm->idFrom, nm);
        }
        return 0;
    }

    case WM_APP_SOCKET:
        Net_OnSocketEvent((SOCKET)wParam, wParam, lParam);
        return 0;

    case WM_APP_PACKET:
        UI_RefreshTraffic();
        return 0;

    case WM_APP_MOCKHIT:
        UI_RefreshMock();
        return 0;

    case WM_TIMER:
        if (wParam == 1) Net_OnTimer();
        return 0;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
