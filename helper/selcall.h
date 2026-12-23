/* DTMF selective calling: hardware independent logic.
 * Frame: DDD*MMM (called*caller). DDD = 000 calls everyone. */
#ifndef SELCALL_H
#define SELCALL_H

#include <stdbool.h>
#include <stdint.h>

#define SELCALL_CODE_LEN	3
#define SELCALL_FRAME_LEN	7
#define SELCALL_HISTORY		8
#define SELCALL_GAP_MS		1500	/* longest pause between two digits */
#define SELCALL_REPEAT_MS	10000	/* same call repeated: refreshed, not added */
#define SELCALL_LINE_LEN	14
#define SELCALL_NAME_LEN	8

typedef struct {
	uint32_t Time;
	char From[SELCALL_CODE_LEN];
	bool All;
} SelCall_Entry_t;

/* Sets the own code. Unless it is 3 digits (and not 000) selective calling stays off. */
bool SELCALL_SetOwn(const char *pCode, uint8_t Length);
bool SELCALL_Enabled(void);
/* One decoded digit. True when it completes a call addressed to this radio. */
bool SELCALL_Feed(char Digit, uint32_t Now);
/* Appends *MMM when pInput holds just 3 digits. Returns the new length. */
uint8_t SELCALL_BuildCall(char *pInput, uint8_t Length, uint8_t Size);
uint8_t SELCALL_Count(void);
/* 0 = the latest */
const SelCall_Entry_t *SELCALL_Get(uint8_t Index);
/* Phonebook name (selcall_names.h), SELCALL_NAME_LEN characters. 0 if unknown. */
const char *SELCALL_Name(const char *pCode);
/* "1/3 12m ago   ": always SELCALL_LINE_LEN characters, no terminator */
void SELCALL_FormatAge(char *pOut, uint8_t Index, uint32_t Now);

#endif
