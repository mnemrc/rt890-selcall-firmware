#ifndef TASK_SELCALL_H
#define TASK_SELCALL_H

#include <stdbool.h>

extern bool gSelCallPending;

void Task_SelCall(void);
void SELCALL_ShowList(void);
// VOX icon, or the code of the last call nobody has looked at yet.
// With status channels also the own code and the last status sent, or a mark where keys 1-9 send one.
void SELCALL_DrawStatus(void);
void SELCALL_ClearMissed(void);
#if SELCALL_STATUS_CHANNELS
// Call with the complete frame in gDTMF_Input: keeps its status for the top bar
void SELCALL_NoteSent(void);
// The selected channel is one of the first SELCALL_STATUS_CHANNELS
bool SELCALL_OnStatusChannel(void);
// The status on screen waiting for the second press, 0 = none. Whatever replaces the dialog must clear it.
extern char gSelCallStatus;
// First press: shows the status. bConfirmed: sends 000*own*Digit on the current channel, without PTT.
void SELCALL_SendStatus(char Digit, bool bConfirmed);
#endif

#endif
