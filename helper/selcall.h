/* DTMF selective calling: hardware independent logic.
 * Frame: DDD*MMM (called*caller), or DDD*MMM*S with a status 1-9, or DDD*MMM#S and DDD*MMMAS with one of the second and third list. DDD = 000 calls everyone.
 * DDD#MMM*S (or #S, AS): MMM confirms to DDD that it received that status. */
#ifndef SELCALL_H
#define SELCALL_H

#include <stdbool.h>
#include <stdint.h>

#define SELCALL_CODE_LEN	3
#define SELCALL_FRAME_LEN	7
#define SELCALL_CALL_LEN	9	/* frame with status */
#define SELCALL_HISTORY		8
#define SELCALL_GAP_MS		1500	/* longest pause between two digits */
#define SELCALL_REPEAT_MS	10000	/* same call repeated: refreshed, not added */
#define SELCALL_LINE_LEN	14
#define SELCALL_NAME_LEN	8
#define SELCALL_STATUS_LEN	14
#define SELCALL_ROGER_LEN	6

typedef struct {
	uint32_t Time;
	char From[SELCALL_CODE_LEN];
	bool All;
	char Status;	/* '1'-'9', 'A'-'I' = second list, 'J'-'R' = third, 0 = none */
} SelCall_Entry_t;

/* Sets the own code. Unless it is 3 digits (and not 000) selective calling stays off. */
bool SELCALL_SetOwn(const char *pCode, uint8_t Length);
bool SELCALL_Enabled(void);
/* SELCALL_CODE_LEN digits, no terminator */
const char *SELCALL_Own(void);
/* One decoded digit. True when it completes a call addressed to this radio. */
bool SELCALL_Feed(char Digit, uint32_t Now);
/* Turns DDD into DDD*MMM and DDD*S into DDD*MMM*S, leaves the rest alone. Returns the new length. */
uint8_t SELCALL_BuildCall(char *pInput, uint8_t Length, uint8_t Size);
/* The radio that confirmed this status of ours, SELCALL_CODE_LEN digits. 0 if there is none; reading it clears it. */
const char *SELCALL_TakeAck(char Status);
uint8_t SELCALL_Count(void);
/* 0 = the latest */
const SelCall_Entry_t *SELCALL_Get(uint8_t Index);
/* This caller also has a newer entry */
bool SELCALL_IsRepeat(uint8_t Index);
/* Nth used entry of the phonebook, and its code. 0 past the last one. */
const char *SELCALL_Entry(uint8_t N, char *pCode);
/* Phonebook name (selcall_names.h), SELCALL_NAME_LEN characters. 0 if unknown. */
const char *SELCALL_Name(const char *pCode);
/* Text of a status (selcall_status.h), SELCALL_STATUS_LEN characters. 0 if there is none. */
const char *SELCALL_Status(char Code);
/* Status lists in selcall_status.h, 1-3 */
uint8_t SELCALL_CountLists(void);
/* '*', '#' and 'A' pick the first, second and third list. 0 if there is no such status. */
char SELCALL_StatusCode(char Separator, char Digit);
/* The opposite: writes separator and digit */
void SELCALL_PutStatus(char *pOut, char Status);
/* Status text while dialing DDD*S. 0 for any other input. */
const char *SELCALL_InputStatus(const char *pInput, uint8_t Length);
/* Fills in the SELCALL_ROGER_LEN frequencies (Hz) of this radio's own roger melody. False without an own code. */
bool SELCALL_Roger(uint16_t *pTones);
/* "12m" or " 3h", 3 characters */
void SELCALL_FormatTime(char *pOut, uint32_t Ms);
/* "1/3 12m ago   ": always SELCALL_LINE_LEN characters, no terminator */
void SELCALL_FormatAge(char *pOut, uint8_t Index, uint32_t Now);

#endif
