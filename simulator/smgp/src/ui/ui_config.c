#include "ui.h"
#include "../util/util.h"

static HWND hPage;
static HWND hEndian, hAutoLen, hPadZero, hDefStatus, hServerVer, hClientVer;
static HWND hRecordPkt, hShowHex, hShowEnum, hAutoScroll, hLogFile, hLogLevel;

HWND UI_CreateConfigPage(HWND parent)
{
    hPage = AddCtrl(parent, L"Static", L"", 0, 0, 0, 900, 500, 0);

    AddLabel(hPage, L"协议选项", 16, 16, 200, 24);
    AddLabel(hPage, L"整数编码：", 16, 50, 90, 20);
    hEndian = AddCombo(hPage, 110, 48, 160, 80, IDC_CFG_ENDIAN, 0);
    ComboAdd(hEndian, L"大端（网络序）", 1);
    ComboAdd(hEndian, L"小端", 0);
    SendMessageW(hEndian, CB_SETCURSEL, 0, 0);

    hAutoLen = AddCtrl(hPage, L"Button", L"自动重算 PacketLength", BS_AUTOCHECKBOX | WS_TABSTOP, 290, 50, 210, 20, IDC_CFG_AUTOLEN);
    hPadZero = AddCtrl(hPage, L"Button", L"OctetString 右补 0x00", BS_AUTOCHECKBOX | WS_TABSTOP, 510, 50, 210, 20, IDC_CFG_PADZERO);

    AddLabel(hPage, L"默认 Status：", 16, 84, 100, 20);
    hDefStatus = AddEdit(hPage, L"0", 110, 82, 70, 22, IDC_CFG_DEFSTATUS, 0);
    AddLabel(hPage, L"ClientVersion：", 200, 84, 110, 20);
    hClientVer = AddEdit(hPage, L"19", 310, 82, 70, 22, IDC_CFG_CLIENTVER, 0);
    AddLabel(hPage, L"ServerVersion：", 400, 84, 110, 20);
    hServerVer = AddEdit(hPage, L"19", 510, 82, 70, 22, IDC_CFG_SERVERVER, 0);

    AddLabel(hPage, L"显示选项", 16, 126, 200, 24);
    hRecordPkt = AddCtrl(hPage, L"Button", L"记录收发报文", BS_AUTOCHECKBOX | WS_TABSTOP, 16, 156, 140, 20, IDC_CFG_RECORDPKT);
    hShowHex = AddCtrl(hPage, L"Button", L"十六进制显示", BS_AUTOCHECKBOX | WS_TABSTOP, 170, 156, 140, 20, IDC_CFG_SHOWHEX);
    hShowEnum = AddCtrl(hPage, L"Button", L"枚举释义", BS_AUTOCHECKBOX | WS_TABSTOP, 324, 156, 120, 20, IDC_CFG_SHOWENUM);
    hAutoScroll = AddCtrl(hPage, L"Button", L"自动滚动", BS_AUTOCHECKBOX | WS_TABSTOP, 458, 156, 120, 20, IDC_CFG_AUTOSCROLL);

    AddLabel(hPage, L"日志", 16, 196, 200, 24);
    AddLabel(hPage, L"日志文件：", 16, 228, 90, 20);
    hLogFile = AddEdit(hPage, L"./smgp.log", 110, 226, 400, 22, IDC_CFG_LOGFILE, 0);
    AddLabel(hPage, L"级别：", 530, 228, 60, 20);
    hLogLevel = AddCombo(hPage, 590, 226, 150, 100, IDC_CFG_LOGLEVEL, 0);
    ComboAdd(hLogLevel, L"信息", 0);
    ComboAdd(hLogLevel, L"警告", 1);
    ComboAdd(hLogLevel, L"错误", 2);
    ComboAdd(hLogLevel, L"报文", 3);
    SendMessageW(hLogLevel, CB_SETCURSEL, 0, 0);

    AddButton(hPage, L"保存到配置", 16, 280, 120, 30, IDC_BTN_CFGSAVE);
    AddButton(hPage, L"从配置加载", 148, 280, 120, 30, IDC_BTN_CFGLOAD);
    AddButton(hPage, L"恢复默认", 280, 280, 120, 30, IDC_BTN_CFGDEF);

    return hPage;
}

