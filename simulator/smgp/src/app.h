#ifndef SMGP_APP_H
#define SMGP_APP_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdio.h>

/* ---------- limits ---------- */
#define MAX_SESSIONS      16
#define MAX_PACKETS       2000
#define MAX_RULES         64
#define MAX_TLV           32
#define MAX_FIELDS        64
#define FIELD_BUF         512
#define MAX_DESTS         32
#define MAX_LOG_LINE      1024
#define MAX_RULE_CONDS    8
#define MAX_RULE_ACTS     8

/* ---------- custom window messages ---------- */
#define WM_APP_SOCKET     (WM_APP + 1)   /* WSAAsyncSelect event */
#define WM_APP_PACKET     (WM_APP + 2)   /* new packet -> traffic view */
#define WM_APP_STATUS     (WM_APP + 3)   /* connection status change */
#define WM_APP_LOG        (WM_APP + 4)   /* log line */
#define WM_APP_MOCKHIT    (WM_APP + 5)   /* mock rule hit */

/* ---------- forward declarations ---------- */
typedef struct _Session Session;
typedef struct _PacketRec PacketRec;
typedef struct _MockRule MockRule;

/* ---------- configuration ---------- */
typedef struct {
    int  mode;            /* 0 = client, 1 = server */
    int  linkMode;        /* 0 = long, 1 = short */
    char remoteIp[64];
    int  remotePort;
    char localIp[64];
    int  localPort;
    char clientId[16];    /* 8 octets + nul */
    char sharedSecret[16];/* 15 octets + nul */
    int  loginMode;
    int  clientVersion;   /* e.g. 0x13 */
    int  serverVersion;
    int  verifyAuth;      /* server: verify client auth code */
    int  autoLogin;
    int  timeoutT;        /* seconds */
    int  retryN;
    int  keepaliveC;      /* seconds */
    int  windowW;
    int  bigEndian;       /* 1 default */
    int  autoLength;      /* recompute PacketLength when encoding */
    int  padZero;         /* pad octet strings with 0x00 */
    int  defaultStatus;
    int  recordPackets;
    int  showHex;
    int  showEnums;
    int  autoScroll;
    int  logLevel;        /* 0 info 1 warn 2 error 3 packet */
    char logFile[MAX_PATH];
} Config;

/* ---------- TLV ---------- */
typedef struct {
    WORD tag;
    WORD len;
    BYTE value[256];
} TLVVal;

/* ---------- field value (generic) ---------- */
typedef struct {
    int  index;                 /* index into MsgDef fields */
    DWORD u;                    /* integer value */
    char s[FIELD_BUF];          /* octet/text value (ACP bytes) */
    int  sLen;
} FieldVal;

/* ---------- runtime message ---------- */
typedef struct {
    DWORD reqId;
    DWORD seqId;
    int  fieldCount;
    FieldVal fields[MAX_FIELDS];
    TLVVal tlvs[MAX_TLV];
    int  tlvCount;
    BYTE *raw;                  /* captured raw bytes (owned) */
    int  rawLen;
} Msg;

/* ---------- session ---------- */
struct _Session {
    SOCKET sock;
    int    alive;
    int    loggedIn;
    char   peer[64];
    DWORD  userData;            /* client id or connection tag */
    DWORD  lastActiveTick;
    DWORD  lastSeq;
    DWORD  unacked;
    int    timeoutCount;
};

/* ---------- packet log record ---------- */
typedef enum { PDIR_SEND = 0, PDIR_RECV = 1, PDIR_ERR = 2 } PacketDir;

struct _PacketRec {    DWORD  id;
    DWORD  tick;
    char   timeStr[16];
    PacketDir dir;
    int    sessionIndex;
    DWORD  reqId;
    DWORD  seqId;
    int    len;
    int    status;
    char   summary[256];
    BYTE  *raw;
    int    rawLen;
    Msg    decoded;             /* decoded fields, raw pointer not owned here */
    int    hasDecode;
};

/* ---------- mock rule ---------- */
typedef enum {
    ACT_REPLY = 0, ACT_DROP, ACT_DELAY, ACT_TAMPER, ACT_DELIVER, ACT_CLOSE
} MockAction;

typedef struct {
    int  fieldIndex;            /* -1 = RequestID, -2 = SequenceID, -3 = any */
    int  op;                    /* 0 ==, 1 !=, 2 contains, 3 hex== */
    char value[128];
} MockCond;

struct _MockRule {
    int  enabled;
    char name[64];
    MockCond conds[MAX_RULE_CONDS];
    int  condCount;
    MockAction action;
    int  delayMs;
    DWORD replyReqId;
    int  replyStatus;
    char replyFields[512];      /* "Name=Value;Name=Value" template */
    char deliverText[256];
    char deliverStat[16];       /* DELIVRD etc */
    int  hitCount;
    int  priority;
};

/* ---------- global context ---------- */
typedef struct {
    HINSTANCE hInst;
    HWND hwndMain;
    HWND hwndTab;
    HWND hwndStatus;
    HWND hwndTree;              /* session panel */
    HWND hwndPages[8];
    int  curPage;
    int  curSession;

    Config cfg;
    Session sessions[MAX_SESSIONS];
    int  sessionCount;
    SOCKET listenSock;

    PacketRec packets[MAX_PACKETS];
    int  packetCount;
    DWORD nextPacketId;

    MockRule rules[MAX_RULES];
    int  ruleCount;

    DWORD nextSeq;
    int  networkReady;
    int  mockBusy;              /* guard re-entrant mock actions */

    /* log */
    char logLines[256][MAX_LOG_LINE];
    int  logCount;
    int  logHead;
} AppCtx;

extern AppCtx g_app;

/* ---------- helpers ---------- */
void AppInit(HINSTANCE hInst);
void AppLoadConfig(void);
void AppSaveConfig(void);
void Log(int level, const wchar_t *fmt, ...);
void LogA(int level, const char *fmt, ...);
void PostStatus(void);

/* UI page init, called by ui_main.c */
void UI_RegisterPages(void);
HWND UI_CreateConnectPage(HWND parent);
HWND UI_CreateComposePage(HWND parent);
HWND UI_CreateTrafficPage(HWND parent);
HWND UI_CreateMockPage(HWND parent);
HWND UI_CreateConfigPage(HWND parent);
HWND UI_CreateLogPage(HWND parent);

void UI_RefreshConnect(void);
void UI_RefreshTraffic(void);
void UI_RefreshMock(void);
void UI_RefreshConfig(void);
void UI_RefreshLog(void);
void UI_ShowPacketDetail(PacketRec *rec);

/* compose page -> get current message */
int  UI_ComposeGetMsg(Msg *msg);
void UI_ComposeSetStatusText(const wchar_t *text);
void UI_ComposeSetContent(const char *text);

/* traffic page -> add packet (called on recv/send) */
void Net_OnSend(Session *s, BYTE *data, int len, Msg *decoded);
void Net_OnRecv(Session *s, BYTE *data, int len, Msg *decoded);

#endif /* SMGP_APP_H */
