#ifndef TASK_SELCALL_H
#define TASK_SELCALL_H

#include <stdbool.h>

extern bool gSelCallPending;

void Task_SelCall(void);
void SELCALL_ShowList(void);
// VOX icon, or the code of the last call nobody has looked at yet
void SELCALL_DrawStatus(void);
void SELCALL_ClearMissed(void);
#if SELCALL_STATUS_CHANNEL
// Sends 000*own*Digit on the current channel, without PTT
void SELCALL_SendStatus(char Digit);
#endif

#endif
