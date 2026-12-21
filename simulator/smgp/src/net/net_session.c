#include "net_session.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"
#include "../mock/mock_engine.h"
#include <stdlib.h>

#define RECV_BUF  8192

typedef struct {
    BYTE buf[RECV_BUF];
    int  len;
} RecvBuf;
static RecvBuf g_recv[MAX_SESSIONS];

static int g_netReady = 0;

int Net_Init(void)
{
    WSADATA wsa;
    int r = WSAStartup(MAKEWORD(2, 2), &wsa);
    if (r != 0) return -1;
    g_netReady = 1;
    return 0;
}

void Net_Shutdown(void)
{
    Net_CloseAll();
    Net_StopServer();
    if (g_netReady) { WSACleanup(); g_netReady = 0; }
}

int Net_FindBySocket(SOCKET sock)
{
    int i;
    for (i = 0; i < MAX_SESSIONS; i++)
        if (g_app.sessions[i].alive && g_app.sessions[i].sock == sock) return i;
    return -1;
}

static int AllocSession(SOCKET sock, const char *peer)
{
    int i;
    for (i = 0; i < MAX_SESSIONS; i++) {
        if (!g_app.sessions[i].alive) {
            Session *s = &g_app.sessions[i];
            memset(s, 0, sizeof(*s));
            s->sock = sock;
            s->alive = 1;
            s->lastActiveTick = GetTickCount();
            strncpy(s->peer, peer ? peer : "", sizeof(s->peer) - 1);
            g_recv[i].len = 0;
            if (i + 1 > g_app.sessionCount) g_app.sessionCount = i + 1;
            return i;
        }
    }
    return -1;
}

int Net_ConnectClient(const char *ip, int port)
{
    SOCKET sock;
    struct sockaddr_in addr;
    int idx;
    char peer[80];

    if (!g_netReady) return -1;
    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return -1;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    addr.sin_addr.s_addr = inet_addr(ip);
    if (addr.sin_addr.s_addr == INADDR_NONE) {
        struct hostent *he = gethostbyname(ip);
        if (he) memcpy(&addr.sin_addr, he->h_addr_list[0], he->h_length);
    }

    _snprintf(peer, sizeof(peer), "%s:%d", ip, port);
    idx = AllocSession(sock, peer);
    if (idx < 0) { closesocket(sock); return -1; }

    if (WSAAsyncSelect(sock, g_app.hwndMain, WM_APP_SOCKET, FD_CONNECT | FD_READ | FD_CLOSE | FD_WRITE) == SOCKET_ERROR) {
        closesocket(sock);
        g_app.sessions[idx].alive = 0;
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err != WSAEWOULDBLOCK && err != WSAEINPROGRESS) {
            closesocket(sock);
            g_app.sessions[idx].alive = 0;
            LogA(2, "connect %s:%d failed, err=%d", ip, port, err);
            return -1;
        }
    }
    LogA(0, "正在连接 %s:%d ...", ip, port);
    PostStatus();
    return idx;
}

int Net_StartServer(const char *ip, int port)
{
    SOCKET sock;
    struct sockaddr_in addr;
    int one = 1;

    if (!g_netReady) return -1;
    if (g_app.listenSock != INVALID_SOCKET) Net_StopServer();

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return -1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char *)&one, sizeof(one));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    addr.sin_addr.s_addr = (ip && ip[0] && strcmp(ip, "0.0.0.0") != 0) ? inet_addr(ip) : htonl(INADDR_ANY);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        LogA(2, "bind %s:%d failed, err=%d", ip, port, WSAGetLastError());
        closesocket(sock);
        return -1;
    }
    if (listen(sock, 16) == SOCKET_ERROR) {
        closesocket(sock);
        return -1;
    }
    g_app.listenSock = sock;
    if (WSAAsyncSelect(sock, g_app.hwndMain, WM_APP_SOCKET, FD_ACCEPT) == SOCKET_ERROR) {
        closesocket(sock);
        g_app.listenSock = INVALID_SOCKET;
        return -1;
    }
    LogA(0, "开始监听 %s:%d", ip, port);
    PostStatus();
    return 0;
}

