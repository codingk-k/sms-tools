#include "mock_engine.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"
#include "../net/net_session.h"
#include <stdlib.h>

static const char *IniPath(void) { return "smgp_mock.ini"; }
static int g_busy = 0;

const char *Mock_FieldName(int fieldIndex)
{
    switch (fieldIndex) {
    case -1: return "RequestID";
    case -2: return "SequenceID";
    case -3: return "Any";
    default: {
        const MsgDef *md = MsgDef_ByReqId(0);
        (void)md;
        return "Field";
    }
    }
}

void Mock_Save(void)
{
    int i, j;
    char sec[32], key[64], val[512];
    WritePrivateProfileStringA("Mock", "Count", NULL, IniPath());
    _snprintf(val, sizeof(val), "%d", g_app.ruleCount);
    WritePrivateProfileStringA("Mock", "Count", val, IniPath());
    for (i = 0; i < g_app.ruleCount; i++) {
        MockRule *r = &g_app.rules[i];
        _snprintf(sec, sizeof(sec), "R%d", i);
        WritePrivateProfileStringA(sec, "Name", r->name, IniPath());
        _snprintf(val, sizeof(val), "%d", r->enabled); WritePrivateProfileStringA(sec, "Enabled", val, IniPath());
        _snprintf(val, sizeof(val), "%d", r->condCount); WritePrivateProfileStringA(sec, "CondCount", val, IniPath());
        for (j = 0; j < r->condCount; j++) {
            _snprintf(key, sizeof(key), "C%d_Field", j);
            _snprintf(val, sizeof(val), "%d", r->conds[j].fieldIndex); WritePrivateProfileStringA(sec, key, val, IniPath());
            _snprintf(key, sizeof(key), "C%d_Op", j);
            _snprintf(val, sizeof(val), "%d", r->conds[j].op); WritePrivateProfileStringA(sec, key, val, IniPath());
            _snprintf(key, sizeof(key), "C%d_Value", j);
            WritePrivateProfileStringA(sec, key, r->conds[j].value, IniPath());
        }
        _snprintf(val, sizeof(val), "%d", (int)r->action); WritePrivateProfileStringA(sec, "Action", val, IniPath());
        _snprintf(val, sizeof(val), "%d", r->delayMs); WritePrivateProfileStringA(sec, "Delay", val, IniPath());
        _snprintf(val, sizeof(val), "%lu", r->replyReqId); WritePrivateProfileStringA(sec, "ReplyReqId", val, IniPath());
        _snprintf(val, sizeof(val), "%d", r->replyStatus); WritePrivateProfileStringA(sec, "ReplyStatus", val, IniPath());
        WritePrivateProfileStringA(sec, "ReplyFields", r->replyFields, IniPath());
        WritePrivateProfileStringA(sec, "DeliverText", r->deliverText, IniPath());
        WritePrivateProfileStringA(sec, "DeliverStat", r->deliverStat, IniPath());
        _snprintf(val, sizeof(val), "%d", r->priority); WritePrivateProfileStringA(sec, "Priority", val, IniPath());
    }
}

