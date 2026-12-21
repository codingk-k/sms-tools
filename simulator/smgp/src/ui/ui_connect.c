#include "ui.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"
#include "../net/net_session.h"

static HWND hPage;
static HWND hModeClient, hModeServer, hLinkLong, hLinkShort;
static HWND hRemoteIp, hRemotePort, hLocalIp, hLocalPort;
static HWND hClientId, hSecret, hLoginMode, hClientVer, hServerVer;
static HWND hVerifyAuth, hAutoLogin, hTimeoutT, hRetryN, hKeepaliveC, hWindowW, hByteOrder;
static HWND hStatusText;

HWND UI_CreateConnectPage(HWND parent)
{
    hPage = AddCtrl(parent, L"Static", L"", 0, 0, 0, 1000, 700, 0);

    AddLabel(hPage, L"工作模式：", 16, 16, 80, 20);
    hModeClient = AddCtrl(hPage, L"Button", L"客户端", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 100, 16, 80, 20, IDC_MODE_CLIENT);
    hModeServer = AddCtrl(hPage, L"Button", L"服务端", BS_AUTORADIOBUTTON | WS_TABSTOP, 190, 16, 80, 20, IDC_MODE_SERVER);

    AddLabel(hPage, L"连接类型：", 300, 16, 80, 20);
    hLinkLong  = AddCtrl(hPage, L"Button", L"长连接", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 380, 16, 80, 20, IDC_LINK_LONG);
    hLinkShort = AddCtrl(hPage, L"Button", L"短连接", BS_AUTORADIOBUTTON | WS_TABSTOP, 470, 16, 80, 20, IDC_LINK_SHORT);

    /* remote group */
    AddLabel(hPage, L"远端 IP：", 16, 56, 100, 20);
    hRemoteIp = AddEdit(hPage, L"127.0.0.1", 110, 54, 170, 22, IDC_REMOTE_IP, 0);
    AddLabel(hPage, L"端口：", 290, 56, 50, 20);
    hRemotePort = AddEdit(hPage, L"8890", 340, 54, 70, 22, IDC_REMOTE_PORT, 0);

    AddLabel(hPage, L"本地 IP：", 16, 90, 100, 20);
    hLocalIp = AddEdit(hPage, L"0.0.0.0", 110, 88, 170, 22, IDC_LOCAL_IP, 0);
    AddLabel(hPage, L"端口：", 290, 90, 50, 20);
    hLocalPort = AddEdit(hPage, L"8890", 340, 88, 70, 22, IDC_LOCAL_PORT, 0);

    /* credentials */
    AddLabel(hPage, L"ClientID：", 16, 132, 100, 20);
    hClientId = AddEdit(hPage, L"SP12345", 110, 130, 170, 22, IDC_CLIENTID, 0);
    AddLabel(hPage, L"SharedSecret：", 290, 132, 110, 20);
    hSecret = AddEdit(hPage, L"secret", 400, 130, 160, 22, IDC_SECRET, ES_PASSWORD);

    AddLabel(hPage, L"LoginMode：", 16, 166, 100, 20);
    hLoginMode = AddCombo(hPage, 110, 164, 170, 100, IDC_LOGINMODE, 0);
    ComboAdd(hLoginMode, L"0 发送模式", 0);
    ComboAdd(hLoginMode, L"1 接收模式", 1);
    ComboAdd(hLoginMode, L"2 收发模式", 2);
    SendMessageW(hLoginMode, CB_SETCURSEL, 2, 0);

    AddLabel(hPage, L"ClientVersion：", 290, 166, 110, 20);
    hClientVer = AddEdit(hPage, L"19", 400, 164, 70, 22, IDC_CLIENTVER, 0);
    AddLabel(hPage, L"ServerVersion：", 480, 166, 110, 20);
    hServerVer = AddEdit(hPage, L"19", 590, 164, 70, 22, IDC_SERVERVER, 0);

    hVerifyAuth  = AddCtrl(hPage, L"Button", L"校验鉴权", BS_AUTOCHECKBOX | WS_TABSTOP, 16, 200, 100, 20, IDC_VERIFYAUTH);
    hAutoLogin   = AddCtrl(hPage, L"Button", L"自动登录", BS_AUTOCHECKBOX | WS_TABSTOP, 130, 200, 100, 20, IDC_AUTOLOGIN);

    /* timers */
    AddLabel(hPage, L"超时T(s)：", 16, 240, 90, 20);
    hTimeoutT = AddEdit(hPage, L"60", 100, 238, 60, 22, IDC_TIMEOUTT, 0);
    AddLabel(hPage, L"重试N：", 175, 240, 60, 20);
    hRetryN = AddEdit(hPage, L"3", 235, 238, 50, 22, IDC_RETRYN, 0);
    AddLabel(hPage, L"保活C(s)：", 300, 240, 90, 20);
    hKeepaliveC = AddEdit(hPage, L"180", 390, 238, 60, 22, IDC_KEEPALIVEC, 0);
    AddLabel(hPage, L"窗口W：", 465, 240, 60, 20);
    hWindowW = AddEdit(hPage, L"16", 525, 238, 50, 22, IDC_WINDOWW, 0);
    AddLabel(hPage, L"字节序：", 16, 274, 90, 20);
    hByteOrder = AddCombo(hPage, 100, 272, 160, 100, IDC_BYTEORDER, 0);
    ComboAdd(hByteOrder, L"大端（网络序）", 1);
    ComboAdd(hByteOrder, L"小端", 0);
    SendMessageW(hByteOrder, CB_SETCURSEL, 0, 0);

    /* buttons */
    AddButton(hPage, L"连接 / 开始监听", 16, 320, 160, 30, IDC_BTN_CONNECT);
    AddButton(hPage, L"发送 Login", 190, 320, 120, 30, IDC_BTN_LOGIN);
    AddButton(hPage, L"Active Test", 320, 320, 120, 30, IDC_BTN_TEST);
    AddButton(hPage, L"Exit", 450, 320, 90, 30, IDC_BTN_EXIT);

    hStatusText = AddCtrl(hPage, L"Static", L"状态：未连接", SS_SUNKEN | SS_LEFT, 16, 370, 700, 60, IDC_STATUS_TEXT);

    return hPage;
}

