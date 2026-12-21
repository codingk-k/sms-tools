#include "ui.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"
#include "../net/net_session.h"
#include <stdlib.h>

#define MAX_FIELD_ROWS 24

static HWND hPage;
static HWND hCmdCombo, hReqIdText, hSeqMode, hSeqEdit;
static HWND hModeStruct, hModeRaw;
static HWND hFieldList, hTlvList, hDestList;
static HWND hTemplateCombo, hRawEdit, hPreview;
static void BuildFieldRows(void);
static void UpdateReqId(void);
static int  g_curMsgIndex = 3;   /* default: Submit */
static DWORD g_lastSeq = 0;
static HWND g_fieldEdits[MAX_FIELD_ROWS];
static int  g_fieldRowCount = 0;
static TLVVal g_composeTlvs[MAX_TLV];
static int  g_composeTlvCount = 0;

int Compose_AddTlv(TLVVal *tv)
{
    if (g_composeTlvCount >= MAX_TLV) return -1;
    g_composeTlvs[g_composeTlvCount++] = *tv;
    return g_composeTlvCount - 1;
}

HWND UI_CreateComposePage(HWND parent)
{
    int i;
    hPage = AddCtrl(parent, L"Static", L"", 0, 0, 0, 1100, 720, 0);

    AddLabel(hPage, L"命令：", 16, 12, 60, 20);
    hCmdCombo = AddCombo(hPage, 70, 10, 200, 120, IDC_CMD_COMBO, 0);
    for (i = 0; i < (int)MSG_DEF_COUNT; i++) {
        const MsgDef *md = MsgDef_ByIndex(i);
        ComboAdd(hCmdCombo, md->label, i);
    }
    SendMessageW(hCmdCombo, CB_SETCURSEL, g_curMsgIndex, 0);

    AddLabel(hPage, L"请求ID：", 285, 12, 70, 20);
    hReqIdText = AddCtrl(hPage, L"Static", L"0x00000002", 0, 355, 12, 110, 20, IDC_REQID_TEXT);

    AddLabel(hPage, L"SequenceID：", 475, 12, 100, 20);
    hSeqMode = AddCombo(hPage, 570, 10, 100, 80, IDC_SEQ_MODE, 0);
    ComboAdd(hSeqMode, L"自动", 1);
    ComboAdd(hSeqMode, L"手动", 0);
    SendMessageW(hSeqMode, CB_SETCURSEL, 0, 0);
    hSeqEdit = AddEdit(hPage, L"0", 680, 10, 100, 22, IDC_SEQ_EDIT, 0);

    AddLabel(hPage, L"模板：", 16, 46, 60, 20);
    hTemplateCombo = AddCombo(hPage, 70, 44, 200, 120, IDC_TEMPLATE_COMBO, 0);
    ComboAdd(hTemplateCombo, L"默认", 0);
    ComboAdd(hTemplateCombo, L"登录成功包", 1);
    ComboAdd(hTemplateCombo, L"Submit 正常", 2);
    ComboAdd(hTemplateCombo, L"Deliver 文本", 3);
    ComboAdd(hTemplateCombo, L"Deliver 状态报告", 4);
    SendMessageW(hTemplateCombo, CB_SETCURSEL, 0, 0);

    hModeStruct = AddCtrl(hPage, L"Button", L"结构化编辑", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 300, 46, 110, 20, IDC_MODE_STRUCT);
    hModeRaw = AddCtrl(hPage, L"Button", L"原始十六进制", BS_AUTORADIOBUTTON | WS_TABSTOP, 420, 46, 120, 20, IDC_MODE_RAW);
    SendMessageW(hModeStruct, BM_SETCHECK, BST_CHECKED, 0);

    AddLabel(hPage, L"字段（表驱动自动生成）：", 16, 76, 220, 20);
    hFieldList = AddCtrl(hPage, L"Static", L"", SS_SUNKEN, 16, 96, 520, 440, 0);

    AddLabel(hPage, L"TLV 可选参数：", 552, 76, 160, 20);
    hTlvList = AddCtrl(hPage, L"Static", L"", SS_SUNKEN, 552, 96, 250, 200, 0);
    AddButton(hPage, L"+ 添加 TLV", 552, 304, 120, 26, IDC_BTN_ADDTLV);
    AddButton(hPage, L"删除选中", 682, 304, 120, 26, IDC_BTN_DELTLV);

    AddLabel(hPage, L"接收号码（分号分隔）：", 552, 344, 200, 20);
    hDestList = AddEdit(hPage, L"13800138000", 552, 364, 250, 60, IDC_DEST_LIST, ES_MULTILINE | ES_WANTRETURN);

    AddLabel(hPage, L"预览（十六进制）：", 16, 548, 160, 20);
    hPreview = AddEdit(hPage, L"", 16, 568, 786, 60, IDC_PREVIEW, ES_MULTILINE | ES_READONLY);

    AddButton(hPage, L"发送到当前会话", 16, 644, 160, 30, IDC_BTN_SEND);
    AddButton(hPage, L"构造状态报告...", 190, 644, 150, 30, IDC_BTN_REPORT);
    AddButton(hPage, L"重置字段", 350, 644, 100, 30, IDC_BTN_RESET);

    AddLabel(hPage, L"原始模式：在下方直接编辑十六进制字节串发送（不校验，可构造畸形包）", 16, 686, 700, 20);
    hRawEdit = AddEdit(hPage, L"", 16, 706, 786, 60, IDC_RAW_EDIT, ES_MULTILINE | ES_WANTRETURN);

    BuildFieldRows();
    UpdateReqId();
    return hPage;
}