void UI_RefreshConfig(void)
{
    Config *c = &g_app.cfg;
    SendMessageW(hEndian, CB_SETCURSEL, c->bigEndian ? 0 : 1, 0);
    SetCheck(hAutoLen, c->autoLength);
    SetCheck(hPadZero, c->padZero);
    SetEditInt(hDefStatus, c->defaultStatus);
    SetEditInt(hClientVer, c->clientVersion);
    SetEditInt(hServerVer, c->serverVersion);
    SetCheck(hRecordPkt, c->recordPackets);
    SetCheck(hShowHex, c->showHex);
    SetCheck(hShowEnum, c->showEnums);
    SetCheck(hAutoScroll, c->autoScroll);
    SetEditTextA(hLogFile, c->logFile);
    SendMessageW(hLogLevel, CB_SETCURSEL, c->logLevel, 0);
}

static void SaveFromUI(void)
{
    Config *c = &g_app.cfg;
    c->bigEndian = ComboCurData(hEndian);
    c->autoLength = IsChecked(hAutoLen);
    c->padZero = IsChecked(hPadZero);
    c->defaultStatus = GetEditInt(hDefStatus);
    c->clientVersion = GetEditInt(hClientVer);
    c->serverVersion = GetEditInt(hServerVer);
    c->recordPackets = IsChecked(hRecordPkt);
    c->showHex = IsChecked(hShowHex);
    c->showEnums = IsChecked(hShowEnum);
    c->autoScroll = IsChecked(hAutoScroll);
    GetEditTextA(hLogFile, c->logFile, sizeof(c->logFile));
    c->logLevel = ComboCurData(hLogLevel);
}

void UI_Config_OnCommand(HWND hwnd, int id)
{
    (void)hwnd;
    switch (id) {
    case IDC_BTN_CFGSAVE:
        SaveFromUI(); AppSaveConfig();
        NotifyResult(hwnd, 1, L"保存配置", L"配置已写入 smgp_config.ini");
        break;
    case IDC_BTN_CFGLOAD:
        AppLoadConfig(); UI_RefreshConfig(); UI_RefreshConnect();
        NotifyResult(hwnd, 1, L"加载配置", L"已从 smgp_config.ini 加载配置");
        break;
    case IDC_BTN_CFGDEF:
        memset(&g_app.cfg, 0, sizeof(g_app.cfg));
        g_app.cfg.mode = 0; g_app.cfg.linkMode = 0;
        strcpy(g_app.cfg.remoteIp, "127.0.0.1"); g_app.cfg.remotePort = 8890;
        strcpy(g_app.cfg.localIp, "0.0.0.0"); g_app.cfg.localPort = 8890;
        strcpy(g_app.cfg.clientId, "SP12345"); strcpy(g_app.cfg.sharedSecret, "secret");
        g_app.cfg.loginMode = 2; g_app.cfg.clientVersion = 0x13; g_app.cfg.serverVersion = 0x13;
        g_app.cfg.verifyAuth = 0; g_app.cfg.autoLogin = 1;
        g_app.cfg.timeoutT = 60; g_app.cfg.retryN = 3; g_app.cfg.keepaliveC = 180; g_app.cfg.windowW = 16;
        g_app.cfg.bigEndian = 1; g_app.cfg.autoLength = 1; g_app.cfg.padZero = 1;
        g_app.cfg.recordPackets = 1; g_app.cfg.showHex = 1; g_app.cfg.showEnums = 1; g_app.cfg.autoScroll = 1;
        strcpy(g_app.cfg.logFile, "./smgp.log");
        UI_RefreshConfig(); UI_RefreshConnect();
        break;
    }
}