void Net_StopServer(void)
{
    if (g_app.listenSock != INVALID_SOCKET) {
        WSAAsyncSelect(g_app.listenSock, g_app.hwndMain, 0, 0);
        closesocket(g_app.listenSock);
        g_app.listenSock = INVALID_SOCKET;
        LogA(0, "停止监听");
        PostStatus();
    }
}

int Net_Send(int sessionIndex, const BYTE *data, int len)
{
    Session *s;
    int n;
    if (sessionIndex < 0 || sessionIndex >= MAX_SESSIONS) return -1;
    s = &g_app.sessions[sessionIndex];
    if (!s->alive) return -1;
    n = send(s->sock, (const char *)data, len, 0);
    if (n == SOCKET_ERROR) {
        LogA(2, "send failed on session %d, err=%d", sessionIndex, WSAGetLastError());
        Net_CloseSession(sessionIndex);
        return -1;
    }
    s->lastActiveTick = GetTickCount();
    return n;
}

int Net_SendMsg(int sessionIndex, const Msg *msg, const MsgDef *md)
{
    BYTE buf[65536];
    int len;
    if (!msg || !md) return -1;
    len = Codec_Encode(msg, md, buf, sizeof(buf), g_app.cfg.bigEndian, g_app.cfg.padZero, g_app.cfg.autoLength);
    if (len < 12) return -1;
    return Net_Send(sessionIndex, buf, len);
}

void Net_CloseSession(int sessionIndex)
{
    Session *s;
    if (sessionIndex < 0 || sessionIndex >= MAX_SESSIONS) return;
    s = &g_app.sessions[sessionIndex];
    if (!s->alive) return;
    WSAAsyncSelect(s->sock, g_app.hwndMain, 0, 0);
    closesocket(s->sock);
    s->alive = 0;
    s->loggedIn = 0;
    g_recv[sessionIndex].len = 0;
    LogA(0, "会话 %d 已关闭 (%s)", sessionIndex, s->peer);
    PostStatus();
}

void Net_CloseAll(void)
{
    int i;
    for (i = 0; i < MAX_SESSIONS; i++)
        if (g_app.sessions[i].alive) Net_CloseSession(i);
}

/* ---------- process one complete packet ---------- */
static void ProcessPacket(int idx, BYTE *pkt, int len)
{
    Session *s = &g_app.sessions[idx];
    Msg decoded;
    int ok;

    /* log raw packet */
    memset(&decoded, 0, sizeof(decoded));
    ok = Codec_Decode(pkt, len, &decoded, g_app.cfg.bigEndian);

    s->lastActiveTick = GetTickCount();
    s->lastSeq = decoded.seqId;

    Net_OnRecv(s, pkt, len, ok ? &decoded : NULL);

    /* mock engine may produce a response */
    if (ok) Mock_Apply(idx, s, &decoded);

    if (decoded.raw) { free(decoded.raw); decoded.raw = NULL; }
}

static void ProcessRecvBuffer(int idx)
{
    RecvBuf *rb = &g_recv[idx];
    int big = g_app.cfg.bigEndian;
    while (rb->len >= 12) {
        DWORD declared = ReadU32(rb->buf, big);
        if (declared < 12 || declared > RECV_BUF) {
            /* invalid length: drop one byte to resync */
            memmove(rb->buf, rb->buf + 1, rb->len - 1);
            rb->len--;
            continue;
        }
        if ((int)declared > rb->len) break; /* wait for more data */
        ProcessPacket(idx, rb->buf, (int)declared);
        memmove(rb->buf, rb->buf + declared, rb->len - declared);
        rb->len -= (int)declared;
    }
}