/* clear and rebuild dynamic field edit controls */
static void BuildFieldRows(void)
{
    const MsgDef *md = MsgDef_ByIndex(g_curMsgIndex);
    int i;
    for (i = 0; i < g_fieldRowCount; i++) {
        if (g_fieldEdits[i]) DestroyWindow(g_fieldEdits[i]);
        g_fieldEdits[i] = 0;
    }
    g_fieldRowCount = 0;
    if (!md || !md->fields) return;
    for (i = 0; i < md->fieldCount && i < MAX_FIELD_ROWS; i++) {
        const FieldDef *fd = &md->fields[i];
        int y = 100 + i * 20;
        HWND hLabel;
        HWND hEdit;
        wchar_t lbl[128];
        if (fd->type == FT_DESTLIST) continue; /* handled by dedicated dest box */
        _snwprintf(lbl, 128, L"%s", fd->label);
        hLabel = AddLabel(hPage, lbl, 20, y, 150, 18);
        (void)hLabel;
        if (fd->enums) {
            hEdit = AddCombo(hPage, 180, y - 2, 340, 80, 2000 + i, 0);
            {
                int k;
                for (k = 0; fd->enums[k].label && fd->enums[k].v != 0xFFFFFFFF; k++)
                    ComboAdd(hEdit, fd->enums[k].label, fd->enums[k].v);
            }
        } else {
            hEdit = AddEdit(hPage, L"", 180, y - 2, 340, 20, 2000 + i, 0);
        }
        g_fieldEdits[i] = hEdit;
        g_fieldRowCount++;
    }
    /* initialize from codec defaults */
    {
        Msg m;
        Codec_InitMsg(&m, md, 1, &g_app.cfg);
        for (i = 0; i < md->fieldCount && i < MAX_FIELD_ROWS; i++) {
            const FieldDef *fd = &md->fields[i];
            if (!g_fieldEdits[i] || fd->type == FT_DESTLIST) continue;
            if (fd->type == FT_INT) {
                int k;
                if (fd->enums) {
                    for (k = 0; fd->enums[k].label && fd->enums[k].v != 0xFFFFFFFF; k++)
                        if (fd->enums[k].v == m.fields[i].u) { SendMessageW(g_fieldEdits[i], CB_SETCURSEL, k, 0); break; }
                } else SetEditInt(g_fieldEdits[i], (int)m.fields[i].u);
            } else {
                SetEditTextA(g_fieldEdits[i], m.fields[i].s);
            }
        }
    }
}

static void UpdateReqId(void)
{
    const MsgDef *md = MsgDef_ByIndex(g_curMsgIndex);
    wchar_t buf[64];
    if (!md) return;
    _snwprintf(buf, 64, L"0x%08lX", md->reqId);
    SetWindowTextW(hReqIdText, buf);
}

