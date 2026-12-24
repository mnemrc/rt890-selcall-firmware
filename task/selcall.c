#include "app/radio.h"
#include "driver/beep.h"
#include "driver/delay.h"
#include "driver/speaker.h"
#include "helper/dtmf.h"
#include "helper/helper.h"
#include "helper/selcall.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/selcall.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/menu.h"

bool gSelCallPending;
#if SELCALL_STATUS_CHANNELS
char gSelCallStatus;
#endif

static uint8_t ListIndex;
static bool bMissed;

#if SELCALL_STATUS_CHANNELS
static char LastSent;	// last status sent, 0 = none
static char HeardName[10];
static uint32_t HeardTime;

static const char *ListName(void)
{
	static const char Lists[2][SELCALL_STATUS_LEN + 1] = {
#include "helper/selcall_lists.h"
	};

	return Lists[!gExtendedSettings.FirstStatusList];
}

// The small font has no lower case
static void DrawUpper(uint8_t X, uint8_t Y, const char *pText, uint8_t Length)
{
	for (uint8_t i = 0; i < Length; i++) {
		UI_DrawSmallCharacter(X + i * 6, Y, pText[i] >= 'a' && pText[i] <= 'z' ? pText[i] - 32 : pText[i]);
	}
}

bool SELCALL_DrawListName(uint8_t X, uint8_t Y)
{
	if (!SELCALL_Status('A')) {
		return false;
	}
	gColorForeground = COLOR_GREEN;
	DrawUpper(X, Y, ListName(), SELCALL_STATUS_LEN);

	return true;
}

void SELCALL_NoteSent(void)
{
	const char *pFrame = gDTMF_Input.String;

	if (gDTMF_Input.Length == SELCALL_CALL_LEN && pFrame[3] == '*' && SELCALL_StatusCode(pFrame[7], pFrame[8])) {
		LastSent = SELCALL_StatusCode(pFrame[7], pFrame[8]);
		SELCALL_DrawStatus();
	}
}

void SELCALL_NoteHeard(void)
{
	for (uint8_t i = 0; i < sizeof(HeardName); i++) {
		HeardName[i] = gVfoState[gCurrentVfo].Name[i];
	}
	HeardTime = gTimeSinceBoot;
}

static void DrawRow(uint8_t Y, const char *pLabel, const char *pText, const char *pTime)
{
	gColorForeground = COLOR_GREEN;
	DrawUpper(3, Y - 4, pLabel, SELCALL_NAME_LEN);
	gColorForeground = COLOR_FOREGROUND;
	UI_DrawString(53, Y + 7, pText, 11);
	gColorForeground = COLOR_GREY;
	DrawUpper(142, Y - 4, pTime, 3);
	gColorForeground = COLOR_FOREGROUND;
}

void SELCALL_DrawPanel(uint8_t Y)
{
	uint8_t Index = 0;

	if (!SELCALL_OnStatusChannel()) {
		char Text[] = "nessuno    ";
		char Time[] = "   ";

		if (HeardTime) {
			const bool bName = HeardName[0] > ' ' && HeardName[0] < 0x7F;

			for (uint8_t i = 0; i < sizeof(HeardName); i++) {
				Text[i] = bName ? HeardName[i] : "frequenza "[i];
			}
			SELCALL_FormatTime(Time, gTimeSinceBoot - HeardTime);
		}
		DrawRow(Y, "SENTITO ", Text, Time);
		SELCALL_FormatTime(Time, gTimeSinceBoot);
		DrawRow(Y - 19, "ACCESA  ", "           ", Time);
		return;
	}
	for (uint8_t Row = 0; Row < 2; Row++) {
		char Line[] = "              ";
		char Code[SELCALL_NAME_LEN];
		const char *pName = Row ? Line : "RADIO   ";
		const char *pStatus = Row ? Line : "nessuna       ";

		while (Index < SELCALL_Count() && SELCALL_IsRepeat(Index)) {
			Index++;
		}
		if (Index < SELCALL_Count()) {
			const SelCall_Entry_t *pEntry = SELCALL_Get(Index);

			SELCALL_FormatAge(Line, Index++, gTimeSinceBoot);
			pName = SELCALL_Name(pEntry->From);
			if (!pName) {
				for (uint8_t i = 0; i < SELCALL_NAME_LEN; i++) {
					Code[i] = i < SELCALL_CODE_LEN ? pEntry->From[i] : ' ';
				}
				pName = Code;
			}
			pStatus = SELCALL_Status(pEntry->Status);
			if (!pStatus) {
				pStatus = "Chiamata      ";
			}
		}
		DrawRow(Y - Row * 19, pName, pStatus, Line + 4);
	}
}

