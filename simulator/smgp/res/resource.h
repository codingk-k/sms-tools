#ifndef SMGP_RESOURCE_H
#define SMGP_RESOURCE_H

/* menu commands */
#define IDM_EXIT              1001
#define IDM_MODE_CLIENT       1010
#define IDM_MODE_SERVER       1011
#define IDM_CONNECT           1020
#define IDM_DISCONNECT        1021
#define IDM_SENDLOGIN         1022
#define IDM_ACTIVETEST        1023
#define IDM_EXIT_OP           1024
#define IDM_COMPOSE           1030
#define IDM_SENDMSG           1031
#define IDM_BUILDREPORT       1032
#define IDM_CLEARPKTS         1033
#define IDM_MOCKMGR           1040
#define IDM_MOCKENABLEALL     1041
#define IDM_MOCKDISABLEALL    1042
#define IDM_MOCKDEFAULTS      1043
#define IDM_VIEWSESSION       1050
#define IDM_VIEWTOOLBAR       1051
#define IDM_PAGE_CONNECT      1060
#define IDM_PAGE_COMPOSE      1061
#define IDM_PAGE_TRAFFIC      1062
#define IDM_PAGE_MOCK         1063
#define IDM_PAGE_CONFIG       1064
#define IDM_PAGE_LOG          1065
#define IDM_ABOUT             1070

/* toolbar */
#define IDB_CONNECT           1100
#define IDB_DISCONNECT        1101
#define IDB_LOGIN             1102
#define IDB_SUBMIT            1103
#define IDB_DELIVER           1104
#define IDB_TEST              1105
#define IDB_EXIT              1106
#define IDB_CLEAR             1107
#define IDB_SAVELOG           1108
#define IDB_LOADRULES         1109

/* connect page */
#define IDC_MODE_CLIENT       1200
#define IDC_MODE_SERVER       1201
#define IDC_LINK_LONG         1202
#define IDC_LINK_SHORT        1203
#define IDC_REMOTE_IP         1204
#define IDC_REMOTE_PORT       1205
#define IDC_LOCAL_IP          1206
#define IDC_LOCAL_PORT        1207
#define IDC_CLIENTID          1208
#define IDC_SECRET            1209
#define IDC_LOGINMODE         1210
#define IDC_CLIENTVER         1211
#define IDC_SERVERVER         1212
#define IDC_VERIFYAUTH        1213
#define IDC_AUTOLOGIN         1214
#define IDC_TIMEOUTT          1215
#define IDC_RETRYN            1216
#define IDC_KEEPALIVEC        1217
#define IDC_WINDOWW           1218
#define IDC_BYTEORDER         1219
#define IDC_BTN_CONNECT       1220
#define IDC_BTN_LOGIN         1221
#define IDC_BTN_TEST          1222
#define IDC_BTN_EXIT          1223
#define IDC_STATUS_TEXT       1224

/* compose page */
#define IDC_CMD_COMBO         1300
#define IDC_REQID_TEXT        1301
#define IDC_SEQ_MODE          1302
#define IDC_SEQ_EDIT          1303
#define IDC_MODE_STRUCT       1304
#define IDC_MODE_RAW          1305
#define IDC_FIELD_LIST        1306
#define IDC_TLV_LIST          1307
#define IDC_DEST_LIST         1308
#define IDC_TEMPLATE_COMBO    1309
#define IDC_RAW_EDIT          1310
#define IDC_PREVIEW           1311
#define IDC_BTN_SEND          1312
#define IDC_BTN_ADDTLV        1313
#define IDC_BTN_DELTLV        1314
#define IDC_BTN_ADDDEST       1315
#define IDC_BTN_REPORT        1316
#define IDC_BTN_RESET         1317

/* traffic page */
#define IDC_PKT_LIST          1400
#define IDC_FILTER_DIR        1401
#define IDC_FILTER_CMD        1402
#define IDC_FILTER_TEXT       1403
#define IDC_HEX_VIEW          1404
#define IDC_TREE_VIEW         1405
#define IDC_BTN_CLEARPKT      1406
#define IDC_BTN_EXPORTPKT     1407

/* mock page */
#define IDC_RULE_LIST         1500
#define IDC_RULE_NAME         1501
#define IDC_RULE_ENABLE       1502
#define IDC_COND_LIST         1503
#define IDC_RULE_REQ          1504
#define IDC_RULE_FIELD        1505
#define IDC_RULE_OP           1506
#define IDC_RULE_VALUE        1507
#define IDC_RULE_ACTION       1508
#define IDC_RULE_DELAY        1509
#define IDC_RULE_REPLYID      1510
#define IDC_RULE_STATUS       1511
#define IDC_RULE_FIELDS       1512
#define IDC_RULE_DELIVERTEXT  1513
#define IDC_RULE_DELIVERSTAT  1514
#define IDC_BTN_RULEADD       1515
#define IDC_BTN_RULEDEL       1516
#define IDC_BTN_RULEUP        1517
#define IDC_BTN_RULEDN        1518
#define IDC_BTN_RULEAPPLY     1519
#define IDC_BTN_CONDADD       1520
#define IDC_BTN_CONDDEL       1521
#define IDC_BTN_RULETEST      1522
#define IDC_BTN_RULEIMPORT    1523
#define IDC_BTN_RULEEXPORT    1524
#define IDC_BTN_RULEDEF       1525

/* config page */
#define IDC_CFG_ENDIAN        1600
#define IDC_CFG_AUTOLEN       1601
#define IDC_CFG_PADZERO       1602
#define IDC_CFG_DEFSTATUS     1603
#define IDC_CFG_SERVERVER     1604
#define IDC_CFG_CLIENTVER     1605
#define IDC_CFG_RECORDPKT     1606
#define IDC_CFG_SHOWHEX       1607
#define IDC_CFG_SHOWENUM      1608
#define IDC_CFG_AUTOSCROLL    1609
#define IDC_CFG_LOGFILE       1610
#define IDC_CFG_LOGLEVEL      1611
#define IDC_BTN_CFGSAVE       1612
#define IDC_BTN_CFGLOAD       1613
#define IDC_BTN_CFGDEF        1614

/* log page */
#define IDC_LOG_LIST          1700
#define IDC_LOG_FILTER        1701
#define IDC_LOG_LEVEL         1702
#define IDC_BTN_LOGCLR        1703
#define IDC_BTN_LOGSAVE       1704

/* detail dialog */
#define IDC_DETAIL_HEX        1800
#define IDC_DETAIL_TREE       1801
#define IDC_DETAIL_INFO       1802
#define IDC_DETAIL_PREV       1803
#define IDC_DETAIL_NEXT       1804

/* report builder dialog */
#define IDC_REPORT_MSGID      1850
#define IDC_REPORT_SUBMITDATE 1851
#define IDC_REPORT_DONEDATE   1852
#define IDC_REPORT_STAT       1853
#define IDC_REPORT_ERR        1854
#define IDC_REPORT_TEXT       1855
#define IDC_REPORT_PREVIEW    1856

#endif /* SMGP_RESOURCE_H */