int UI_ComposeGetMsg(Msg *msg)
{
    const MsgDef *md = MsgDef_ByIndex(g_curMsgIndex);
    int i;
    DWORD seq;
    if (!msg || !md) return 0;

    if (IsChecked(hModeRaw)) {
        /* raw mode handled separately in send path */
        return 0;
    }

    Codec_InitMsg(msg, md, 0, &g_app.cfg);
    seq = IsChecked(hSeqMode) ? ++g_app.nextSeq : (DWORD)GetEditInt(hSeqEdit);
    if (seq == 0) seq = ++g_app.nextSeq;
    g_lastSeq = seq;
    msg->seqId = seq;

    for (i = 0; i < md->fieldCount && i < MAX_FIELD_ROWS; i++) {
        const FieldDef *fd = &md->fields[i];
        if (!g_fieldEdits[i]) continue;
        if (fd->type == FT_DESTLIST) {
            char dests[FIELD_BUF];
            char *cur = dests;
            int cnt = 0;
            GetEditTextA(hDestList, dests, sizeof(dests));
            while (*cur && cnt < MAX_DESTS) {
                char *tok = StrTok(&cur, ",;\r\n ");
                if (!tok) break;
                cnt++;
            }
            msg->fields[i].u = (DWORD)cnt;
            strncpy(msg->fields[i].s, dests, FIELD_BUF - 1);
            msg->fields[i].sLen = (int)strlen(msg->fields[i].s);
        } else if (fd->type == FT_INT) {
            if (fd->enums) {
                int sel = ComboCurData(g_fieldEdits[i]);
                msg->fields[i].u = (DWORD)sel;
            } else {
                msg->fields[i].u = (DWORD)GetEditInt(g_fieldEdits[i]);
            }
        } else {
            GetEditTextA(g_fieldEdits[i], msg->fields[i].s, FIELD_BUF);
            msg->fields[i].sLen = (int)strlen(msg->fields[i].s);
        }
    }

    /* auto-fix MsgLength / DestTermIDCount from content */
    for (i = 0; i < md->fieldCount; i++) {
        if (strcmp(md->fields[i].name, "MsgLength") == 0) {
            int j;
            for (j = 0; j < md->fieldCount; j++)
                if (strcmp(md->fields[j].name, "MsgContent") == 0)
                    msg->fields[i].u = (DWORD)msg->fields[j].sLen;
        }
    }
    /* attach TLVs */
    for (i = 0; i < g_composeTlvCount && msg->tlvCount < MAX_TLV; i++)
        msg->tlvs[msg->tlvCount++] = g_composeTlvs[i];
    return 1;
}

static void UpdatePreview(void)
{
    Msg msg;
    const MsgDef *md = MsgDef_ByIndex(g_curMsgIndex);
    BYTE buf[65536];
    char hex[FIELD_BUF * 2];
    int len;
    if (!md) return;
    if (!UI_ComposeGetMsg(&msg)) return;
    len = Codec_Encode(&msg, md, buf, sizeof(buf), g_app.cfg.bigEndian, g_app.cfg.padZero, 1);
    if (len < 0) return;
    BytesToHex(buf, len > FIELD_BUF ? FIELD_BUF : len, hex, sizeof(hex));
    SetEditTextA(hPreview, hex);
}

void UI_ComposeSetStatusText(const wchar_t *text)
{
    if (g_app.hwndStatus) SendMessageW(g_app.hwndStatus, SB_SETTEXTW, 1, (LPARAM)text);
}

/* called by report builder: fill MsgContent and set IsReport=1 */
void UI_ComposeSetContent(const char *text)
{
    const MsgDef *md = MsgDef_ByIndex(g_curMsgIndex);
    int i;
    if (!md) return;
    for (i = 0; i < md->fieldCount && i < MAX_FIELD_ROWS; i++) {
        const FieldDef *fd = &md->fields[i];
        if (strcmp(fd->name, "MsgContent") == 0 && g_fieldEdits[i]) {
            SetEditTextA(g_fieldEdits[i], text);
        } else if (strcmp(fd->name, "IsReport") == 0 && g_fieldEdits[i]) {
            if (fd->enums) {
                int k;
                for (k = 0; fd->enums[k].label && fd->enums[k].v != 0xFFFFFFFF; k++)
                    if (fd->enums[k].v == 1) { SendMessageW(g_fieldEdits[i], CB_SETCURSEL, k, 0); break; }
            }
        } else if (strcmp(fd->name, "MsgLength") == 0 && g_fieldEdits[i]) {
            SetEditInt(g_fieldEdits[i], (int)strlen(text));
        }
    }
    UI_SetPage(1);
    UpdatePreview();
}