void Mock_Load(void)
{
    int i, j, count;
    char sec[32], key[64], val[512];
    count = GetPrivateProfileIntA("Mock", "Count", 0, IniPath());
    if (count <= 0) { Mock_ResetDefaults(); return; }
    if (count > MAX_RULES) count = MAX_RULES;
    g_app.ruleCount = count;
    for (i = 0; i < count; i++) {
        MockRule *r = &g_app.rules[i];
        memset(r, 0, sizeof(*r));
        _snprintf(sec, sizeof(sec), "R%d", i);
        GetPrivateProfileStringA(sec, "Name", "Rule", r->name, sizeof(r->name), IniPath());
        r->enabled = GetPrivateProfileIntA(sec, "Enabled", 1, IniPath());
        r->condCount = GetPrivateProfileIntA(sec, "CondCount", 0, IniPath());
        if (r->condCount > MAX_RULE_CONDS) r->condCount = MAX_RULE_CONDS;
        for (j = 0; j < r->condCount; j++) {
            _snprintf(key, sizeof(key), "C%d_Field", j);
            r->conds[j].fieldIndex = GetPrivateProfileIntA(sec, key, -1, IniPath());
            _snprintf(key, sizeof(key), "C%d_Op", j);
            r->conds[j].op = GetPrivateProfileIntA(sec, key, 0, IniPath());
            _snprintf(key, sizeof(key), "C%d_Value", j);
            GetPrivateProfileStringA(sec, key, "", r->conds[j].value, sizeof(r->conds[j].value), IniPath());
        }
        r->action = (MockAction)GetPrivateProfileIntA(sec, "Action", 0, IniPath());
        r->delayMs = GetPrivateProfileIntA(sec, "Delay", 0, IniPath());
        r->replyReqId = (DWORD)GetPrivateProfileIntA(sec, "ReplyReqId", 0, IniPath());
        r->replyStatus = GetPrivateProfileIntA(sec, "ReplyStatus", 0, IniPath());
        GetPrivateProfileStringA(sec, "ReplyFields", "", r->replyFields, sizeof(r->replyFields), IniPath());
        GetPrivateProfileStringA(sec, "DeliverText", "", r->deliverText, sizeof(r->deliverText), IniPath());
        GetPrivateProfileStringA(sec, "DeliverStat", "DELIVRD", r->deliverStat, sizeof(r->deliverStat), IniPath());
        r->priority = GetPrivateProfileIntA(sec, "Priority", i, IniPath());
    }
}

static void SetRule(MockRule *r, const char *name, int enabled,
                    int fieldIdx, int op, const char *val,
                    MockAction act, DWORD replyId, int status, const char *fields,
                    const char *text, const char *stat, int delay)
{
    memset(r, 0, sizeof(*r));
    strncpy(r->name, name, sizeof(r->name) - 1);
    r->enabled = enabled;
    r->condCount = 1;
    r->conds[0].fieldIndex = fieldIdx;
    r->conds[0].op = op;
    strncpy(r->conds[0].value, val, sizeof(r->conds[0].value) - 1);
    r->action = act;
    r->replyReqId = replyId;
    r->replyStatus = status;
    strncpy(r->replyFields, fields, sizeof(r->replyFields) - 1);
    strncpy(r->deliverText, text, sizeof(r->deliverText) - 1);
    strncpy(r->deliverStat, stat, sizeof(r->deliverStat) - 1);
    r->delayMs = delay;
}

void Mock_ResetDefaults(void)
{
    int i = 0;
    g_app.ruleCount = 0;
    SetRule(&g_app.rules[i++], "登录成功", 1, -1, 0, "0x00000001", ACT_REPLY, 0, 0, "Status=0", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "鉴权失败(Status=21)", 1, -1, 0, "0x00000001", ACT_REPLY, 0, 21, "Status=21", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "版本过高(Status=22)", 0, -1, 0, "0x00000001", ACT_REPLY, 0, 22, "Status=22", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "系统忙(Status=1)", 0, -1, 0, "0x00000001", ACT_REPLY, 0, 1, "Status=1", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "Submit成功", 1, -1, 0, "0x00000002", ACT_REPLY, 0, 0, "Status=0;MsgID=A1B2C3D4E5", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "Submit非法MsgType(30)", 0, -1, 0, "0x00000002", ACT_REPLY, 0, 30, "Status=30", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "ActiveTest正常", 1, -1, 0, "0x00000004", ACT_REPLY, 0, 0, "", "", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "延迟5秒应答", 0, -1, 0, "0x00000002", ACT_DELAY, 0, 0, "Status=0", "", "DELIVRD", 5000);
    SetRule(&g_app.rules[i++], "主动下发文本短信", 1, -2, 0, "every:3", ACT_DELIVER, 0, 0, "", "你好，这是一条测试短信", "DELIVRD", 0);
    SetRule(&g_app.rules[i++], "异常断链", 0, 14, 2, "QUIT", ACT_CLOSE, 0, 0, "", "", "DELIVRD", 0);
    for (i = 0; i < g_app.ruleCount; i++) g_app.rules[i].priority = i;
}

