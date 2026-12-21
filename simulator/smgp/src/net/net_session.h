#ifndef SMGP_NET_SESSION_H
#define SMGP_NET_SESSION_H

#include "../app.h"
#include "../core/smgp_msg.h"

int  Net_Init(void);
void Net_Shutdown(void);

/* client: connect to remote; returns session index or -1 */
int  Net_ConnectClient(const char *ip, int port);
/* server: start listening; returns 0 on success */
int  Net_StartServer(const char *ip, int port);
void Net_StopServer(void);

/* send raw bytes on a session; returns 0 on success */
int  Net_Send(int sessionIndex, const BYTE *data, int len);
/* send a Msg (encoded) */
int  Net_SendMsg(int sessionIndex, const Msg *msg, const MsgDef *md);
/* close a session */
void Net_CloseSession(int sessionIndex);
void Net_CloseAll(void);

/* handle WSAAsyncSelect event (called from main window proc) */
void Net_OnSocketEvent(SOCKET sock, WPARAM wParam, LPARAM lParam);

/* timers: keepalive + timeout */
void Net_OnTimer(void);

/* find session by socket */
int  Net_FindBySocket(SOCKET sock);

/* client convenience: build & send login using config */
int  Net_SendLogin(int sessionIndex);

#endif /* SMGP_NET_SESSION_H */
