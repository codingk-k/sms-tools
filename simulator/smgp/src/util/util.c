#include "util.h"
#include <ctype.h>
#include <stdarg.h>

static int HexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int HexToBytes(const char *hex, BYTE *out, int outCap)
{
    int n = 0;
    int hi = -1;
    if (!hex) return 0;
    while (*hex && n < outCap) {
        char c = *hex++;
        if (isspace((unsigned char)c) || c == ',') continue;
        int v = HexVal(c);
        if (v < 0) break;
        if (hi < 0) hi = v;
        else { out[n++] = (BYTE)((hi << 4) | v); hi = -1; }
    }
    return n;
}

void BytesToHex(const BYTE *data, int len, char *out, int outCap)
{
    static const char *h = "0123456789ABCDEF";
    int i, p = 0;
    if (!out || outCap <= 0) return;
    for (i = 0; i < len && p < outCap - 4; i++) {
        if (i) out[p++] = ' ';
        out[p++] = h[(data[i] >> 4) & 0xF];
        out[p++] = h[data[i] & 0xF];
    }
    out[p] = 0;
}

void BytesToHexCompact(const BYTE *data, int len, char *out, int outCap)
{
    static const char *h = "0123456789ABCDEF";
    int i, p = 0;
    if (!out || outCap <= 0) return;
    for (i = 0; i < len && p < outCap - 3; i++) {
        out[p++] = h[(data[i] >> 4) & 0xF];
        out[p++] = h[data[i] & 0xF];
    }
    out[p] = 0;
}

void HexDump(const BYTE *data, int len, char *out, int outCap)
{
    static const char *h = "0123456789ABCDEF";
    int i, p = 0;
    if (!out || outCap <= 0) return;
    for (i = 0; i < len; i++) {
        BYTE b = data[i];
        if ((i % 16) == 0) {
            char line[8];
            _snprintf(line, sizeof(line), "%04X:", i);
            p += _snprintf(out + p, outCap - p, "%s ", line);
            if (p >= outCap - 1) break;
        }
        out[p++] = h[(b >> 4) & 0xF];
        out[p++] = h[b & 0xF];
        out[p++] = ' ';
        if ((i % 16) == 15 || i == len - 1) {
            int j = i - (i % 16);
            out[p++] = ' ';
            for (; j <= i && p < outCap - 2; j++) {
                BYTE c = data[j];
                out[p++] = (c >= 0x20 && c < 0x7F) ? (char)c : '.';
            }
            if (p < outCap - 2) { out[p++] = '\r'; out[p++] = '\n'; }
        }
        if (p >= outCap - 64) break;
    }
    out[p] = 0;
}

DWORD ReadU32(const BYTE *p, int bigEndian)
{
    if (bigEndian) return ((DWORD)p[0] << 24) | ((DWORD)p[1] << 16) | ((DWORD)p[2] << 8) | p[3];
    return ((DWORD)p[3] << 24) | ((DWORD)p[2] << 16) | ((DWORD)p[1] << 8) | p[0];
}

WORD ReadU16(const BYTE *p, int bigEndian)
{
    if (bigEndian) return (WORD)(((WORD)p[0] << 8) | p[1]);
    return (WORD)(((WORD)p[1] << 8) | p[0]);
}

void WriteU32(BYTE *p, DWORD v, int bigEndian)
{
    if (bigEndian) {
        p[0] = (BYTE)(v >> 24); p[1] = (BYTE)(v >> 16);
        p[2] = (BYTE)(v >> 8);  p[3] = (BYTE)v;
    } else {
        p[3] = (BYTE)(v >> 24); p[2] = (BYTE)(v >> 16);
        p[1] = (BYTE)(v >> 8);  p[0] = (BYTE)v;
    }
}

void WriteU16(BYTE *p, WORD v, int bigEndian)
{
    if (bigEndian) { p[0] = (BYTE)(v >> 8); p[1] = (BYTE)v; }
    else           { p[1] = (BYTE)(v >> 8); p[0] = (BYTE)v; }
}

void TrimRight(char *s)
{
    int n;
    if (!s) return;
    n = (int)strlen(s);
    while (n > 0 && (s[n-1] == ' ' || s[n-1] == '\r' || s[n-1] == '\n' || s[n-1] == '\t')) s[--n] = 0;
}

int ACPToW(const char *src, int srcLen, wchar_t *dst, int dstCap)
{
    int n;
    if (!src || !dst || dstCap <= 0) return 0;
    if (srcLen < 0) srcLen = (int)strlen(src);
    n = MultiByteToWideChar(CP_ACP, 0, src, srcLen, dst, dstCap - 1);
    dst[n < dstCap - 1 ? n : dstCap - 1] = 0;
    return n;
}

int WToACP(const wchar_t *src, char *dst, int dstCap)
{
    int n;
    if (!src || !dst || dstCap <= 0) return 0;
    n = WideCharToMultiByte(CP_ACP, 0, src, -1, dst, dstCap - 1, NULL, NULL);
    dst[n < dstCap - 1 ? n : dstCap - 1] = 0;
    return n;
}

char *StrTok(char **cursor, const char *delim)
{
    char *start, *p;
    if (!cursor || !*cursor || !delim) return NULL;
    start = *cursor;
    p = start + strcspn(start, delim);
    if (*p) { *p = 0; *cursor = p + 1; }
    else *cursor = NULL;
    return start;
}

static const char *IniPath(void) { return "smgp_config.ini"; }

void CfgWriteInt(const char *key, int v)
{
    char buf[32];
    _snprintf(buf, sizeof(buf), "%d", v);
    WritePrivateProfileStringA("SMGP", key, buf, IniPath());
}

void CfgWriteStr(const char *key, const char *v)
{
    WritePrivateProfileStringA("SMGP", key, v ? v : "", IniPath());
}

int CfgReadInt(const char *key, int def)
{
    return GetPrivateProfileIntA("SMGP", key, def, IniPath());
}

void CfgReadStr(const char *key, const char *def, char *out, int cap)
{
    GetPrivateProfileStringA("SMGP", key, def, out, (DWORD)cap, IniPath());
}

int WCopy(wchar_t *dst, int cap, const wchar_t *src)
{
    int n = 0;
    if (!dst || cap <= 0) return 0;
    if (src) {
        while (n < cap - 1 && src[n]) { dst[n] = src[n]; n++; }
    }
    dst[n] = 0;
    return n;
}
