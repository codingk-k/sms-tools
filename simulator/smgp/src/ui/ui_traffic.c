#include "ui.h"
#include "../util/util.h"
#include "../core/smgp_codec.h"
#include <stdlib.h>

static HWND hPage;
static HWND hPktList, hHexView, hTreeView;
static HWND hFilterDir, hFilterCmd, hFilterText;
static int  g_selPacket = -1;

HWND UI_CreateTrafficPage(HWND parent)
{
    hPage = AddCtrl(parent, L"Static", L"", 0, 0, 0, 1100, 720, 0);

    AddLabel(hPage, L"方向：", 16, 12, 50, 20);
    hFilterDir = AddCombo(hPage, 60, 10, 90, 80, IDC_FILTER_DIR, 0);
    ComboAdd(hFilterDir, L"全部", 0);
    ComboAdd(hFilterDir, L"发送", 1);
    ComboAdd(hFilterDir, L"接收", 2);
    ComboAdd(hFilterDir, L"错误", 3);
    SendMessageW(hFilterDir, CB_SETCURSEL, 0, 0);

    AddLabel(hPage, L"命令：", 165, 12, 50, 20);
    hFilterCmd = AddCombo(hPage, 215, 10, 150, 120, IDC_FILTER_CMD, 0);
    ComboAdd(hFilterCmd, L"全部", 0);
    {
        int i;
        for (i = 0; i < (int)MSG_DEF_COUNT; i++)
            ComboAdd(hFilterCmd, MsgDef_ByIndex(i)->label, MsgDef_ByIndex(i)->reqId);
    }
    SendMessageW(hFilterCmd, CB_SETCURSEL, 0, 0);

    AddLabel(hPage, L"包含：", 380, 12, 50, 20);
    hFilterText = AddEdit(hPage, L"", 430, 10, 200, 22, IDC_FILTER_TEXT, 0);

    AddButton(hPage, L"清空", 650, 8, 80, 26, IDC_BTN_CLEARPKT);
    AddButton(hPage, L"导出", 740, 8, 80, 26, IDC_BTN_EXPORTPKT);

    hPktList = AddCtrl(hPage, L"SysListView32", L"",
                       LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_TABSTOP,
                       16, 42, 1068, 280, IDC_PKT_LIST);
    SendMessageW(hPktList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    LVAddColumn(hPktList, 0, L"#", 50);
    LVAddColumn(hPktList, 1, L"时间", 90);
    LVAddColumn(hPktList, 2, L"方向", 50);
    LVAddColumn(hPktList, 3, L"命令", 130);
    LVAddColumn(hPktList, 4, L"SeqID", 90);
    LVAddColumn(hPktList, 5, L"长度", 60);
    LVAddColumn(hPktList, 6, L"Status", 60);
    LVAddColumn(hPktList, 7, L"摘要", 360);

    AddLabel(hPage, L"原始字节：", 16, 330, 100, 20);
    hHexView = AddEdit(hPage, L"", 16, 352, 530, 340, IDC_HEX_VIEW,
                       ES_MULTILINE | ES_READONLY | ES_WANTRETURN);

    AddLabel(hPage, L"解析字段：", 560, 330, 100, 20);
    hTreeView = AddCtrl(hPage, L"SysTreeView32", L"",
                        TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | WS_BORDER | WS_TABSTOP,
                        560, 352, 524, 340, IDC_TREE_VIEW);

    return hPage;
}

static void AddTreeField(HTREEITEM parent, const FieldDef *fd, const FieldVal *fv, int showEnum)
{
    TVINSERTSTRUCTW tv;
    wchar_t label[256];
    char val[FIELD_BUF];
    Codec_FormatField(fd, fv, val, sizeof(val), showEnum);
    _snwprintf(label, 256, L"%s : %S", fd->label, val);
    memset(&tv, 0, sizeof(tv));
    tv.item.mask = TVIF_TEXT;
    tv.item.pszText = label;
    tv.hParent = parent;
    tv.hInsertAfter = TVI_LAST;
    SendMessageW(hTreeView, TVM_INSERTITEMW, 0, (LPARAM)&tv);
}

static void ShowPacket(PacketRec *rec)
{
    char dump[8192];
    char buf[256];
    wchar_t wbuf[512];
    const MsgDef *md;
    int i;
    SendMessageW(hTreeView, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);

    if (!rec) {
        SetWindowTextW(hHexView, L"");
        return;
    }
    if (rec->raw && rec->rawLen > 0) {
        HexDump(rec->raw, rec->rawLen, dump, sizeof(dump));
        ACPToW(dump, -1, wbuf, 512);
        SetWindowTextW(hHexView, wbuf);
    } else {
        SetWindowTextW(hHexView, L"(无原始字节，构造包)");
    }

    if (!rec->hasDecode) return;
    md = MsgDef_ByReqId(rec->decoded.reqId);
    if (!md) return;
    {
        TVINSERTSTRUCTW tv;
        wchar_t rootLabel[128];
        _snwprintf(rootLabel, 128, L"%s  Seq=%lu", md->label, rec->decoded.seqId);
        memset(&tv, 0, sizeof(tv));
        tv.item.mask = TVIF_TEXT;
        tv.item.pszText = rootLabel;
        tv.hParent = TVI_ROOT;
        tv.hInsertAfter = TVI_LAST;
        HTREEITEM hRoot = (HTREEITEM)SendMessageW(hTreeView, TVM_INSERTITEMW, 0, (LPARAM)&tv);
        for (i = 0; i < md->fieldCount; i++)
            AddTreeField(hRoot, &md->fields[i], &rec->decoded.fields[i], g_app.cfg.showEnums);
        if (rec->decoded.tlvCount > 0) {
            HTREEITEM hTlv;
            TVINSERTSTRUCTW t2;
            memset(&t2, 0, sizeof(t2));
            t2.item.mask = TVIF_TEXT;
            t2.item.pszText = L"可选参数 TLV";
            t2.hParent = hRoot;
            t2.hInsertAfter = TVI_LAST;
            hTlv = (HTREEITEM)SendMessageW(hTreeView, TVM_INSERTITEMW, 0, (LPARAM)&t2);
            for (i = 0; i < rec->decoded.tlvCount; i++) {
                const TlvMeta *tm = TlvMeta_ByTag(rec->decoded.tlvs[i].tag);
                char vhex[512];
                wchar_t lbl[256];
                BytesToHex(rec->decoded.tlvs[i].value, rec->decoded.tlvs[i].len, vhex, sizeof(vhex));
                _snwprintf(lbl, 256, L"%S [0x%04X] : %S",
                           tm ? tm->name : "Unknown", rec->decoded.tlvs[i].tag, vhex);
                memset(&t2, 0, sizeof(t2));
                t2.item.mask = TVIF_TEXT;
                t2.item.pszText = lbl;
                t2.hParent = hTlv;
                t2.hInsertAfter = TVI_LAST;
                SendMessageW(hTreeView, TVM_INSERTITEMW, 0, (LPARAM)&t2);
            }
        }
    }
    (void)buf;
}

void UI_RefreshTraffic(void)
{
    /* full rebuild */
    int i;
    SendMessageW(hPktList, LVM_DELETEALLITEMS, 0, 0);
    for (i = 0; i < g_app.packetCount; i++) UI_OnPacketAdded(&g_app.packets[i]);
}

void UI_OnPacketAdded(PacketRec *rec)
{
    wchar_t time[32], dir[16], cmd[64], seq[32], lenb[16], stat[16], summary[300];
    const wchar_t *d;
    const MsgDef *md;
    int row;

    if (!hPktList) return;
    ACPToW(rec->timeStr, -1, time, 32);
    d = rec->dir == PDIR_SEND ? L"发送" : (rec->dir == PDIR_RECV ? L"接收" : L"错误");
    wcsncpy(dir, d, 16); dir[15] = 0;
    md = rec->hasDecode ? MsgDef_ByReqId(rec->decoded.reqId) : NULL;
    if (md) _snwprintf(cmd, 64, L"%s", md->label);
    else _snwprintf(cmd, 64, L"0x%08lX", rec->reqId);
    _snwprintf(seq, 32, L"%lu", rec->seqId);
    _snwprintf(lenb, 16, L"%d", rec->len);
    if (rec->status >= 0) _snwprintf(stat, 16, L"%d", rec->status); else wcscpy(stat, L"-");
    ACPToW(rec->summary, -1, summary, 300);

    row = LVAddRow(hPktList, 0,
                   L"", time, dir, cmd, seq, lenb, stat, summary, NULL);
    /* set # column using packet id */
    {
        wchar_t idb[32];
        _snwprintf(idb, 32, L"%lu", rec->id);
        LVSetRow(hPktList, row, 0, idb);
    }
    if (g_app.cfg.autoScroll)
        SendMessageW(hPktList, LVM_ENSUREVISIBLE, row, (LPARAM)TRUE);
}

void UI_Traffic_OnCommand(HWND hwnd, int id)
{
    switch (id) {
    case IDC_BTN_CLEARPKT: {
        int n = g_app.packetCount;
        g_app.packetCount = 0;
        SendMessageW(hPktList, LVM_DELETEALLITEMS, 0, 0);
        ShowPacket(NULL);
        {
            wchar_t d[64];
            _snwprintf(d, 64, L"已清空 %d 条报文记录", n);
            NotifyResult(hwnd, 1, L"清空报文", d);
        }
        break;
    }
    case IDC_BTN_EXPORTPKT: {
        char path[MAX_PATH] = "packets.txt";
        FILE *f;
        OPENFILENAMEW ofn;
        wchar_t wpath[MAX_PATH];
        ACPToW(path, -1, wpath, MAX_PATH);
        memset(&ofn, 0, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = wpath;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = L"文本文件 (*.txt)\0*.txt\0所有文件 (*.*)\0*.*\0";
        ofn.Flags = OFN_OVERWRITEPROMPT;
        ofn.lpstrDefExt = L"txt";
        if (GetSaveFileNameW(&ofn)) {
            WToACP(wpath, path, MAX_PATH);
            f = fopen(path, "w");
            if (f) {
                int i;
                for (i = 0; i < g_app.packetCount; i++) {
                    PacketRec *r = &g_app.packets[i];
                    char dump[8192];
                    fprintf(f, "---- #%lu tick=%lu dir=%d req=0x%08lX seq=%lu len=%d ----\n",
                            r->id, r->tick, r->dir, r->reqId, r->seqId, r->len);
                    if (r->raw) { HexDump(r->raw, r->rawLen, dump, sizeof(dump)); fprintf(f, "%s\n", dump); }
                }
                fclose(f);
                {
                    wchar_t d[128];
                    _snwprintf(d, 128, L"已导出 %d 条报文到 %S", g_app.packetCount, path);
                    NotifyResult(hwnd, 1, L"导出报文", d);
                }
            } else {
                NotifyResult(hwnd, 0, L"导出报文", L"无法写入文件，请检查路径与权限");
            }
        }
        break;
    }
    }
}

void UI_Traffic_OnNotify(HWND hwnd, int id, NMHDR *nm)
{
    (void)hwnd;
    if (id != IDC_PKT_LIST || nm->code != NM_CLICK) return;
    {
        NMITEMACTIVATE *ia = (NMITEMACTIVATE *)nm;
        if (ia->iItem < 0 || ia->iItem >= g_app.packetCount) return;
        g_selPacket = ia->iItem;
        ShowPacket(&g_app.packets[g_selPacket]);
    }
}

void UI_ShowPacketDetail(PacketRec *rec)
{
    ShowPacket(rec);
}
