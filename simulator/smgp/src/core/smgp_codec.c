#include "smgp_codec.h"
#include "../util/util.h"
#include <wincrypt.h>
#include <stdarg.h>

/* ---------- helpers ---------- */
static int FieldValueBytes(const FieldDef *fd, const FieldVal *fv, int padZero)
{
    switch (fd->type) {
    case FT_INT: return fd->len;
    case FT_OCTET: return fd->len;
    case FT_VARBYTES: {
        int n = fv->sLen > 0 ? fv->sLen : (int)strlen(fv->s);
        return n;
    }
    case FT_DESTLIST: return fd->itemLen;
    default: return 0;
    }
}

int Codec_BodySize(const Msg *msg, const MsgDef *md, int padZero)
{
    int i, total = 0;
    if (!md || !md->fields) return 0;
    for (i = 0; i < md->fieldCount; i++) {
        const FieldDef *fd = &md->fields[i];
        const FieldVal *fv = &msg->fields[i];
        if (fd->type == FT_DESTLIST) {
            int count = (int)msg->fields[fd->countField].u;
            if (count < 0) count = 0;
            if (count > MAX_DESTS) count = MAX_DESTS;
            total += count * fd->itemLen;
        } else if (fd->type == FT_VARBYTES) {
            int n = fv->sLen > 0 ? fv->sLen : (int)strlen(fv->s);
            if (n > fd->len) n = fd->len;
            total += n;
        } else {
            total += fd->len;
        }
    }
    for (i = 0; i < msg->tlvCount; i++) {
        total += 4 + msg->tlvs[i].len;
    }
    return total;
}

int Codec_Encode(const Msg *msg, const MsgDef *md, BYTE *out, int outCap, int bigEndian, int padZero, int autoLen)
{
    int p = 0;
    int i, j;
    if (!msg || !md || !out) return -1;

    /* header placeholder */
    if (p + 12 > outCap) return -1;
    WriteU32(out + p, 0, bigEndian); p += 4;                 /* PacketLength patched later */
    WriteU32(out + p, md->reqId, bigEndian); p += 4;         /* RequestID */
    WriteU32(out + p, msg->seqId, bigEndian); p += 4;        /* SequenceID */

    if (md->fields) {
        for (i = 0; i < md->fieldCount; i++) {
            const FieldDef *fd = &md->fields[i];
            const FieldVal *fv = &msg->fields[i];
            switch (fd->type) {
            case FT_INT: {
                int n = fd->len;
                DWORD v = fv->u;
                if (p + n > outCap) return -1;
                if (n == 1) out[p] = (BYTE)v;
                else if (n == 2) WriteU16(out + p, (WORD)v, bigEndian);
                else if (n == 4) WriteU32(out + p, v, bigEndian);
                else memset(out + p, 0, n);
                p += n;
                break;
            }
            case FT_OCTET: {
                int n = fd->len;
                int slen = fv->sLen > 0 ? fv->sLen : (int)strlen(fv->s);
                if (p + n > outCap) return -1;
                memset(out + p, 0, n);
                if (slen > n) slen = n;
                if (slen > 0) memcpy(out + p, fv->s, slen);
                p += n;
                break;
            }
            case FT_VARBYTES: {
                int n = fv->sLen > 0 ? fv->sLen : (int)strlen(fv->s);
                int idx = fd->countField;
                if (n > fd->len) n = fd->len;
                if (n < 0) n = 0;
                /* sync the length field */
                if (idx >= 0 && idx < md->fieldCount) {
                    /* length field already written earlier; patch it in place is not possible
                       generically, so we require caller to have set it. We still write n bytes. */
                }
                if (p + n > outCap) return -1;
                if (n > 0) memcpy(out + p, fv->s, n);
                p += n;
                break;
            }
            case FT_DESTLIST: {
                int count = (int)msg->fields[fd->countField].u;
                char buf[FIELD_BUF];
                char *cursor = buf;
                if (count < 0) count = 0;
                if (count > MAX_DESTS) count = MAX_DESTS;
                strncpy(buf, fv->s, FIELD_BUF - 1); buf[FIELD_BUF - 1] = 0;
                for (j = 0; j < count; j++) {
                    char *tok;
                    int slen;
                    if (p + fd->itemLen > outCap) return -1;
                    tok = StrTok(&cursor, ",;\r\n ");
                    memset(out + p, 0, fd->itemLen);
                    if (tok) {
                        slen = (int)strlen(tok);
                        if (slen > fd->itemLen) slen = fd->itemLen;
                        if (slen > 0) memcpy(out + p, tok, slen);
                    }
                    p += fd->itemLen;
                }
                break;
            }
            default: break;
            }
        }
    }

    /* TLV */
    if (md->hasTlv) {
        for (i = 0; i < msg->tlvCount; i++) {
            const TLVVal *tv = &msg->tlvs[i];
            if (p + 4 + tv->len > outCap) return -1;
            WriteU16(out + p, tv->tag, bigEndian); p += 2;
            WriteU16(out + p, tv->len, bigEndian); p += 2;
            if (tv->len > 0) memcpy(out + p, tv->value, tv->len);
            p += tv->len;
        }
    }

    if (autoLen) WriteU32(out, (DWORD)p, bigEndian);
    return p;
}

