#ifndef SMGP_UI_H
#define SMGP_UI_H

#include "../app.h"
#include "../../res/resource.h"

/* common helpers */
HWND AddCtrl(HWND parent, const wchar_t *cls, const wchar_t *text, DWORD style,
             int x, int y, int w, int h, int id);
HWND AddLabel(HWND parent, const wchar_t *text, int x, int y, int w, int h);
HWND AddEdit(HWND parent, const wchar_t *text, int x, int y, int w, int h, int id, DWORD exStyle);
HWND AddButton(HWND parent, const wchar_t *text, int x, int y, int w, int h, int id);
HWND AddCombo(HWND parent, int x, int y, int w, int h, int id, DWORD style);
void ComboAdd(HWND combo, const wchar_t *text, DWORD data);
int  ComboCurData(HWND combo);
void SetEditInt(HWND edit, int v);
int  GetEditInt(HWND edit);
void SetEditTextA(HWND edit, const char *text);
void GetEditTextA(HWND edit, char *out, int cap);
void GetEditTextW(HWND edit, wchar_t *out, int cap);
void SetCheck(HWND hwnd, int checked);
int  IsChecked(HWND hwnd);
void LVAddColumn(HWND lv, int idx, const wchar_t *text, int width);
int  LVAddRow(HWND lv, int image, const wchar_t *col0, ...); /* NULL-terminated */
void LVSetRow(HWND lv, int row, int col, const wchar_t *text);
HFONT UiFont(void);

/* 统一操作结果反馈：成功/失败弹框，失败时显示原因 */
void NotifyResult(HWND hwnd, int ok, const wchar_t *action, const wchar_t *detail);

/* dialogs */
void UI_ShowReportBuilder(void);
void UI_SetPage(int page);

/* main -> page notifications */
void UI_OnPacketAdded(PacketRec *rec);
void UI_OnSocketEvent(void);

/* page command handlers */
void UI_Connect_OnCommand(HWND hwnd, int id);
void UI_Connect_UpdateStatus(void);
void UI_Compose_OnCommand(HWND hwnd, int id);
void UI_Compose_OnNotify(HWND hwnd, int id, NMHDR *nm);
void UI_Traffic_OnCommand(HWND hwnd, int id);
void UI_Traffic_OnNotify(HWND hwnd, int id, NMHDR *nm);
void UI_Mock_OnCommand(HWND hwnd, int id);
void UI_Mock_OnNotify(HWND hwnd, int id, NMHDR *nm);
void UI_Config_OnCommand(HWND hwnd, int id);
void UI_Log_OnCommand(HWND hwnd, int id);
void UI_LogAddLine(const char *time, const char *level, const char *content);

#endif /* SMGP_UI_H */