void UI_RefreshConnect(void)
{
    Config *c = &g_app.cfg;
    SetCheck(hModeClient, c->mode == 0);
    SetCheck(hModeServer, c->mode == 1);
    SetCheck(hLinkLong, c->linkMode == 0);
    SetCheck(hLinkShort, c->linkMode == 1);
    SetEditTextA(hRemoteIp, c->remoteIp);
    SetEditInt(hRemotePort, c->remotePort);
    SetEditTextA(hLocalIp, c->localIp);
    SetEditInt(hLocalPort, c->localPort);
    SetEditTextA(hClientId, c->clientId);
    SetEditTextA(hSecret, c->sharedSecret);
    SendMessageW(hLoginMode, CB_SETCURSEL, c->loginMode, 0);
    SetEditInt(hClientVer, c->clientVersion);
    SetEditInt(hServerVer, c->serverVersion);
    SetCheck(hVerifyAuth, c->verifyAuth);
    SetCheck(hAutoLogin, c->autoLogin);
    SetEditInt(hTimeoutT, c->timeoutT);
    SetEditInt(hRetryN, c->retryN);
    SetEditInt(hKeepaliveC, c->keepaliveC);
    SetEditInt(hWindowW, c->windowW);
    SendMessageW(hByteOrder, CB_SETCURSEL, c->bigEndian ? 0 : 1, 0);
}

static void SaveFromUI(void)
{
    Config *c = &g_app.cfg;
    c->mode = IsChecked(hModeServer) ? 1 : 0;
    c->linkMode = IsChecked(hLinkShort) ? 1 : 0;
    GetEditTextA(hRemoteIp, c->remoteIp, sizeof(c->remoteIp));
    c->remotePort = GetEditInt(hRemotePort);
    GetEditTextA(hLocalIp, c->localIp, sizeof(c->localIp));
    c->localPort = GetEditInt(hLocalPort);
    GetEditTextA(hClientId, c->clientId, sizeof(c->clientId));
    GetEditTextA(hSecret, c->sharedSecret, sizeof(c->sharedSecret));
    c->loginMode = ComboCurData(hLoginMode);
    c->clientVersion = GetEditInt(hClientVer);
    c->serverVersion = GetEditInt(hServerVer);
    c->verifyAuth = IsChecked(hVerifyAuth);
    c->autoLogin = IsChecked(hAutoLogin);
    c->timeoutT = GetEditInt(hTimeoutT);
    c->retryN = GetEditInt(hRetryN);
    c->keepaliveC = GetEditInt(hKeepaliveC);
    c->windowW = GetEditInt(hWindowW);
    c->bigEndian = ComboCurData(hByteOrder);
    AppSaveConfig();
}

static void UpdateStatusText(void)
{
    wchar_t buf[256];
    int i;
    if (g_app.cfg.mode == 1) {
        if (g_app.listenSock != INVALID_SOCKET)
            _snwprintf(buf, 256, L"状态：监听中 %S:%d | 已连接会话 %d",
                       g_app.cfg.localIp, g_app.cfg.localPort, g_app.sessionCount);
        else
            _snwprintf(buf, 256, L"状态：未监听");
    } else {
        int any = 0;
        for (i = 0; i < MAX_SESSIONS; i++) if (g_app.sessions[i].alive) any = 1;
        if (any) _snwprintf(buf, 256, L"状态：已连接 %S:%d | 会话数 %d",
                            g_app.cfg.remoteIp, g_app.cfg.remotePort, g_app.sessionCount);
        else _snwprintf(buf, 256, L"状态：未连接");
    }
    SetWindowTextW(hStatusText, buf);
}