int Codec_VerifyLength(BYTE *data, int len, int bigEndian, int autoFix)
{
    DWORD declared;
    if (!data || len < 12) return -1;
    declared = ReadU32(data, bigEndian);
    if ((int)declared == len) return 0;
    if (autoFix) { WriteU32(data, (DWORD)len, bigEndian); return 0; }
    return -1;
}

int Codec_Decode(const BYTE *data, int len, Msg *msg, int bigEndian)
{
    int p = 12;
    int i, j;
    DWORD declared;
    const MsgDef *md;

    if (!data || !msg || len < 12) return -1;
    memset(msg, 0, sizeof(*msg));

    declared = ReadU32(data, bigEndian);
    msg->reqId = ReadU32(data + 4, bigEndian);
    msg->seqId = ReadU32(data + 8, bigEndian);

    /* raw copy */
    msg->raw = (BYTE *)malloc(len ? len : 1);
    if (!msg->raw) return -1;
    memcpy(msg->raw, data, len);
    msg->rawLen = len;

    md = MsgDef_ByReqId(msg->reqId);
    if (!md || !md->fields) return 0;   /* header-only or unknown: raw still valid */

    for (i = 0; i < md->fieldCount; i++) {
        const FieldDef *fd = &md->fields[i];
        FieldVal *fv = &msg->fields[i];
        fv->index = i;
        switch (fd->type) {
        case FT_INT: {
            if (p + fd->len > len) return -1;
            if (fd->len == 1) fv->u = data[p];
            else if (fd->len == 2) fv->u = ReadU16(data + p, bigEndian);
            else if (fd->len == 4) fv->u = ReadU32(data + p, bigEndian);
            else fv->u = 0;
            p += fd->len;
            break;
        }
        case FT_OCTET: {
            if (p + fd->len > len) return -1;
            /* find real length (strip trailing 0x00) */
            int real = fd->len;
            while (real > 0 && data[p + real - 1] == 0) real--;
            fv->sLen = real;
            if (real > FIELD_BUF - 1) real = FIELD_BUF - 1;
            memcpy(fv->s, data + p, real);
            fv->s[real] = 0;
            p += fd->len;
            break;
        }
        case FT_VARBYTES: {
            int idx = fd->countField;
            int n = 0;
            if (idx >= 0 && idx < md->fieldCount) n = (int)msg->fields[idx].u;
            if (n < 0) n = 0;
            if (n > fd->len) n = fd->len;
            if (p + n > len) n = len - p;
            if (n < 0) n = 0;
            fv->sLen = n;
            memcpy(fv->s, data + p, n);
            fv->s[n] = 0;
            p += n;
            break;
        }
        case FT_DESTLIST: {
            int count = (int)msg->fields[fd->countField].u;
            int off = 0;
            if (count < 0) count = 0;
            if (count > MAX_DESTS) count = MAX_DESTS;
            for (j = 0; j < count; j++) {
                int real;
                if (p + fd->itemLen > len) break;
                real = fd->itemLen;
                while (real > 0 && data[p + real - 1] == 0) real--;
                if (off + real + 2 < FIELD_BUF) {
                    if (off > 0) { fv->s[off++] = ';'; }
                    memcpy(fv->s + off, data + p, real);
                    off += real;
                }
                p += fd->itemLen;
            }
            fv->s[off] = 0;
            fv->sLen = off;
            break;
        }
        default: break;
        }
    }

    /* TLV parse: remaining bytes after declared body, or up to declared length */
    if (md->hasTlv && p + 4 <= len) {
        int limit = (declared > 0 && (int)declared <= len) ? (int)declared : len;
        while (p + 4 <= limit && msg->tlvCount < MAX_TLV) {
            WORD tag = ReadU16(data + p, bigEndian);
            WORD tlen = ReadU16(data + p + 2, bigEndian);
            TLVVal *tv = &msg->tlvs[msg->tlvCount];
            p += 4;
            if (tlen > 256) break;
            if (p + tlen > limit) break;
            tv->tag = tag; tv->len = tlen;
            memcpy(tv->value, data + p, tlen);
            p += tlen;
            msg->tlvCount++;
        }
    }
    return 0;
}

