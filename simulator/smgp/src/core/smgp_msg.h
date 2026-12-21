#ifndef SMGP_MSG_H
#define SMGP_MSG_H

#include "smgp_defs.h"

/* field types */
typedef enum {
    FT_INT = 0,       /* fixed 1/2/4 byte unsigned integer */
    FT_OCTET,         /* fixed-length octet string, right padded */
    FT_VARBYTES,      /* length given by a preceding field (MsgLength) */
    FT_DESTLIST,      /* count field + repeated 21-byte numbers */
    FT_TLV            /* optional TLV region (handled separately) */
} FieldType;

/* enum value -> label (for option display) */
typedef struct { DWORD v; const wchar_t *label; } EnumItem;

/* field descriptor */
typedef struct {
    const char *name;         /* ascii identifier used in rules/templates */
    const wchar_t *label;     /* Chinese label for UI */
    FieldType type;
    int len;                  /* FT_INT/FT_OCTET fixed length; FT_VARBYTES max */
    int countField;           /* index of count/length field (FT_VARBYTES/FT_DESTLIST) */
    int itemLen;              /* FT_DESTLIST item length (21) */
    const EnumItem *enums;    /* optional enum list */
    int optional;             /* 1 = optional body field */
} FieldDef;

/* message descriptor */
typedef struct {
    DWORD reqId;
    const char *name;
    const wchar_t *label;
    DWORD respId;
    int  hasTlv;
    int  fieldCount;
    const FieldDef *fields;
} MsgDef;

/* enum tables */
static const EnumItem ENUM_LOGINMODE[] = {
    {0, L"0 发送模式"}, {1, L"1 接收模式"}, {2, L"2 收发模式"}, {0xFFFFFFFF, NULL}
};
static const EnumItem ENUM_MSGTYPE[] = {
    {0, L"0 MO(终端->SP)"}, {6, L"6 MT(SP->终端)"}, {7, L"7 点对点"}, {0xFFFFFFFF, NULL}
};
static const EnumItem ENUM_NEEDREPORT[] = {
    {0, L"0 不要状态报告"}, {1, L"1 要状态报告"}, {0xFFFFFFFF, NULL}
};
static const EnumItem ENUM_PRIORITY[] = {
    {0, L"0 低"}, {1, L"1 中"}, {2, L"2 高"}, {3, L"3 最高"}, {0xFFFFFFFF, NULL}
};
static const EnumItem ENUM_MSGFORMAT[] = {
    {0, L"0 ASCII/GBK"}, {4, L"4 中文短消息"}, {8, L"8 UCS2"}, {15, L"15 保留"}, {0xFFFFFFFF, NULL}
};
static const EnumItem ENUM_ISREPORT[] = {
    {0, L"0 普通短信"}, {1, L"1 状态报告"}, {0xFFFFFFFF, NULL}
};
static const EnumItem ENUM_QUERYTYPE[] = {
    {0, L"0 按时间"}, {1, L"1 按业务类型"}, {0xFFFFFFFF, NULL}
};

