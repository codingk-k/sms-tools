#ifndef SMGP_UTIL_H
#define SMGP_UTIL_H

#include "../app.h"

/* hex conversion */
int  HexToBytes(const char *hex, BYTE *out, int outCap);
void BytesToHex(const BYTE *data, int len, char *out, int outCap);  /* space separated */
void BytesToHexCompact(const BYTE *data, int len, char *out, int outCap); /* no spaces */
void HexDump(const BYTE *data, int len, char *out, int outCap);     /* multiline dump */

/* byte order */
DWORD ReadU32(const BYTE *p, int bigEndian);
WORD  ReadU16(const BYTE *p, int bigEndian);
void  WriteU32(BYTE *p, DWORD v, int bigEndian);
void  WriteU16(BYTE *p, WORD v, int bigEndian);

/* string helpers */
void TrimRight(char *s);
int  ACPToW(const char *src, int srcLen, wchar_t *dst, int dstCap);
int  WToACP(const wchar_t *src, char *dst, int dstCap);
char *StrTok(char **cursor, const char *delim);   /* simple tokenizer */

/* config: ini helpers (wrapper over profile API, UTF-8 path) */
void CfgWriteInt(const char *key, int v);
void CfgWriteStr(const char *key, const char *v);
int  CfgReadInt(const char *key, int def);
void CfgReadStr(const char *key, const char *def, char *out, int cap);

/* filter-safe wide string copy */
int  WCopy(wchar_t *dst, int cap, const wchar_t *src);

#endif /* SMGP_UTIL_H */
