#ifndef SMGP_CODEC_H
#define SMGP_CODEC_H

#include "smgp_msg.h"

/* Encode a Msg into raw bytes. Returns length or -1 on error.
   pktLenOffset receives the offset of PacketLength for later rewrite. */
int Codec_Encode(const Msg *msg, const MsgDef *md, BYTE *out, int outCap, int bigEndian, int padZero, int autoLen);

/* Decode raw bytes into a Msg (raw buffer is duplicated into msg->raw).
   Returns 0 on success, -1 on error. */
int Codec_Decode(const BYTE *data, int len, Msg *msg, int bigEndian);

/* Compute required body size for a message given current field values */
int Codec_BodySize(const Msg *msg, const MsgDef *md, int padZero);

/* Verify / recompute PacketLength */
int Codec_VerifyLength(BYTE *data, int len, int bigEndian, int autoFix);

/* Build a default Msg for a MsgDef (fills sane default values) */
void Codec_InitMsg(Msg *msg, const MsgDef *md, DWORD seqId, const Config *cfg);

/* format a field value to display string; returns enum label appended */
void Codec_FormatField(const FieldDef *fd, const FieldVal *fv, char *out, int cap, int showEnum);

/* parse a field display string back into a FieldVal */
void Codec_ParseField(const FieldDef *fd, FieldVal *fv, const char *text);

/* status report helpers */
int  StatusReport_Build(const char *msgId, const char *submitDate, const char *doneDate,
                        const char *stat, int err, const char *text, char *out, int cap);
void StatusReport_Parse(const char *s, char *msgId, int msgIdCap, char *stat, int statCap, int *err);

/* MD5 auth helpers */
void Auth_Client(const Config *cfg, DWORD timestamp, BYTE out[16]);
void Auth_Server(int status, const BYTE authClient[16], const Config *cfg, BYTE out[16]);
DWORD Auth_MakeTimestamp(void);

#endif /* SMGP_CODEC_H */