/* ---------- Login ---------- */
static const FieldDef F_LOGIN[] = {
    {"ClientID",           L"客户端账号",        FT_OCTET, 8,  0, 0, NULL, 0},
    {"AuthenticatorClient",L"客户端认证码",      FT_OCTET, 16, 0, 0, NULL, 0},
    {"LoginMode",          L"登录模式",          FT_INT,   1,  0, 0, ENUM_LOGINMODE, 0},
    {"TimeStamp",          L"时间戳",            FT_INT,   4,  0, 0, NULL, 0},
    {"ClientVersion",      L"客户端版本",        FT_INT,   1,  0, 0, NULL, 1},
};
/* ---------- Login_Resp ---------- */
static const FieldDef F_LOGIN_RESP[] = {
    {"Status",             L"结果码",            FT_INT,   4,  0, 0, NULL, 0},
    {"AuthenticatorServer",L"服务端认证码",      FT_OCTET, 16, 0, 0, NULL, 0},
    {"ServerVersion",      L"服务端版本",        FT_INT,   1,  0, 0, NULL, 1},
};
/* ---------- Submit ---------- */
static const FieldDef F_SUBMIT[] = {
    {"MsgType",            L"消息类型",          FT_INT,   1,  0, 0, ENUM_MSGTYPE, 0},
    {"NeedReport",         L"需要状态报告",      FT_INT,   1,  0, 0, ENUM_NEEDREPORT, 0},
    {"Priority",           L"优先级",            FT_INT,   1,  0, 0, ENUM_PRIORITY, 0},
    {"ServiceID",          L"业务代码",          FT_OCTET, 10, 0, 0, NULL, 0},
    {"FeeType",            L"收费类型",          FT_OCTET, 2,  0, 0, NULL, 0},
    {"FeeCode",            L"资费代码",          FT_OCTET, 6,  0, 0, NULL, 0},
    {"FixedFee",           L"包月费/封顶费",     FT_OCTET, 6,  0, 0, NULL, 0},
    {"MsgFormat",          L"短消息格式",        FT_INT,   1,  0, 0, ENUM_MSGFORMAT, 0},
    {"ValidTime",          L"有效时间",          FT_OCTET, 17, 0, 0, NULL, 0},
    {"AtTime",             L"定时发送时间",      FT_OCTET, 17, 0, 0, NULL, 0},
    {"SrcTermID",          L"发送方号码",        FT_OCTET, 21, 0, 0, NULL, 0},
    {"ChargeTermID",       L"计费用户号码",      FT_OCTET, 21, 0, 0, NULL, 0},
    {"DestTermIDCount",    L"接收号码个数",      FT_INT,   1,  0, 0, NULL, 0},
    {"DestTermID",         L"接收号码列表",      FT_DESTLIST, 21, 12, 21, NULL, 0},
    {"MsgLength",          L"短消息长度",        FT_INT,   1,  0, 0, NULL, 0},
    {"MsgContent",         L"短消息内容",        FT_VARBYTES, 255, 14, 0, NULL, 0},
    {"Reserve",            L"保留",              FT_OCTET, 8,  0, 0, NULL, 0},
};
/* ---------- Submit_Resp ---------- */
static const FieldDef F_SUBMIT_RESP[] = {
    {"MsgID",              L"短消息流水号",      FT_OCTET, 10, 0, 0, NULL, 0},
    {"Status",             L"结果码",            FT_INT,   4,  0, 0, NULL, 0},
};
/* ---------- Deliver ---------- */
static const FieldDef F_DELIVER[] = {
    {"MsgID",              L"短消息流水号",      FT_OCTET, 10, 0, 0, NULL, 0},
    {"IsReport",           L"是否状态报告",      FT_INT,   1,  0, 0, ENUM_ISREPORT, 0},
    {"MsgFormat",          L"短消息格式",        FT_INT,   1,  0, 0, ENUM_MSGFORMAT, 0},
    {"RecvTime",           L"接收时间",          FT_OCTET, 14, 0, 0, NULL, 0},
    {"SrcTermID",          L"发送方号码",        FT_OCTET, 21, 0, 0, NULL, 0},
    {"DestTermID",         L"接收方号码",        FT_OCTET, 21, 0, 0, NULL, 0},
    {"MsgLength",          L"短消息长度",        FT_INT,   1,  0, 0, NULL, 0},
    {"MsgContent",         L"短消息内容",        FT_VARBYTES, 255, 6, 0, NULL, 0},
    {"Reserve",            L"保留",              FT_OCTET, 8,  0, 0, NULL, 0},
};
/* ---------- Deliver_Resp ---------- */
static const FieldDef F_DELIVER_RESP[] = {
    {"MsgID",              L"短消息流水号",      FT_OCTET, 10, 0, 0, NULL, 0},
    {"Status",             L"结果码",            FT_INT,   4,  0, 0, NULL, 0},
};
/* ---------- Query ---------- */
static const FieldDef F_QUERY[] = {
    {"QueryTime",          L"查询时间",          FT_OCTET, 8,  0, 0, NULL, 0},
    {"QueryType",          L"查询类别",          FT_INT,   1,  0, 0, ENUM_QUERYTYPE, 0},
    {"QueryCode",          L"查询码",            FT_OCTET, 10, 0, 0, NULL, 0},
};
/* ---------- Query_Resp ---------- */
static const FieldDef F_QUERY_RESP[] = {
    {"QueryTime",          L"查询时间",          FT_OCTET, 8,  0, 0, NULL, 0},
    {"QueryType",          L"查询类别",          FT_INT,   1,  0, 0, NULL, 0},
    {"QueryCode",          L"查询码",            FT_OCTET, 10, 0, 0, NULL, 0},
    {"MT_TLMsg",           L"接收短消息总数",    FT_INT,   4,  0, 0, NULL, 0},
    {"MT_Tlusr",           L"接收用户总数",      FT_INT,   4,  0, 0, NULL, 0},
    {"MT_Scs",             L"成功转发数量",      FT_INT,   4,  0, 0, NULL, 0},
    {"MT_WT",              L"待转发数量",        FT_INT,   4,  0, 0, NULL, 0},
    {"MT_FL",              L"转发失败数量",      FT_INT,   4,  0, 0, NULL, 0},
    {"MO_Scs",             L"成功送达数量",      FT_INT,   4,  0, 0, NULL, 0},
    {"MO_WT",              L"待送达数量",        FT_INT,   4,  0, 0, NULL, 0},
    {"MO_FL",              L"送达失败数量",      FT_INT,   4,  0, 0, NULL, 0},
    {"Reverse",            L"保留",              FT_OCTET, 8,  0, 0, NULL, 0},
};

#define DEF_COUNT(a) (sizeof(a)/sizeof((a)[0]))

