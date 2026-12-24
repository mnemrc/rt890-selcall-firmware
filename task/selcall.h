#ifndef TASK_SELCALL_H
#define TASK_SELCALL_H

#include <stdbool.h>

extern bool gSelCallPending;

void Task_SelCall(void);
void SELCALL_ShowList(void);
// VOX icon, or the code of the last call nobody has looked at yet.
// On the status channels: own code, last status sent (or a mark before the first one), repeater icon.
void SELCALL_DrawStatus(void);
void SELCALL_ClearMissed(void);
// Menu: who is using this radio, from the phonebook. The code is saved in DTMF contact 16.
uint8_t SELCALL_CountUsers(void);
uint8_t SELCALL_GetUser(void);
void SELCALL_SetUser(uint8_t Index);
void SELCALL_DrawUser(uint8_t Index);
#if SELCALL_STATUS_CHANNELS
// Call with the complete frame in gDTMF_Input: keeps its status for the top bar
void SELCALL_NoteSent(void);
// The selected channel is one of the first SELCALL_STATUS_CHANNELS
bool SELCALL_OnStatusChannel(void);
// Single display: the last two radios heard, with their last status and its age. Y = top line of the free half.
void SELCALL_DrawRadios(uint8_t Y);
// The status on screen waiting for the second press, 0 = none. Whatever replaces the dialog must clear it.
extern char gSelCallStatus;
// First press: shows the status. bConfirmed: sends 000*own*Digit on the current channel, without PTT.
void SELCALL_SendStatus(char Digit, bool bConfirmed);
#else
#define SELCALL_OnStatusChannel()	false
#endif

#endif