int Mock_AddRule(void)
{
    MockRule *r;
    if (g_app.ruleCount >= MAX_RULES) return -1;
    r = &g_app.rules[g_app.ruleCount];
    memset(r, 0, sizeof(*r));
    strncpy(r->name, "新规则", sizeof(r->name) - 1);
    r->enabled = 1;
    r->action = ACT_REPLY;
    r->replyStatus = 0;
    strncpy(r->deliverStat, "DELIVRD", sizeof(r->deliverStat) - 1);
    r->priority = g_app.ruleCount;
    return g_app.ruleCount++;
}

void Mock_DeleteRule(int idx)
{
    int i;
    if (idx < 0 || idx >= g_app.ruleCount) return;
    for (i = idx; i < g_app.ruleCount - 1; i++)
        g_app.rules[i] = g_app.rules[i + 1];
    g_app.ruleCount--;
}

void Mock_Move(int idx, int delta)
{
    MockRule tmp;
    int j = idx + delta;
    if (idx < 0 || idx >= g_app.ruleCount || j < 0 || j >= g_app.ruleCount) return;
    tmp = g_app.rules[idx];
    g_app.rules[idx] = g_app.rules[j];
    g_app.rules[j] = tmp;
}

static int fv_slen(Msg *msg, int idx)
{
    return msg->fields[idx].sLen > 0 ? msg->fields[idx].sLen : (int)strlen(msg->fields[idx].s);
}

static int CondMatch(MockCond *c, Session *s, Msg *msg)
{
    char actual[256], expect[128];
    DWORD num = 0;
    int ok = 0;
    const MsgDef *md = MsgDef_ByReqId(msg->reqId);

    strncpy(expect, c->value, sizeof(expect) - 1); expect[sizeof(expect)-1] = 0;
    TrimRight(expect);

    if (c->fieldIndex == -3) return 1;

    if (c->fieldIndex == -1) {
        if (expect[0] == '0' && (expect[1] == 'x' || expect[1] == 'X')) {
            num = (DWORD)strtoul(expect, NULL, 16);
        } else {
            const MsgDef *d = MsgDef_ByName(expect);
            num = d ? d->reqId : (DWORD)strtoul(expect, NULL, 0);
        }
        _snprintf(actual, sizeof(actual), "0x%08lX", msg->reqId);
        ok = (msg->reqId == num);
    } else if (c->fieldIndex == -2) {
        if (strncmp(expect, "every:", 6) == 0) {
            int n = atoi(expect + 6);
            ok = (n > 0 && (msg->seqId % (DWORD)n) == 0);
        } else {
            num = (DWORD)strtoul(expect, NULL, 0);
            _snprintf(actual, sizeof(actual), "%lu", msg->seqId);
            ok = (msg->seqId == num);
        }
    } else if (c->fieldIndex >= 0 && md && c->fieldIndex < md->fieldCount) {
        FieldVal *fv = &msg->fields[c->fieldIndex];
        if (md->fields[c->fieldIndex].type == FT_INT) {
            num = (DWORD)strtoul(expect, NULL, 0);
            _snprintf(actual, sizeof(actual), "%lu", fv->u);
        } else {
            strncpy(actual, fv->s, sizeof(actual) - 1); actual[sizeof(actual)-1] = 0;
        }
    } else {
        return 0;
    }

    switch (c->op) {
    case 0:  /* == */
        if (c->fieldIndex >= 0 && md && md->fields[c->fieldIndex].type != FT_INT) ok = (strcmp(actual, expect) == 0);
        break;
    case 1:  /* != */
        if (c->fieldIndex >= 0 && md && md->fields[c->fieldIndex].type != FT_INT) ok = (strcmp(actual, expect) != 0);
        else ok = !ok;
        break;
    case 2:  /* contains */
        ok = (strstr(actual, expect) != NULL);
        break;
    case 3: { /* hex== */
        BYTE eb[256];
        int n = HexToBytes(expect, eb, sizeof(eb));
        if (c->fieldIndex >= 0 && md && md->fields[c->fieldIndex].type != FT_INT)
            ok = (n == fv_slen(msg, c->fieldIndex) && n > 0 && memcmp(msg->fields[c->fieldIndex].s, eb, n) == 0);
        else ok = 0;
        break;
    }
    default: break;
    }
    return ok;
}