// The code in the corner gives way to the lock, and to the scan icon that UI_DrawScan() puts there.
static void DrawOwn(void)
{
	const bool bStunned = gSettings.DtmfState == DTMF_STATE_STUNNED;
	const bool bLock = bStunned || gSettings.Lock;
	const char *pName = SELCALL_Name(SELCALL_Own());

	if (!gScannerMode) {
		UI_DrawStatusIcon(STATUS_LOCK_X, ICON_LOCK, bLock, bStunned ? COLOR_RED : COLOR_FOREGROUND);
		DISPLAY_DrawRectangle0(STATUS_LOCK_X + 8, 85, 12, 10, gColorBackground);
		if (!bLock && SELCALL_Enabled()) {
			gColorForeground = COLOR_FOREGROUND;
			UI_DrawSmallString(STATUS_LOCK_X, 86, SELCALL_Own(), SELCALL_CODE_LEN);
		}
	}
	gColorForeground = COLOR_BLUE;
	UI_DrawSmallString(22, 86, SELCALL_Enabled() && pName ? pName : "        ", SELCALL_NAME_LEN);
}
#endif

void SELCALL_DrawStatus(void)
{
	uint8_t X = 82;

#if SELCALL_STATUS_CHANNELS
	DrawOwn();
	if (SELCALL_OnStatusChannel()) {
		X = 120;
		DISPLAY_DrawRectangle0(72, 85, 66, 10, gColorBackground);
		gColorForeground = LastSent ? COLOR_FOREGROUND : COLOR_GREEN;
		DrawUpper(72, 86, LastSent ? SELCALL_Status(LastSent) : ListName(), 11);
		if (gSettings.RepeaterMode && !bMissed) {
			UI_DrawStatusIcon(123, gSettings.RepeaterMode == 1 ? ICON_TR : ICON_RR, true, COLOR_FOREGROUND);
		}
	} else
#endif
	UI_DrawStatusIcon(80, ICON_VOX, gSettings.Vox && !bMissed, COLOR_FOREGROUND);
	if (bMissed) {
		gColorForeground = COLOR_GREEN;
		UI_DrawSmallString(X, 86, SELCALL_Get(0)->From, SELCALL_CODE_LEN);
	}
	gColorForeground = COLOR_FOREGROUND;
}

void SELCALL_ClearMissed(void)
{
	if (bMissed) {
		bMissed = false;
		if (gScreenMode == SCREEN_MAIN) {
			SELCALL_DrawStatus();
		}
	}
}