/* ---------- field formatting ---------- */
void Codec_FormatField(const FieldDef *fd, const FieldVal *fv, char *out, int cap, int showEnum)
{
    if (!fd || !fv || !out || cap <= 0) return;
    out[0] = 0;
    if (fd->type == FT_INT) {
        _snprintf(out, cap, "%lu", fv->u);
        if (showEnum && fd->enums) {
            int i;
            for (i = 0; fd->enums[i].label && i < 1000; i++) {
                if (fd->enums[i].v == 0xFFFFFFFF) break;
                if (fd->enums[i].v == fv->u) {
                    char lbl[128];
                    WToACP(fd->enums[i].label, lbl, sizeof(lbl));
                    _snprintf(out + strlen(out), cap - strlen(out), " (%s)", lbl);
                    break;
                }
            }
        }
    } else {
        strncpy(out, fv->s, cap - 1);
        out[cap - 1] = 0;
    }
}

void Codec_ParseField(const FieldDef *fd, FieldVal *fv, const char *text)
{
    if (!fd || !fv || !text) return;
    if (fd->type == FT_INT) {
        /* accept leading decimal digits; ignore "(...)" suffix */
        fv->u = (DWORD)strtoul(text, NULL, 0);
        fv->s[0] = 0;
        fv->sLen = 0;
    } else {
        strncpy(fv->s, text, FIELD_BUF - 1);
        fv->s[FIELD_BUF - 1] = 0;
        fv->sLen = (int)strlen(fv->s);
        fv->u = 0;
    }
}

/* ---------- default message ---------- */
void Codec_InitMsg(Msg *msg, const MsgDef *md, DWORD seqId, const Config *cfg)
{
    int i;
    memset(msg, 0, sizeof(*msg));
    msg->seqId = seqId;
    if (!md || !md->fields) return;
    for (i = 0; i < md->fieldCount; i++) {
        const FieldDef *fd = &md->fields[i];
        FieldVal *fv = &msg->fields[i];
        fv->index = i;
        fv->u = 0;
        fv->s[0] = 0;
        fv->sLen = 0;
        switch (fd->type) {
        case FT_INT:
            if (strcmp(fd->name, "ClientVersion") == 0) fv->u = cfg ? cfg->clientVersion : 0x13;
            else if (strcmp(fd->name, "ServerVersion") == 0) fv->u = cfg ? cfg->serverVersion : 0x13;
            else if (strcmp(fd->name, "LoginMode") == 0) fv->u = cfg ? cfg->loginMode : 2;
            else if (strcmp(fd->name, "MsgType") == 0) fv->u = 6;
            else if (strcmp(fd->name, "NeedReport") == 0) fv->u = 1;
            else if (strcmp(fd->name, "MsgFormat") == 0) fv->u = 0;
            else if (strcmp(fd->name, "Status") == 0) fv->u = cfg ? cfg->defaultStatus : 0;
            break;
        case FT_OCTET:
            if (strcmp(fd->name, "ClientID") == 0 && cfg) strncpy(fv->s, cfg->clientId, FIELD_BUF - 1);
            else if (strcmp(fd->name, "ServiceID") == 0) strncpy(fv->s, "SVC001", FIELD_BUF - 1);
            else if (strcmp(fd->name, "FeeType") == 0) strncpy(fv->s, "02", FIELD_BUF - 1);
            else if (strcmp(fd->name, "FeeCode") == 0) strncpy(fv->s, "000100", FIELD_BUF - 1);
            else if (strcmp(fd->name, "SrcTermID") == 0) strncpy(fv->s, "1069", FIELD_BUF - 1);
            fv->sLen = (int)strlen(fv->s);
            break;
        default: break;
        }
    }
    msg->fieldCount = md->fieldCount;
}