void Net_OnSocketEvent(SOCKET sock, WPARAM wParam, LPARAM lParam)
{
    int evt = WSAGETSELECTEVENT(lParam);
    int err = WSAGETSELECTERROR(lParam);
    int idx = Net_FindBySocket(sock);

    if (sock == g_app.listenSock) {
        if (evt == FD_ACCEPT && !err) {
            SOCKET cs;
            struct sockaddr_in ca;
            int cl = sizeof(ca);
            char peer[80];
            while ((cs = accept(sock, (struct sockaddr *)&ca, &cl)) != INVALID_SOCKET) {
                int ci;
                _snprintf(peer, sizeof(peer), "%s:%d", inet_ntoa(ca.sin_addr), ntohs(ca.sin_port));
                ci = AllocSession(cs, peer);
                if (ci < 0) { closesocket(cs); continue; }
                if (WSAAsyncSelect(cs, g_app.hwndMain, WM_APP_SOCKET, FD_READ | FD_CLOSE | FD_WRITE) == SOCKET_ERROR) {
                    closesocket(cs); g_app.sessions[ci].alive = 0; continue;
                }
                LogA(0, "客户端接入 [%d] %s", ci, peer);
            }
        }
        return;
    }

    if (idx < 0) return;

    if (err) {
        LogA(2, "会话 %d 网络错误 event=%d err=%d", idx, evt, err);
        Net_CloseSession(idx);
        return;
    }

    switch (evt) {
    case FD_CONNECT: {
        Session *s = &g_app.sessions[idx];
        s->lastActiveTick = GetTickCount();
        LogA(0, "连接成功 [%d] %s", idx, s->peer);
        if (g_app.cfg.mode == 0 && g_app.cfg.autoLogin) Net_SendLogin(idx);
        PostStatus();
        break;
    }
    case FD_READ: {
        char tmp[RECV_BUF];
        int n = recv(sock, tmp, sizeof(tmp), 0);
        if (n > 0) {
            RecvBuf *rb = &g_recv[idx];
            if (rb->len + n <= RECV_BUF) {
                memcpy(rb->buf + rb->len, tmp, n);
                rb->len += n;
                ProcessRecvBuffer(idx);
            } else {
                rb->len = 0;
                LogA(2, "会话 %d 接收缓冲溢出", idx);
            }
        } else if (n == 0) {
            Net_CloseSession(idx);
        }
        break;
    }
    case FD_CLOSE:
        LogA(1, "会话 %d 被对端关闭", idx);
        Net_CloseSession(idx);
        break;
    default: break;
    }
}

void Net_OnTimer(void)
{
    int i;
    DWORD now = GetTickCount();
    /* server/client: keepalive on long connections */
    for (i = 0; i < MAX_SESSIONS; i++) {
        Session *s = &g_app.sessions[i];
        if (!s->alive) continue;
        if (g_app.cfg.linkMode == 0 && g_app.cfg.keepaliveC > 0 &&
            now - s->lastActiveTick > (DWORD)g_app.cfg.keepaliveC * 1000) {
            Msg m;
            const MsgDef *md = MsgDef_ByReqId(SMGP_ACTIVE_TEST);
            Codec_InitMsg(&m, md, ++g_app.nextSeq, &g_app.cfg);
            if (Net_SendMsg(i, &m, md) >= 0) {
                Net_OnSend(s, NULL, 0, &m);
                LogA(0, "会话 %d 发送链路检测 Seq=%lu", i, m.seqId);
            }
            s->lastActiveTick = now;
        }
    }
}

int Net_SendLogin(int sessionIndex)
{
    Msg m;
    const MsgDef *md = MsgDef_ByReqId(SMGP_LOGIN);
    DWORD ts = Auth_MakeTimestamp();
    int i;
    if (!md) return -1;
    Codec_InitMsg(&m, md, ++g_app.nextSeq, &g_app.cfg);
    for (i = 0; i < md->fieldCount; i++) {
        if (strcmp(md->fields[i].name, "TimeStamp") == 0) m.fields[i].u = ts;
        else if (strcmp(md->fields[i].name, "AuthenticatorClient") == 0) {
            BYTE auth[16];
            Auth_Client(&g_app.cfg, ts, auth);
            memcpy(m.fields[i].s, auth, 16);
            m.fields[i].sLen = 16;
        }
    }
    {
        BYTE buf[65536];
        int len = Codec_Encode(&m, md, buf, sizeof(buf), g_app.cfg.bigEndian, g_app.cfg.padZero, g_app.cfg.autoLength);
        if (len < 12) return -1;
        if (Net_Send(sessionIndex, buf, len) < 0) return -1;
        Net_OnSend(&g_app.sessions[sessionIndex], buf, len, &m);
        LogA(0, "发送 Login Seq=%lu", m.seqId);
    }
    return 0;
}
