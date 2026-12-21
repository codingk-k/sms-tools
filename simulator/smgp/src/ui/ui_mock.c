#include "ui.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"
#include "../mock/mock_engine.h"
#include <stdlib.h>

static HWND hPage;
static HWND hRuleList, hRuleName, hRuleEnable;
static HWND hCondList, hRuleReq, hRuleField, hRuleOp, hRuleValue;
static HWND hRuleAction, hRuleDelay, hRuleReplyId, hRuleStatus;
static HWND hRuleFields, hRuleDeliverText, hRuleDeliverStat;
static int  g_sel = -1;
static int  g_selCond = -1;

HWND UI_CreateMockPage(HWND parent)
{
    hPage = AddCtrl(parent, L"Static", L"", 0, 0, 0, 1100, 720, 0);

    AddLabel(hPage, L"规则列表（自顶向下匹配，命中即停）：", 16, 12, 320, 20);
    AddButton(hPage, L"+ 新建", 700, 8, 80, 26, IDC_BTN_RULEADD);
    AddButton(hPage, L"删除", 786, 8, 70, 26, IDC_BTN_RULEDEL);
    AddButton(hPage, L"上移", 862, 8, 70, 26, IDC_BTN_RULEUP);
    AddButton(hPage, L"下移", 938, 8, 70, 26, IDC_BTN_RULEDN);

    hRuleList = AddCtrl(hPage, L"SysListView32", L"",
                        LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_TABSTOP,
                        16, 40, 1068, 170, IDC_RULE_LIST);
    SendMessageW(hRuleList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES | LVS_EX_GRIDLINES);
    LVAddColumn(hRuleList, 0, L"启用", 60);
    LVAddColumn(hRuleList, 1, L"名称", 180);
    LVAddColumn(hRuleList, 2, L"匹配条件", 320);
    LVAddColumn(hRuleList, 3, L"动作", 120);
    LVAddColumn(hRuleList, 4, L"命中数", 80);
    LVAddColumn(hRuleList, 5, L"优先级", 70);

    AddLabel(hPage, L"名称：", 16, 220, 50, 20);
    hRuleName = AddEdit(hPage, L"", 70, 218, 220, 22, IDC_RULE_NAME, 0);
    hRuleEnable = AddCtrl(hPage, L"Button", L"启用", BS_AUTOCHECKBOX | WS_TABSTOP, 300, 220, 70, 20, IDC_RULE_ENABLE);

    AddLabel(hPage, L"匹配条件：", 16, 252, 90, 20);
    hCondList = AddCtrl(hPage, L"SysListView32", L"",
                        LVS_REPORT | LVS_SINGLESEL | WS_BORDER | WS_TABSTOP,
                        16, 274, 520, 110, IDC_COND_LIST);
    SendMessageW(hCondList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    LVAddColumn(hCondList, 0, L"字段", 120);
    LVAddColumn(hCondList, 1, L"运算符", 80);
    LVAddColumn(hCondList, 2, L"值", 190);
    AddButton(hPage, L"+ 添加条件", 16, 390, 100, 24, IDC_BTN_CONDADD);
    AddButton(hPage, L"删除条件", 124, 390, 90, 24, IDC_BTN_CONDDEL);

    AddLabel(hPage, L"字段：", 552, 252, 50, 20);
    hRuleField = AddCombo(hPage, 600, 250, 180, 180, IDC_RULE_FIELD, CBS_DROPDOWN);
    ComboAdd(hRuleField, L"RequestID", -1);
    ComboAdd(hRuleField, L"SequenceID", -2);
    ComboAdd(hRuleField, L"Any", -3);
    {
        int i;
        const MsgDef *md = MsgDef_ByReqId(SMGP_SUBMIT);
        for (i = 0; i < md->fieldCount; i++)
            ComboAdd(hRuleField, md->fields[i].label, (DWORD)i);
    }
    SendMessageW(hRuleField, CB_SETCURSEL, 0, 0);

    AddLabel(hPage, L"运算符：", 552, 290, 60, 20);
    hRuleOp = AddCombo(hPage, 615, 288, 100, 100, IDC_RULE_OP, 0);
    ComboAdd(hRuleOp, L"等于", 0);
    ComboAdd(hRuleOp, L"不等于", 1);
    ComboAdd(hRuleOp, L"包含", 2);
    ComboAdd(hRuleOp, L"十六进制等于", 3);
    SendMessageW(hRuleOp, CB_SETCURSEL, 0, 0);

    AddLabel(hPage, L"值：", 552, 328, 50, 20);
    hRuleValue = AddEdit(hPage, L"", 600, 326, 300, 22, IDC_RULE_VALUE, 0);

    AddLabel(hPage, L"动作：", 16, 428, 50, 20);
    hRuleAction = AddCombo(hPage, 70, 426, 180, 160, IDC_RULE_ACTION, 0);
    ComboAdd(hRuleAction, L"应答", ACT_REPLY);
    ComboAdd(hRuleAction, L"丢弃/忽悠", ACT_DROP);
    ComboAdd(hRuleAction, L"延迟", ACT_DELAY);
    ComboAdd(hRuleAction, L"篡改", ACT_TAMPER);
    ComboAdd(hRuleAction, L"主动下发", ACT_DELIVER);
    ComboAdd(hRuleAction, L"断链", ACT_CLOSE);
    SendMessageW(hRuleAction, CB_SETCURSEL, 0, 0);

    AddLabel(hPage, L"应答命令：", 270, 428, 80, 20);
    hRuleReplyId = AddCombo(hPage, 350, 426, 180, 160, IDC_RULE_REPLYID, CBS_DROPDOWN);
    ComboAdd(hRuleReplyId, L"自动(按请求)", 0);
    {
        int i;
        for (i = 0; i < (int)MSG_DEF_COUNT; i++)
            ComboAdd(hRuleReplyId, MsgDef_ByIndex(i)->label, MsgDef_ByIndex(i)->reqId);
    }
    SendMessageW(hRuleReplyId, CB_SETCURSEL, 0, 0);

    AddLabel(hPage, L"Status：", 550, 428, 60, 20);
    hRuleStatus = AddEdit(hPage, L"0", 610, 426, 70, 22, IDC_RULE_STATUS, 0);
    AddLabel(hPage, L"延迟(ms)：", 700, 428, 80, 20);
    hRuleDelay = AddEdit(hPage, L"0", 780, 426, 70, 22, IDC_RULE_DELAY, 0);

    AddLabel(hPage, L"应答字段模板（Name=Value;...，支持 {seq}/{status}）：", 16, 466, 400, 20);
    hRuleFields = AddEdit(hPage, L"Status=0", 16, 488, 500, 24, IDC_RULE_FIELDS, 0);

    AddLabel(hPage, L"下发内容：", 16, 524, 80, 20);
    hRuleDeliverText = AddEdit(hPage, L"你好，这是一条测试短信", 96, 522, 420, 24, IDC_RULE_DELIVERTEXT, 0);
    AddLabel(hPage, L"下发状态：", 540, 524, 80, 20);
    hRuleDeliverStat = AddCombo(hPage, 620, 522, 180, 160, IDC_RULE_DELIVERSTAT, CBS_DROPDOWN);
    {
        int i;
        for (i = 0; g_delivStatus[i].code; i++)
            ComboAdd(hRuleDeliverStat, g_delivStatus[i].text, (DWORD)i);
    }
    SendMessageW(hRuleDeliverStat, CB_SETCURSEL, 0, 0);

    AddButton(hPage, L"应用修改", 16, 566, 100, 28, IDC_BTN_RULEAPPLY);
    AddButton(hPage, L"测试此规则", 128, 566, 110, 28, IDC_BTN_RULETEST);
    AddButton(hPage, L"导入规则", 250, 566, 90, 28, IDC_BTN_RULEIMPORT);
    AddButton(hPage, L"导出规则", 348, 566, 90, 28, IDC_BTN_RULEEXPORT);
    AddButton(hPage, L"恢复默认模板", 450, 566, 130, 28, IDC_BTN_RULEDEF);

    return hPage;
}

static void RefreshRuleList(void)
{
    int i;
    SendMessageW(hRuleList, LVM_DELETEALLITEMS, 0, 0);
    for (i = 0; i < g_app.ruleCount; i++) {
        MockRule *r = &g_app.rules[i];
        wchar_t name[128], cond[320], act[32], hit[32], pri[32];
        const wchar_t *an;
        ACPToW(r->name, -1, name, 128);
        {
            char cbuf[320] = "";
            int j;
            for (j = 0; j < r->condCount; j++) {
                char one[128];
                if (r->conds[j].fieldIndex == -1) _snprintf(one, 128, "Req=%s ", r->conds[j].value);
                else if (r->conds[j].fieldIndex == -2) _snprintf(one, 128, "Seq=%s ", r->conds[j].value);
                else _snprintf(one, 128, "F%d%s%s ", r->conds[j].fieldIndex,
                              r->conds[j].op == 2 ? "~" : "=", r->conds[j].value);
                strncat(cbuf, one, sizeof(cbuf) - strlen(cbuf) - 1);
            }
            ACPToW(cbuf, -1, cond, 320);
        }
        an = r->action == ACT_REPLY ? L"应答" : r->action == ACT_DROP ? L"丢弃" :
             r->action == ACT_DELAY ? L"延迟" : r->action == ACT_TAMPER ? L"篡改" :
             r->action == ACT_DELIVER ? L"下发" : L"断链";
        wcsncpy(act, an, 32); act[31] = 0;
        _snwprintf(hit, 32, L"%d", r->hitCount);
        _snwprintf(pri, 32, L"%d", r->priority);
        LVAddRow(hRuleList, 0, L"", name, cond, act, hit, pri, NULL);
        ListView_SetCheckState(hRuleList, i, r->enabled ? TRUE : FALSE);
    }
}

static void RefreshCondList(void)
{
    int i;
    SendMessageW(hCondList, LVM_DELETEALLITEMS, 0, 0);
    if (g_sel < 0 || g_sel >= g_app.ruleCount) return;
    {
        MockRule *r = &g_app.rules[g_sel];
        for (i = 0; i < r->condCount; i++) {
            wchar_t f[128], op[32], v[128];
            if (r->conds[i].fieldIndex == -1) wcscpy(f, L"RequestID");
            else if (r->conds[i].fieldIndex == -2) wcscpy(f, L"SequenceID");
            else if (r->conds[i].fieldIndex == -3) wcscpy(f, L"Any");
            else _snwprintf(f, 128, L"字段 %d", r->conds[i].fieldIndex);
            wcscpy(op, r->conds[i].op == 0 ? L"==" : r->conds[i].op == 1 ? L"!=" :
                       r->conds[i].op == 2 ? L"contains" : L"hex==");
            ACPToW(r->conds[i].value, -1, v, 128);
            LVAddRow(hCondList, 0, f, op, v, NULL);
        }
    }
}

static void LoadRuleToUI(int idx)
{
    MockRule *r;
    int i;
    if (idx < 0 || idx >= g_app.ruleCount) return;
    g_sel = idx;
    r = &g_app.rules[idx];
    SetEditTextA(hRuleName, r->name);
    SetCheck(hRuleEnable, r->enabled);
    SendMessageW(hRuleAction, CB_SETCURSEL, (int)r->action, 0);
    SetEditInt(hRuleDelay, r->delayMs);
    SendMessageW(hRuleReplyId, CB_SETCURSEL, MsgDef_LookupIndex(r->replyReqId) + 1, 0);
    SetEditInt(hRuleStatus, r->replyStatus);
    SetEditTextA(hRuleFields, r->replyFields);
    SetEditTextA(hRuleDeliverText, r->deliverText);
    for (i = 0; g_delivStatus[i].code; i++)
        if (_stricmp(g_delivStatus[i].code, r->deliverStat) == 0) {
            SendMessageW(hRuleDeliverStat, CB_SETCURSEL, i, 0); break;
        }
    RefreshCondList();
}

static void SaveUIToRule(void)
{
    MockRule *r;
    int i;
    if (g_sel < 0 || g_sel >= g_app.ruleCount) return;
    r = &g_app.rules[g_sel];
    GetEditTextA(hRuleName, r->name, sizeof(r->name));
    r->enabled = IsChecked(hRuleEnable);
    r->action = (MockAction)ComboCurData(hRuleAction);
    r->delayMs = GetEditInt(hRuleDelay);
    {
        int idx = ComboCurData(hRuleReplyId);
        r->replyReqId = idx > 0 ? MsgDef_ByIndex(idx - 1)->reqId : 0;
    }
    r->replyStatus = GetEditInt(hRuleStatus);
    GetEditTextA(hRuleFields, r->replyFields, sizeof(r->replyFields));
    GetEditTextA(hRuleDeliverText, r->deliverText, sizeof(r->deliverText));
    {
        int i2 = ComboCurData(hRuleDeliverStat);
        if (i2 >= 0 && i2 < (int)(sizeof(g_delivStatus)/sizeof(g_delivStatus[0])) - 1)
            strncpy(r->deliverStat, g_delivStatus[i2].code, sizeof(r->deliverStat) - 1);
    }
    Mock_Save();
}

void UI_RefreshMock(void)
{
    RefreshRuleList();
}

void UI_Mock_OnCommand(HWND hwnd, int id)
{
    switch (id) {
    case IDC_BTN_RULEADD: {
        int idx = Mock_AddRule();
        if (idx >= 0) { RefreshRuleList(); LoadRuleToUI(idx); Mock_Save(); }
        NotifyResult(hwnd, idx >= 0, L"新建规则",
                     idx >= 0 ? L"已添加一条新规则，请在右侧编辑后点“应用修改”" : L"规则数量已达上限");
        break;
    }
    case IDC_BTN_RULEDEL: {
        int had = (g_sel >= 0 && g_sel < g_app.ruleCount);
        if (had) { Mock_DeleteRule(g_sel); g_sel = -1; RefreshRuleList(); Mock_Save(); }
        NotifyResult(hwnd, had, L"删除规则",
                     had ? L"已删除选中规则" : L"请先选择一条规则");
        break;
    }
    case IDC_BTN_RULEUP:
        if (g_sel <= 0) { NotifyResult(hwnd, 0, L"上移规则", L"已经是第一条，无法上移"); break; }
        Mock_Move(g_sel, -1); RefreshRuleList(); LoadRuleToUI(g_sel - 1); Mock_Save();
        NotifyResult(hwnd, 1, L"上移规则", L"规则优先级已提高");
        break;
    case IDC_BTN_RULEDN:
        if (g_sel < 0 || g_sel >= g_app.ruleCount - 1) { NotifyResult(hwnd, 0, L"下移规则", L"已经是最后一条，无法下移"); break; }
        Mock_Move(g_sel, 1); RefreshRuleList(); LoadRuleToUI(g_sel + 1); Mock_Save();
        NotifyResult(hwnd, 1, L"下移规则", L"规则优先级已降低");
        break;
    case IDC_BTN_RULEAPPLY:
        SaveUIToRule(); RefreshRuleList();
        NotifyResult(hwnd, 1, L"应用规则", L"规则已保存到 smgp_mock.ini");
        break;
    case IDC_BTN_RULEDEF:
        Mock_ResetDefaults(); Mock_Save(); g_sel = -1; RefreshRuleList();
        NotifyResult(hwnd, 1, L"恢复默认模板", L"已恢复 10 条内置 Mock 规则");
        break;
    case IDC_BTN_CONDADD: {
        MockRule *r;
        int ok = 0;
        if (g_sel < 0 || g_sel >= g_app.ruleCount) {
            NotifyResult(hwnd, 0, L"添加匹配条件", L"请先选择一条规则"); break;
        }
        r = &g_app.rules[g_sel];
        if (r->condCount >= MAX_RULE_CONDS) {
            NotifyResult(hwnd, 0, L"添加匹配条件", L"匹配条件数量已达上限"); break;
        }
        {
            MockCond *c = &r->conds[r->condCount++];
            c->fieldIndex = ComboCurData(hRuleField);
            c->op = ComboCurData(hRuleOp);
            GetEditTextA(hRuleValue, c->value, sizeof(c->value));
            ok = 1;
        }
        RefreshCondList(); Mock_Save();
        NotifyResult(hwnd, ok, L"添加匹配条件", L"条件已添加，记得点“应用修改”保存规则");
        break;
    }
    case IDC_BTN_CONDDEL:
        if (g_sel >= 0 && g_sel < g_app.ruleCount && g_selCond >= 0) {
            MockRule *r = &g_app.rules[g_sel];
            int j;
            for (j = g_selCond; j < r->condCount - 1; j++) r->conds[j] = r->conds[j + 1];
            r->condCount--;
            g_selCond = -1;
            RefreshCondList(); Mock_Save();
            NotifyResult(hwnd, 1, L"删除匹配条件", L"条件已删除");
        } else {
            NotifyResult(hwnd, 0, L"删除匹配条件", L"请先选中一条匹配条件");
        }
        break;
    case IDC_BTN_RULETEST:
        MessageBoxW(hwnd, L"请在服务端模式下用构造页报文触发规则；规则命中会记录在日志中。", L"提示", MB_OK | MB_ICONINFORMATION);
        break;
    case IDC_BTN_RULEIMPORT:
    case IDC_BTN_RULEEXPORT: {
        wchar_t wpath[MAX_PATH] = L"smgp_mock.ini";
        OPENFILENAMEW ofn;
        memset(&ofn, 0, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = wpath;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = L"INI 文件 (*.ini)\0*.ini\0";
        ofn.Flags = id == IDC_BTN_RULEIMPORT ? OFN_FILEMUSTEXIST : OFN_OVERWRITEPROMPT;
        if (id == IDC_BTN_RULEIMPORT ? GetOpenFileNameW(&ofn) : GetSaveFileNameW(&ofn)) {
            char path[MAX_PATH];
            int ok;
            WToACP(wpath, path, MAX_PATH);
            if (id == IDC_BTN_RULEIMPORT) {
                ok = CopyFileA(path, "smgp_mock.ini", FALSE);
                if (ok) Mock_Load();
                RefreshRuleList();
                NotifyResult(hwnd, ok, L"导入规则",
                             ok ? L"规则已从文件导入" : L"导入失败：文件不可读或目标被占用");
            } else {
                ok = CopyFileA("smgp_mock.ini", path, FALSE);
                NotifyResult(hwnd, ok, L"导出规则",
                             ok ? L"规则已导出到指定文件" : L"导出失败：无法写入文件");
            }
        }
        break;
    }
    }
}

void UI_Mock_OnNotify(HWND hwnd, int id, NMHDR *nm)
{
    (void)hwnd;
    if (id == IDC_RULE_LIST && nm->code == NM_CLICK) {
        NMITEMACTIVATE *ia = (NMITEMACTIVATE *)nm;
        if (ia->iItem >= 0 && ia->iItem < g_app.ruleCount) LoadRuleToUI(ia->iItem);
    } else if (id == IDC_COND_LIST && nm->code == NM_CLICK) {
        NMITEMACTIVATE *ia = (NMITEMACTIVATE *)nm;
        g_selCond = ia->iItem;
    }
}