static const MsgDef g_msgDefs[] = {
    {SMGP_LOGIN,           "Login",        L"登录",            SMGP_LOGIN_RESP,       0, DEF_COUNT(F_LOGIN),        F_LOGIN},
    {SMGP_LOGIN_RESP,      "Login_Resp",   L"登录应答",        SMGP_LOGIN,            0, DEF_COUNT(F_LOGIN_RESP),   F_LOGIN_RESP},
    {SMGP_SUBMIT,          "Submit",       L"提交短信",        SMGP_SUBMIT_RESP,      1, DEF_COUNT(F_SUBMIT),       F_SUBMIT},
    {SMGP_SUBMIT_RESP,     "Submit_Resp",  L"提交应答",        SMGP_SUBMIT,           0, DEF_COUNT(F_SUBMIT_RESP),  F_SUBMIT_RESP},
    {SMGP_DELIVER,         "Deliver",      L"下发短信",        SMGP_DELIVER_RESP,     1, DEF_COUNT(F_DELIVER),      F_DELIVER},
    {SMGP_DELIVER_RESP,    "Deliver_Resp", L"下发应答",        SMGP_DELIVER,          0, DEF_COUNT(F_DELIVER_RESP),  F_DELIVER_RESP},
    {SMGP_ACTIVE_TEST,     "Active_Test",  L"链路检测",        SMGP_ACTIVE_TEST_RESP, 0, 0, NULL},
    {SMGP_ACTIVE_TEST_RESP,"Active_Test_Resp",L"链路检测应答", SMGP_ACTIVE_TEST,      0, 0, NULL},
    {SMGP_FORWARD,         "Forward",      L"短消息前转",      SMGP_FORWARD_RESP,     1, 0, NULL},
    {SMGP_FORWARD_RESP,    "Forward_Resp", L"前转应答",        SMGP_FORWARD,          0, 0, NULL},
    {SMGP_EXIT,            "Exit",         L"退出请求",        SMGP_EXIT_RESP,        0, 0, NULL},
    {SMGP_EXIT_RESP,       "Exit_Resp",    L"退出应答",        SMGP_EXIT,             0, 0, NULL},
    {SMGP_QUERY,           "Query",        L"统计查询",        SMGP_QUERY_RESP,       0, DEF_COUNT(F_QUERY),        F_QUERY},
    {SMGP_QUERY_RESP,      "Query_Resp",   L"查询应答",        SMGP_QUERY,            0, DEF_COUNT(F_QUERY_RESP),   F_QUERY_RESP},
};
#define MSG_DEF_COUNT (sizeof(g_msgDefs)/sizeof(g_msgDefs[0]))

const MsgDef *MsgDef_ByReqId(DWORD reqId);
const MsgDef *MsgDef_ByName(const char *name);
const MsgDef *MsgDef_ByIndex(int idx);
int MsgDef_LookupIndex(DWORD reqId);

/* TLV metadata */
typedef struct { WORD tag; const char *name; const wchar_t *label; int defaultLen; } TlvMeta;
static const TlvMeta g_tlvMeta[] = {
    {TLV_TP_PID,           "TP_pid",           L"TP_pid",           1},
    {TLV_TP_UDHI,          "TP_udhi",          L"TP_udhi",          1},
    {TLV_LINKID,           "LinkID",           L"交易标识",         20},
    {TLV_CHARGE_USERTYPE,  "ChargeUserType",   L"计费用户类型",     1},
    {TLV_CHARGE_TERMTYPE,  "ChargeTermType",   L"计费号码类型",     1},
    {TLV_CHARGE_TERMPSEUDO,"ChargeTermPseudo", L"计费用户伪码",     21},
    {TLV_DEST_TERMTYPE,    "DestTermType",     L"接收方号码类型",   1},
    {TLV_DEST_TERMPSEUDO,  "DestTermPseudo",   L"接收方伪码",       21},
    {TLV_PKTOTAL,          "PkTotal",          L"长短信总数",       1},
    {TLV_PKNUMBER,         "PkNumber",         L"长短信序号",       1},
    {TLV_SUBMITMSGTYPE,    "SubmitMsgType",    L"SP消息类型",       1},
    {TLV_SPDEALRESULT,     "SPDealResult",     L"SP处理结果",       4},
    {TLV_SRC_TERMTYPE,     "SrcTermType",      L"发送方号码类型",   1},
    {TLV_SRC_TERMPSEUDO,   "SrcTermPseudo",    L"发送方伪码",       21},
    {TLV_NODESCOUNT,       "NodesCount",       L"节点数",           1},
    {TLV_MSGSRC,           "MsgSrc",           L"消息来源",         6},
    {TLV_SRCTYPE,          "SrcType",          L"来源类型",         1},
    {TLV_MSERVICEID,       "MServiceID",       L"业务代码",         10},
};
#define TLV_META_COUNT (sizeof(g_tlvMeta)/sizeof(g_tlvMeta[0]))
const TlvMeta *TlvMeta_ByTag(WORD tag);

#endif /* SMGP_MSG_H */