static void ApplyFieldTemplate(Msg *out, const MsgDef *md, const char *tpl, Msg *in)
{
    char buf[512];
    char *cursor = buf;
    strncpy(buf, tpl, sizeof(buf) - 1); buf[sizeof(buf)-1] = 0;
    while (cursor && *cursor) {
        char *part = StrTok(&cursor, ";");
        char *eq;
        if (!part || !*part) continue;
        eq = strchr(part, '=');
        if (!eq) continue;
        *eq = 0;
        char name[64], val[256];
        strncpy(name, part, sizeof(name) - 1); name[sizeof(name)-1] = 0;
        strncpy(val, eq + 1, sizeof(val) - 1); val[sizeof(val)-1] = 0;
        TrimRight(name); TrimRight(val);

        /* placeholders */
        if (strcmp(val, "{seq}") == 0) _snprintf(val, sizeof(val), "%lu", in->seqId);
        else if (strcmp(val, "{status}") == 0) _snprintf(val, sizeof(val), "%d", g_app.cfg.defaultStatus);

        int i;
        for (i = 0; i < md->fieldCount; i++)
            if (_stricmp(md->fields[i].name, name) == 0) {
                Codec_ParseField(&md->fields[i], &out->fields[i], val);
                break;
            }
    }
}

int Mock_Match(Session *s, Msg *msg)
{
    int i;
    for (i = 0; i < g_app.ruleCount; i++) {
        MockRule *r = &g_app.rules[i];
        int j, all = 1;
        if (!r->enabled) continue;
        for (j = 0; j < r->condCount; j++) {
            if (!CondMatch(&r->conds[j], s, msg)) { all = 0; break; }
        }
        if (all) { r->hitCount++; return i; }
    }
    return -1;
}

void Mock_Apply(int sessionIndex, Session *s, Msg *msg)
{
    int ri;
    if (g_busy) return;
    if (g_app.cfg.mode != 1) return; /* mock server-side only */
    ri = Mock_Match(s, msg);
    if (ri < 0) return;
    g_busy = 1;
    Mock_Execute(sessionIndex, s, msg, ri);
    g_busy = 0;
}

