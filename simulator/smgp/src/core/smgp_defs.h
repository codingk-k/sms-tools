#ifndef SMGP_DEFS_H
#define SMGP_DEFS_H

#include "../app.h"

/* ---------- RequestID ---------- */
#define SMGP_LOGIN              0x00000001
#define SMGP_LOGIN_RESP         0x80000001
#define SMGP_SUBMIT             0x00000002
#define SMGP_SUBMIT_RESP        0x80000002
#define SMGP_DELIVER            0x00000003
#define SMGP_DELIVER_RESP       0x80000003
#define SMGP_ACTIVE_TEST        0x00000004
#define SMGP_ACTIVE_TEST_RESP   0x80000004
#define SMGP_FORWARD            0x00000005
#define SMGP_FORWARD_RESP       0x80000005
#define SMGP_EXIT               0x00000006
#define SMGP_EXIT_RESP          0x80000006
#define SMGP_QUERY              0x00000007
#define SMGP_QUERY_RESP         0x80000007
#define SMGP_QUERY_TE_ROUTE     0x00000008
#define SMGP_QUERY_TE_ROUTE_RESP 0x80000008
#define SMGP_QUERY_SP_ROUTE     0x00000009
#define SMGP_QUERY_SP_ROUTE_RESP 0x80000009
#define SMGP_PAYMENT_REQUEST    0x0000000A
#define SMGP_PAYMENT_REQUEST_RESP 0x8000000A
#define SMGP_PAYMENT_AFFIRM     0x0000000B
#define SMGP_PAYMENT_AFFIRM_RESP 0x8000000B
#define SMGP_QUERY_USERSTATE    0x0000000C
#define SMGP_QUERY_USERSTATE_RESP 0x8000000C
#define SMGP_GET_ALL_TE_ROUTE   0x0000000D
#define SMGP_GET_ALL_TE_ROUTE_RESP 0x8000000D
#define SMGP_GET_ALL_SP_ROUTE   0x0000000E
#define SMGP_GET_ALL_SP_ROUTE_RESP 0x8000000E
#define SMGP_UPDATE_TE_ROUTE    0x0000000F
#define SMGP_UPDATE_TE_ROUTE_RESP 0x8000000F
#define SMGP_UPDATE_SP_ROUTE    0x00000010
#define SMGP_UPDATE_SP_ROUTE_RESP 0x80000010
#define SMGP_PUSH_TE_ROUTE      0x00000011
#define SMGP_PUSH_TE_ROUTE_RESP 0x80000011
#define SMGP_PUSH_SP_ROUTE      0x00000012
#define SMGP_PUSH_SP_ROUTE_RESP 0x80000012

/* ---------- TLV tags (6.3.1) ---------- */
#define TLV_TP_PID            0x0001
#define TLV_TP_UDHI           0x0002
#define TLV_LINKID            0x0003
#define TLV_CHARGE_USERTYPE   0x0004
#define TLV_CHARGE_TERMTYPE   0x0005
#define TLV_CHARGE_TERMPSEUDO 0x0006
#define TLV_DEST_TERMTYPE     0x0007
#define TLV_DEST_TERMPSEUDO   0x0008
#define TLV_PKTOTAL           0x0009
#define TLV_PKNUMBER          0x000A
#define TLV_SUBMITMSGTYPE     0x000B
#define TLV_SPDEALRESULT      0x000C
#define TLV_SRC_TERMTYPE      0x000D
#define TLV_SRC_TERMPSEUDO    0x000E
#define TLV_NODESCOUNT        0x000F
#define TLV_MSGSRC            0x0010
#define TLV_SRCTYPE           0x0011
#define TLV_MSERVICEID        0x0012

/* ---------- Status code ---------- */
typedef struct { int code; const wchar_t *text; } StatusText;
static const StatusText g_statusText[] = {
    {0,  L"成功"},
    {1,  L"系统忙"},
    {2,  L"超过最大连接数"},
    {10, L"消息结构错"},
    {11, L"命令字错"},
    {12, L"序列号重复"},
    {20, L"IP地址错"},
    {21, L"认证错"},
    {22, L"版本太高"},
    {30, L"非法消息类型(MsgType)"},
    {31, L"非法优先级(Priority)"},
    {32, L"非法资费类型(FeeType)"},
    {33, L"非法资费代码(FeeCode)"},
    {34, L"非法短消息格式(MsgFormat)"},
    {35, L"非法时间格式"},
    {36, L"非法短消息长度(MsgLength)"},
    {37, L"有效期已过"},
    {38, L"非法查询类别(QueryType)"},
    {39, L"路由错误"},
    {40, L"非法包月费/封顶费(FixedFee)"},
    {41, L"非法更新类型(UpdateType)"},
    {42, L"非法路由编号(RouteId)"},
    {43, L"非法服务代码(ServiceId)"},
    {44, L"非法有效期(ValidTime)"},
    {45, L"非法定时发送时间(AtTime)"},
    {46, L"非法发送用户号码(SrcTermId)"},
    {47, L"非法接收用户号码(DestTermId)"},
    {48, L"非法计费用户号码(ChargeTermId)"},
    {49, L"非法SP服务代码(SPCode)"},
    {56, L"非法源网关代码(SrcGatewayID)"},
    {57, L"非法查询号码(QueryTermID)"},
    {58, L"没有匹配路由"},
    {59, L"非法SP类型(SPType)"},
    {60, L"非法上一条路由编号(LastRouteID)"},
    {61, L"非法路由类型(RouteType)"},
    {62, L"非法目标网关代码(DestGatewayID)"},
    {63, L"非法目标网关IP(DestGatewayIP)"},
    {64, L"非法目标网关端口(DestGatewayPort)"},
    {65, L"非法路由号码段(TermRangeID)"},
    {66, L"非法终端所属省代码(ProvinceCode)"},
    {67, L"非法用户类型(UserType)"},
    {68, L"本节点不支持路由更新"},
    {69, L"非法SP企业代码(SPID)"},
    {70, L"非法SP接入类型(SPAccessType)"},
    {71, L"路由信息更新失败"},
    {72, L"非法时间戳(Time)"},
    {73, L"非法业务代码(MServiceID)"},
    {-1, NULL}
};

/* ---------- delivery status ---------- */
typedef struct { const char *code; const wchar_t *text; } DelivStatus;
static const DelivStatus g_delivStatus[] = {
    {"DELIVRD", L"转发成功"},
    {"EXPIRED", L"超过有效期"},
    {"DELETED", L"已删除"},
    {"UNDELIV", L"不可转发"},
    {"ACCEPTD", L"已被最终用户接收"},
    {"UNKNOWN", L"未知状态"},
    {"REJECTD", L"被拒绝"},
    {NULL, NULL}
};

static const StatusText g_errText[] = {
    {0,   L"成功"},
    {1,   L"用户不能通信"},
    {2,   L"用户忙"},
    {3,   L"终端无此部件号"},
    {4,   L"非法用户"},
    {5,   L"用户在黑名单内"},
    {6,   L"系统错误"},
    {7,   L"用户内存满"},
    {8,   L"非信息终端"},
    {9,   L"数据错误"},
    {10,  L"数据丢失"},
    {999, L"未知错误"},
    {-1, NULL}
};

const wchar_t *Status_Text(int code);
const wchar_t *Err_Text(int code);
const wchar_t *Cmd_Name(DWORD reqId);

#endif /* SMGP_DEFS_H */
