#ifndef SMGP_MOCK_ENGINE_H
#define SMGP_MOCK_ENGINE_H

#include "../app.h"

void Mock_Init(void);
void Mock_Save(void);
void Mock_Load(void);
void Mock_ResetDefaults(void);
int  Mock_AddRule(void);
void Mock_DeleteRule(int idx);
void Mock_Move(int idx, int delta);

/* find first matching enabled rule for message; returns index or -1 */
int  Mock_Match(Session *s, Msg *msg);

/* execute a rule against a message (sends responses etc.) */
void Mock_Execute(int sessionIndex, Session *s, Msg *msg, int ruleIndex);

/* apply: match + execute, with re-entrancy guard */
void Mock_Apply(int sessionIndex, Session *s, Msg *msg);

/* rule field name options for UI */
const char *Mock_FieldName(int fieldIndex);

#endif /* SMGP_MOCK_ENGINE_H */