void UI_Compose_OnCommand(HWND hwnd, int id)
{
    (void)hwnd;
    switch (id) {
    case IDC_CMD_COMBO:
    case IDC_TEMPLATE_COMBO:
        if (id == IDC_CMD_COMBO) {
            g_curMsgIndex = ComboCurData(hCmdCombo);
            BuildFieldRows();
            UpdateReqId();
        }
        UpdatePreview();
        break;
    case IDC_MODE_STRUCT:
    case IDC_MODE_RAW:
        ShowWindow(hFieldList, IsChecked(hModeRaw) ? SW_HIDE : SW_SHOW);
        ShowWindow(hTlvList, IsChecked(hModeRaw) ? SW_HIDE : SW_SHOW);
        ShowWindow(hRawEdit, IsChecked(hModeRaw) ? SW_SHOW : SW_HIDE);
        break;
    case IDC_BTN_SEND: {
        Msg msg;
        const MsgDef *md = MsgDef_ByIndex(g_curMsgIndex);
        wchar_t detail[256];
        int idx = -1, i;
        for (i = 0; i < MAX_SESSIONS; i++) if (g_app.sessions[i].alive) { idx = i; break; }
        if (idx < 0) {
            NotifyResult(hwnd, 0, L"发送报文", L"没有活动会话，请先在“连接/服务端”页建立连接或开始监听");
            break;
        }
        if (IsChecked(hModeRaw)) {
            char hex[FIELD_BUF * 2];
            BYTE raw[FIELD_BUF];
            int len, r;
            GetEditTextA(hRawEdit, hex, sizeof(hex));
            len = HexToBytes(hex, raw, sizeof(raw));
            if (len < 12) {
                _snwprintf(detail, 256, L"原始十六进制长度不足 12 字节（当前 %d），SMGP 包头至少要 12 字节", len);
                NotifyResult(hwnd, 0, L"发送原始报文", detail);
                break;
            }
            r = Net_Send(idx, raw, len);
            if (r >= 0) {
                Msg dec;
                if (Codec_Decode(raw, len, &dec, g_app.cfg.bigEndian) == 0) {
                    Net_OnSend(&g_app.sessions[idx], raw, len, &dec);
                    if (dec.raw) free(dec.raw);
                } else {
                    Net_OnSend(&g_app.sessions[idx], raw, len, NULL);
                }
                _snwprintf(detail, 256, L"已向会话 %d 发送 %d 字节原始报文", idx, len);
                UI_ComposeSetStatusText(L"已发送原始报文");
            } else {
                _snwprintf(detail, 256, L"发送失败，socket 错误（详见日志）");
            }
            NotifyResult(hwnd, r >= 0, L"发送原始报文", detail);
        } else {
            int r;
            if (!UI_ComposeGetMsg(&msg)) break;
            r = Net_SendMsg(idx, &msg, md);
            if (r >= 0) {
                Net_OnSend(&g_app.sessions[idx], NULL, 0, &msg);
                _snwprintf(detail, 256, L"已向会话 %d 发送 %S，Seq=%lu", idx, md->name, msg.seqId);
                UI_ComposeSetStatusText(detail);
            } else {
                _snwprintf(detail, 256, L"编码或发送失败：请检查字段长度是否合法（详见日志）");
            }
            NotifyResult(hwnd, r >= 0, L"发送报文", detail);
        }
        break;
    }
    case IDC_BTN_RESET: {
        g_composeTlvCount = 0;
        BuildFieldRows();
        UpdatePreview();
        break;
    }
    case IDC_BTN_REPORT:
        UI_ShowReportBuilder();
        break;
    case IDC_BTN_ADDTLV:
        /* TLV editing: choose next unused tag, add with default len */
        {
            int k;
            Msg tmp;
            UI_ComposeGetMsg(&tmp);
            for (k = 0; k < (int)TLV_META_COUNT; k++) {
                const TlvMeta *tm = &g_tlvMeta[k];
                int used = 0, j;
                for (j = 0; j < tmp.tlvCount; j++) if (tmp.tlvs[j].tag == tm->tag) used = 1;
                if (!used) {
                    TLVVal tv;
                    memset(&tv, 0, sizeof(tv));
                    tv.tag = tm->tag;
                    tv.len = (WORD)tm->defaultLen;
                    Compose_AddTlv(&tv);
                    break;
                }
            }
        }
        break;
    default:
        /* dynamic field edits 2000+ */
        if (id >= 2000 && id < 2000 + MAX_FIELD_ROWS) UpdatePreview();
        break;
    }
}

void UI_Compose_OnNotify(HWND hwnd, int id, NMHDR *nm)
{
    (void)hwnd; (void)id; (void)nm;
}
