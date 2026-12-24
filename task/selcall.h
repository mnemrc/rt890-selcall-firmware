#ifndef TASK_SELCALL_H
#define TASK_SELCALL_H

#include <stdbool.h>

extern bool gSelCallPending;

void Task_SelCall(void);
void SELCALL_ShowList(void);
// VOX icon, or the code of the last call nobody has looked at yet.
// With status channels also own code and name, and on those channels the last status sent (the list name before the first one).
void SELCALL_DrawStatus(void);
void SELCALL_ClearMissed(void);
// Menu: who is using this radio, from the phonebook. The code is saved in DTMF contact 16.
uint8_t SELCALL_CountUsers(void);
uint8_t SELCALL_GetUser(void);
void SELCALL_SetUser(uint8_t Index);
void SELCALL_DrawUser(uint8_t Index);
#if SELCALL_ALARM_STATUS || defined(ENABLE_SELCALL_ACK)
#define SELCALL_KEEP_CALL
// Any key, before anything else: true if it stopped the alarm and must do nothing more.
bool SELCALL_KeyPressed(void);
#else
#define SELCALL_KeyPressed()	false
#endif
#ifdef ENABLE_SELCALL_ACK
// A call was just decoded: remembers the channel, the only one where it may be confirmed
void SELCALL_NoteCall(void);
#endif
#if SELCALL_STATUS_CHANNELS
// Call with the complete frame in gDTMF_Input: keeps its status for the top bar
void SELCALL_NoteSent(void);
// The selected channel is one of the first SELCALL_STATUS_CHANNELS
bool SELCALL_OnStatusChannel(void);
// A signal opened the squelch on the current VFO
void SELCALL_NoteSignal(void);
// The tone of the signal was recognized (ENABLE_HEARD_TONE)
void SELCALL_NoteVoice(void);
// Single display. Status channels: the last two radios heard, with their last status and its age.
// Other channels: the last channel with a signal, and how long the radio has been on. Y = top line of the free half.
void SELCALL_DrawPanel(uint8_t Y);
// Name of the status list in use. False if there is only one.
bool SELCALL_DrawListName(uint8_t X, uint8_t Y);
// Next status list, if there are two
void SELCALL_SwitchList(void);
// The status on screen waiting for the second press, 0 = none. Whatever replaces the dialog must clear it.
extern char gSelCallStatus;
// First press: shows the status. bConfirmed: sends 000*own*Digit on the current channel, without PTT.
void SELCALL_SendStatus(char Digit, bool bConfirmed);
#else
#define SELCALL_OnStatusChannel()	false
#endif

#endif