/* ---------- status report ---------- */
int StatusReport_Build(const char *msgId, const char *submitDate, const char *doneDate,
                       const char *stat, int err, const char *text, char *out, int cap)
{
    if (!out || cap <= 0) return 0;
    return _snprintf(out, cap,
        "id:%s sub:001 dlvrd:001 submit date:%s done date:%s stat:%s err:%03d Text:%s",
        msgId ? msgId : "0000000000",
        submitDate ? submitDate : "0000000000",
        doneDate ? doneDate : "0000000000",
        stat ? stat : "DELIVRD", err, text ? text : "");
}

void StatusReport_Parse(const char *s, char *msgId, int msgIdCap, char *stat, int statCap, int *err)
{
    const char *p;
    if (!s) return;
    if (msgId && (p = strstr(s, "id:")) != NULL) {
        p += 3;
        int n = 0;
        while (*p && *p != ' ' && n < msgIdCap - 1) msgId[n++] = *p++;
        msgId[n] = 0;
    }
    if (stat && (p = strstr(s, "stat:")) != NULL) {
        p += 5;
        int n = 0;
        while (*p && *p != ' ' && n < statCap - 1) stat[n++] = *p++;
        stat[n] = 0;
    }
    if (err && (p = strstr(s, "err:")) != NULL) {
        *err = atoi(p + 4);
    }
}

/* ---------- auth via CryptoAPI ---------- */
static void MD5_Bytes(const BYTE *data, DWORD len, BYTE out[16])
{
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    DWORD outLen = 16;
    out[0] = 0;
    if (!CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) return;
    if (CryptCreateHash(hProv, CALG_MD5, 0, 0, &hHash)) {
        if (CryptHashData(hHash, data, len, 0)) CryptGetHashParam(hHash, HP_HASHVAL, out, &outLen, 0);
        CryptDestroyHash(hHash);
    }
    CryptReleaseContext(hProv, 0);
}

DWORD Auth_MakeTimestamp(void)
{
    SYSTEMTIME st;
    char buf[16];
    DWORD v;
    GetLocalTime(&st);
    _snprintf(buf, sizeof(buf), "%02d%02d%02d%02d%02d",
              st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    v = (DWORD)strtoul(buf, NULL, 10);
    return v;
}

void Auth_Client(const Config *cfg, DWORD timestamp, BYTE out[16])
{
    BYTE buf[8 + 7 + 16 + 16];
    int p = 0;
    char ts[16];
    memset(buf, 0, sizeof(buf));
    if (cfg) memcpy(buf + p, cfg->clientId, min(8, (int)strlen(cfg->clientId)));
    p = 8;
    p += 7; /* 7 zero bytes */
    if (cfg) {
        int sl = (int)strlen(cfg->sharedSecret);
        if (sl > 15) sl = 15;
        memcpy(buf + p, cfg->sharedSecret, sl); p += sl;
    }
    _snprintf(ts, sizeof(ts), "%010lu", timestamp);
    memcpy(buf + p, ts, 10); p += 10;
    MD5_Bytes(buf, p, out);
}

void Auth_Server(int status, const BYTE authClient[16], const Config *cfg, BYTE out[16])
{
    BYTE buf[4 + 16 + 16];
    int p = 0;
    WriteU32(buf, (DWORD)status, 1);
    p = 4;
    if (authClient) { memcpy(buf + p, authClient, 16); p += 16; }
    if (cfg) {
        int sl = (int)strlen(cfg->sharedSecret);
        if (sl > 15) sl = 15;
        memcpy(buf + p, cfg->sharedSecret, sl); p += sl;
    }
    MD5_Bytes(buf, p, out);
}