static void Show(uint8_t Index)
{
	char Line[SELCALL_LINE_LEN];
	const SelCall_Entry_t *pEntry = SELCALL_Get(Index);
	const char *pName = SELCALL_Name(pEntry->From);
	const char *pStatus = SELCALL_Status(pEntry->Status);
	const uint8_t Length = pEntry->All ? 9 : 3;	// of the word before the name

#if SELCALL_STATUS_CHANNELS
	gSelCallStatus = 0;
#endif
	// Like UI_DrawDialog(), one line taller
	DISPLAY_Fill(4, 156, 19, 77, COLOR_BACKGROUND);
	UI_DrawFrame(4, 156, 19, 77, 2, COLOR_BLUE);
	gColorForeground = COLOR_FOREGROUND;
	if (SELCALL_Count() == 0) {
		UI_DrawString(10, 48, "Nessuna chiamata", 16);
	} else {
		UI_DrawString(10, 70, pEntry->All ? "TUTTI da " : "Da ", Length);
		UI_DrawString(10, 54, pStatus ? pStatus : "Chiamata      ", SELCALL_STATUS_LEN);
		SELCALL_FormatAge(Line, Index, gTimeSinceBoot);
		UI_DrawString(10, 38, Line, SELCALL_LINE_LEN);
		UI_DrawString(124, 38, pEntry->From, SELCALL_CODE_LEN);
		gColorForeground = COLOR_GREEN;
		UI_DrawString(10 + Length * 8, 70, pName ? pName : pEntry->From, pName ? SELCALL_NAME_LEN : SELCALL_CODE_LEN);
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
	bMissed = true;
	SELCALL_DrawStatus();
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
	SELCALL_ClearMissed();
	if (VOX_Timer == 0 || !gRedrawScreen || ++ListIndex >= SELCALL_Count()) {
		ListIndex = 0;
	}
	Show(ListIndex);
}

#if SELCALL_STATUS_CHANNELS
bool SELCALL_OnStatusChannel(void)
{
	return SELCALL_Enabled() && WORKMODE(gSettings.CurrentVfo)
		&& gSettings.VfoChNo[gSettings.CurrentVfo] < SELCALL_STATUS_CHANNELS;
}

static void DrawStatusDialog(const char *pTitle, uint8_t Length, const char *pStatus)
{
	UI_DrawDialog();
	gColorForeground = COLOR_FOREGROUND;
	UI_DrawString(10, 54, pTitle, Length);
	gColorForeground = COLOR_GREEN;
	UI_DrawString(10, 38, pStatus, SELCALL_STATUS_LEN);
	gRedrawScreen = true;
}

void SELCALL_SwitchList(void)
{
	if (!SELCALL_Status('A')) {
		return;
	}
	gExtendedSettings.FirstStatusList ^= 1;
	SETTINGS_SaveGlobals();
	LastSent = 0;
	SELCALL_DrawStatus();
	DrawStatusDialog("Lista stati:", 12, ListName());
	VOX_Timer = 2000;
	BEEP_Play(740, 2, 100);
}

void SELCALL_SendStatus(char Digit, bool bConfirmed)
{
	char Title[] = "Premi ancora 0:";
	const char Separator = gExtendedSettings.FirstStatusList || !SELCALL_Status('A') ? '*' : '#';
	const char *pStatus = SELCALL_Status(SELCALL_StatusCode(Separator, Digit));

	// Only on a free channel: RX and incoming signals block it.
	if (!SELCALL_Enabled() || !pStatus || gRadioMode != RADIO_MODE_QUIET || gPttLock) {
		BEEP_Play(440, 4, 80);
		return;
	}
	if (!bConfirmed) {
		Title[13] = Digit;
		DrawStatusDialog(Title, sizeof(Title) - 1, pStatus);
		gSelCallStatus = Digit;
		VOX_Timer = 5000;
		BEEP_Play(740, 2, 100);
		return;
	}
	DTMF_ResetString();
	for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
		gDTMF_Input.String[i] = '0';
	}
	gDTMF_Input.String[SELCALL_CODE_LEN] = Separator;
	gDTMF_Input.String[SELCALL_CODE_LEN + 1] = Digit;
	gDTMF_Input.Length = SELCALL_CODE_LEN + 2;
	gDTMF_InputMode = true;
	RADIO_StartTX(true);
	if (gRadioMode != RADIO_MODE_TX) {	// TX lock, or no TX on this band
		DTMF_ResetString();
		gDTMF_InputMode = false;
		BEEP_Play(440, 4, 80);
		return;
	}
	RADIO_EndTX();
	DrawStatusDialog("Inviato a tutti:", 16, pStatus);
	VOX_Timer = 3000;
}
#endif

uint8_t SELCALL_CountUsers(void)
{
	char Code[SELCALL_CODE_LEN];
	uint8_t n = 0;

	while (SELCALL_Entry(n, Code)) {
		n++;
	}

	return n;
}

uint8_t SELCALL_GetUser(void)
{
	const char *pOwn = SELCALL_Own();
	char Code[SELCALL_CODE_LEN];

	for (uint8_t i = 0; SELCALL_Entry(i, Code); i++) {
		if (Code[0] == pOwn[0] && Code[1] == pOwn[1] && Code[2] == pOwn[2]) {
			return i;
		}
	}

	return 0;
}

void SELCALL_SetUser(uint8_t Index)
{
	DTMF_String_t *pContact = &gDTMF_Contacts[15];

	if (!SELCALL_Entry(Index, pContact->String)) {
		return;
	}
	pContact->Length = SELCALL_CODE_LEN;
	SETTINGS_SaveOwnCode();
	SELCALL_SetOwn(pContact->String, pContact->Length);
#if SELCALL_STATUS_CHANNELS
	LastSent = 0;
#endif
	SELCALL_DrawStatus();
}

void SELCALL_DrawUser(uint8_t Index)
{
	const uint8_t Count = SELCALL_CountUsers();

	for (uint8_t Row = 0; Row < 2; Row++) {
		char Line[SELCALL_NAME_LEN + 1 + SELCALL_CODE_LEN];
		const char *pName = SELCALL_Entry((Index + Row) % Count, Line + SELCALL_NAME_LEN + 1);

		for (uint8_t i = 0; i < SELCALL_NAME_LEN; i++) {
			Line[i] = pName[i];
		}
		Line[SELCALL_NAME_LEN] = ' ';
		UI_DrawSettingOptionEx(Line, sizeof(Line), Row);
	}
}
