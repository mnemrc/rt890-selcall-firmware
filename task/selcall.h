#ifndef TASK_SELCALL_H
#define TASK_SELCALL_H

#include <stdbool.h>

extern bool gSelCallPending;

void Task_SelCall(void);
void SELCALL_ShowList(void);
// VOX icon, or the code of the last call nobody has looked at yet.
// With status channels also the own code, and a mark where keys 1-9 send a status.
void SELCALL_DrawStatus(void);
void SELCALL_ClearMissed(void);
#if SELCALL_STATUS_CHANNELS
// The selected channel is one of the first SELCALL_STATUS_CHANNELS
bool SELCALL_OnStatusChannel(void);
// Sends 000*own*Digit on the current channel, without PTT
void SELCALL_SendStatus(char Digit);
#endif

#endif