void Mock_Execute(int sessionIndex, Session *s, Msg *msg, int ruleIndex)
{
    MockRule *r = &g_app.rules[ruleIndex];
    DWORD replyId = r->replyReqId;
    const MsgDef *md;
    Msg out;
    char logbuf[256];

    if (g_app.cfg.mode != 1) return;
    _snprintf(logbuf, sizeof(logbuf), "Mock 命中：%s（%s）", r->name,
              r->action == ACT_REPLY ? "应答" :
              r->action == ACT_DROP ? "丢弃" :
              r->action == ACT_DELAY ? "延迟" :
              r->action == ACT_TAMPER ? "篡改" :
              r->action == ACT_DELIVER ? "主动下发" : "断链");
    LogA(0, "%s", logbuf);
    PostMessage(g_app.hwndMain, WM_APP_MOCKHIT, 0, (LPARAM)ruleIndex);

    switch (r->action) {
    case ACT_DROP:
        return;
    case ACT_CLOSE:
        Net_CloseSession(sessionIndex);
        return;
    case ACT_DELAY:
        Sleep(r->delayMs);
        /* fall through to reply */
    case ACT_TAMPER:
    case ACT_REPLY: {
        /* choose response command: explicit or derived from request */
        if (replyId == 0) {
            const MsgDef *inMd = MsgDef_ByReqId(msg->reqId);
            replyId = inMd ? inMd->respId : 0;
        }
        md = MsgDef_ByReqId(replyId);
        if (!md) return;
        Codec_InitMsg(&out, md, msg->seqId, &g_app.cfg);
        if (r->replyFields[0]) ApplyFieldTemplate(&out, md, r->replyFields, msg);
        if (md == MsgDef_ByReqId(SMGP_LOGIN_RESP)) {
            BYTE as[16];
            int status = (int)out.fields[0].u;
            Auth_Server(status, (BYTE *)msg->fields[1].s, &g_app.cfg, as);
            strncpy(out.fields[1].s, (char *)as, FIELD_BUF - 1); out.fields[1].sLen = 16;
        }
        if (Net_SendMsg(sessionIndex, &out, md) >= 0) {
            BYTE b[65536];
            int len = Codec_Encode(&out, md, b, sizeof(b), g_app.cfg.bigEndian, g_app.cfg.padZero, g_app.cfg.autoLength);
            if (len > 0) Net_OnSend(s, b, len, &out);
        }
        return;
    }
    case ACT_DELIVER: {
        Msg d;
        const MsgDef *dmd = MsgDef_ByReqId(SMGP_DELIVER);
        char report[512];
        int i;
        if (!dmd) return;
        Codec_InitMsg(&d, dmd, ++g_app.nextSeq, &g_app.cfg);
        for (i = 0; i < dmd->fieldCount; i++) {
            const char *nm = dmd->fields[i].name;
            if (strcmp(nm, "MsgID") == 0) { strncpy(d.fields[i].s, "A1B2C3D4E5", FIELD_BUF-1); d.fields[i].sLen = 10; }
            else if (strcmp(nm, "SrcTermID") == 0) { strncpy(d.fields[i].s, "1069", FIELD_BUF-1); d.fields[i].sLen = 4; }
            else if (strcmp(nm, "DestTermID") == 0) { strncpy(d.fields[i].s, "13800138000", FIELD_BUF-1); d.fields[i].sLen = 11; }
            else if (strcmp(nm, "MsgContent") == 0) {
                strncpy(d.fields[i].s, r->deliverText, FIELD_BUF-1);
                d.fields[i].sLen = (int)strlen(d.fields[i].s);
            } else if (strcmp(nm, "MsgLength") == 0) {
                d.fields[i].u = (DWORD)strlen(r->deliverText);
            }
        }
        if (StatusReport_Build("A1B2C3D4E5", "0000000000", "0000000000",
                               r->deliverStat, 0, r->deliverText, report, sizeof(report)) > 0) {
            /* IsReport=1 when stat is a real status value */
            if (strcmp(r->deliverStat, "DELIVRD") != 0 || strstr(r->deliverText, "id:") != 0) {
                for (i = 0; i < dmd->fieldCount; i++)
                    if (strcmp(dmd->fields[i].name, "IsReport") == 0) d.fields[i].u = 1;
            }
        }
        if (Net_SendMsg(sessionIndex, &d, dmd) >= 0) {
            BYTE b[65536];
            int len = Codec_Encode(&d, dmd, b, sizeof(b), g_app.cfg.bigEndian, g_app.cfg.padZero, g_app.cfg.autoLength);
            if (len > 0) Net_OnSend(s, b, len, &d);
        }
        return;
    }
    }
}

void Mock_Init(void)
{
    Mock_Load();
}
