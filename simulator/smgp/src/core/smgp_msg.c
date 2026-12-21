#include "smgp_msg.h"

const wchar_t *Status_Text(int code)
{
    int i;
    for (i = 0; g_statusText[i].text; i++)
        if (g_statusText[i].code == code) return g_statusText[i].text;
    return L"未知状态";
}

const wchar_t *Err_Text(int code)
{
    int i;
    for (i = 0; g_errText[i].text; i++)
        if (g_errText[i].code == code) return g_errText[i].text;
    return L"未知错误";
}

const wchar_t *Cmd_Name(DWORD reqId)
{
    const MsgDef *md = MsgDef_ByReqId(reqId);
    if (md) return md->label;
    if (reqId & 0x80000000) return L"未知应答";
    return L"未知命令";
}

const MsgDef *MsgDef_ByReqId(DWORD reqId)
{
    int i;
    for (i = 0; i < (int)MSG_DEF_COUNT; i++)
        if (g_msgDefs[i].reqId == reqId) return &g_msgDefs[i];
    return NULL;
}

int MsgDef_LookupIndex(DWORD reqId)
{
    int i;
    for (i = 0; i < (int)MSG_DEF_COUNT; i++)
        if (g_msgDefs[i].reqId == reqId) return i;
    return -1;
}

const MsgDef *MsgDef_ByIndex(int idx)
{
    if (idx < 0 || idx >= (int)MSG_DEF_COUNT) return NULL;
    return &g_msgDefs[idx];
}

const MsgDef *MsgDef_ByName(const char *name)
{
    int i;
    if (!name) return NULL;
    for (i = 0; i < (int)MSG_DEF_COUNT; i++)
        if (_stricmp(g_msgDefs[i].name, name) == 0) return &g_msgDefs[i];
    return NULL;
}

const TlvMeta *TlvMeta_ByTag(WORD tag)
{
    int i;
    for (i = 0; i < (int)TLV_META_COUNT; i++)
        if (g_tlvMeta[i].tag == tag) return &g_tlvMeta[i];
    return NULL;
}
