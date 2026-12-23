#include "app/radio.h"
#include "driver/beep.h"
#include "driver/delay.h"
#include "driver/speaker.h"
#include "helper/helper.h"
#include "helper/selcall.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "task/selcall.h"
#include "ui/gfx.h"
#include "ui/helper.h"

bool gSelCallPending;

static uint8_t ListIndex;

static void Show(uint8_t Index)
{
	char Line[SELCALL_LINE_LEN];
	const SelCall_Entry_t *pEntry = SELCALL_Get(Index);
	const char *pName = SELCALL_Name(pEntry->From);
	const uint8_t Length = pEntry->All ? 9 : 3;	// of the word before the name

	UI_DrawDialog();
	gColorForeground = COLOR_FOREGROUND;
	if (SELCALL_Count() == 0) {
		UI_DrawString(10, 48, "Nessuna chiamata", 16);
	} else {
		UI_DrawString(10, 54, pEntry->All ? "TUTTI da " : "Da ", Length);
		SELCALL_FormatAge(Line, Index, gTimeSinceBoot);
		UI_DrawString(10, 38, Line, SELCALL_LINE_LEN);
		UI_DrawString(124, 38, pEntry->From, SELCALL_CODE_LEN);
		gColorForeground = COLOR_GREEN;
		UI_DrawString(10 + Length * 8, 54, pName ? pName : pEntry->From, pName ? SELCALL_NAME_LEN : SELCALL_CODE_LEN);
	}
	gRedrawScreen = true;
	VOX_Timer = 10000;
}

// Rings once the caller has released the PTT, so the voice is never covered.
void Task_SelCall(void)
{
	if (!gSelCallPending || gRadioMode != RADIO_MODE_QUIET || gScreenMode != SCREEN_MAIN
			|| gDTMF_InputMode || gFrequencyDetectMode || gFlashlightMode || gReceptionMode) {
		return;
	}
	gSelCallPending = false;
	SCREEN_TurnOn();
	ListIndex = 0;
	Show(0);
	// Not BEEP_Play(): the alert must sound with the key beep off too.
	BEEP_Enable();
	SPEAKER_TurnOn(SPEAKER_OWNER_SYSTEM);
	for (uint8_t i = 0; i < 6; i++) {
		BEEP_SetFrequency((i & 1) ? 1400 : 1000);
		DELAY_WaitMS(120);
	}
	BEEP_Disable();
}

// Each press while the dialog is up goes one call back.
void SELCALL_ShowList(void)
{
	if (VOX_Timer == 0 || !gRedrawScreen || ++ListIndex >= SELCALL_Count()) {
		ListIndex = 0;
	}
	Show(ListIndex);
}