void UI_Connect_OnCommand(HWND hwnd, int id)
{
    Msg m;
    const MsgDef *md;
    switch (id) {
    case IDC_MODE_CLIENT:
    case IDC_MODE_SERVER:
    case IDC_LINK_LONG:
    case IDC_LINK_SHORT:
        SaveFromUI();
        UI_RefreshConnect();
        break;
    case IDC_BTN_CONNECT: {
        wchar_t detail[256];
        SaveFromUI();
        if (g_app.cfg.mode == 1) {
            if (g_app.listenSock != INVALID_SOCKET) {
                Net_StopServer();
                NotifyResult(hwnd, 1, L"停止监听", L"服务端监听已停止");
            } else {
                int r = Net_StartServer(g_app.cfg.localIp, g_app.cfg.localPort);
                if (r == 0) _snwprintf(detail, 256, L"正在监听 %S:%d，等待客户端接入",
                                       g_app.cfg.localIp, g_app.cfg.localPort);
                else _snwprintf(detail, 256, L"无法监听 %S:%d，请检查端口是否被占用或 IP 是否合法（详见日志）",
                                g_app.cfg.localIp, g_app.cfg.localPort);
                NotifyResult(hwnd, r == 0, L"开始监听", detail);
            }
        } else {
            if (g_app.sessionCount > 0) {
                Net_CloseAll();
                NotifyResult(hwnd, 1, L"断开连接", L"已关闭所有客户端会话");
            } else {
                int r = Net_ConnectClient(g_app.cfg.remoteIp, g_app.cfg.remotePort);
                if (r >= 0) _snwprintf(detail, 256, L"已发起连接 %S:%d，结果将在状态栏显示",
                                       g_app.cfg.remoteIp, g_app.cfg.remotePort);
                else _snwprintf(detail, 256, L"无法连接 %S:%d，请检查远端是否监听、IP/端口是否正确（详见日志）",
                                g_app.cfg.remoteIp, g_app.cfg.remotePort);
                NotifyResult(hwnd, r >= 0, L"连接服务端", detail);
            }
        }
        UpdateStatusText();
        break;
    }
    case IDC_BTN_LOGIN: {
        int r = -1;
        SaveFromUI();
        if (g_app.cfg.mode == 0 && g_app.sessionCount > 0) r = Net_SendLogin(0);
        NotifyResult(hwnd, r == 0, L"发送 Login",
                     r == 0 ? L"登录包已发送，请查看报文监视应答" :
                     L"发送失败：需为客户端模式且存在活动会话（详见日志）");
        break;
    }
    case IDC_BTN_TEST: {
        int i, sent = 0;
        SaveFromUI();
        md = MsgDef_ByReqId(SMGP_ACTIVE_TEST);
        for (i = 0; i < MAX_SESSIONS; i++) if (g_app.sessions[i].alive) {
            Codec_InitMsg(&m, md, ++g_app.nextSeq, &g_app.cfg);
            if (Net_SendMsg(i, &m, md) >= 0) { Net_OnSend(&g_app.sessions[i], NULL, 0, &m); sent++; }
        }
        NotifyResult(hwnd, sent > 0, L"发送 Active_Test",
                     sent > 0 ? L"链路检测包已发送到活动会话" : L"发送失败：没有活动会话");
        break;
    }
    case IDC_BTN_EXIT: {
        int i, sent = 0;
        SaveFromUI();
        md = MsgDef_ByReqId(SMGP_EXIT);
        for (i = 0; i < MAX_SESSIONS; i++) if (g_app.sessions[i].alive) {
            Codec_InitMsg(&m, md, ++g_app.nextSeq, &g_app.cfg);
            if (Net_SendMsg(i, &m, md) >= 0) { Net_OnSend(&g_app.sessions[i], NULL, 0, &m); sent++; }
        }
        NotifyResult(hwnd, sent > 0, L"发送 Exit",
                     sent > 0 ? L"退出请求已发送" : L"发送失败：没有活动会话");
        break;
    }
    }
}

void UI_Connect_UpdateStatus(void)
{
    if (hStatusText) UpdateStatusText();
}

/* declared in app.h; implemented here for status bar refresh */
void PostStatus(void)
{
    if (g_app.hwndStatus) {
        wchar_t buf[256];
        _snwprintf(buf, 256, L"%s | 收 %d 发 %d | 会话 %d",
                   g_app.cfg.mode == 1 ? L"服务端" : L"客户端",
                   g_app.packetCount, g_app.packetCount, g_app.sessionCount);
        SendMessageW(g_app.hwndStatus, SB_SETTEXTW, 0, (LPARAM)buf);
    }
    if (g_app.hwndMain) UI_Connect_UpdateStatus();
}
