#include "app/css.h"
#include "app/radio.h"
#ifdef ENABLE_FM_RADIO
#include "app/fm.h"
#endif
#include "driver/beep.h"
#include "driver/bk4819.h"
#include "driver/delay.h"
#include "driver/speaker.h"
#include "helper/dtmf.h"
#include "helper/helper.h"
#include "helper/inputbox.h"
#include "helper/selcall.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/idle.h"
#include "task/screen.h"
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

#ifdef SELCALL_KEEP_CALL
static bool bShow;	// the last call returns on screen if other traffic closed the dialog, until a key
static uint32_t RingTime;
#endif

#if SELCALL_ALARM_STATUS
static bool bAlarm;

static bool IsAlarm(char Status)
{
	char Text[2];

	if (!Status) {
		return false;
	}
	SELCALL_PutStatus(Text, Status);

	return Text[1] == '0' + SELCALL_ALARM_STATUS;
}

// 0 = silent
static void SetSiren(uint16_t Frequency)
{
	static uint16_t Current;

	if (Frequency == Current) {
		return;
	}
	if (!Frequency) {
		BEEP_Disable();
	} else {
		if (!Current) {
			SCREEN_TurnOn();
			RADIO_DisableSaveMode();
			BEEP_Enable();
			SPEAKER_TurnOn(SPEAKER_OWNER_SYSTEM);
		}
		BEEP_SetFrequency(Frequency);
	}
	Current = Frequency;
}
#endif

#ifdef ENABLE_SELCALL_ACK
#define ACK_START	1000	// free channel before the first answer: the others are ringing
#define ACK_SLOT	500	// per phonebook entry: long enough to hear that someone else has started
#define ACK_MAX_AGE	60000
#define ACK_NAMES	4

static char AckCall[SELCALL_CODE_LEN + 1];	// who to answer, and the status
static uint16_t AckChannel;	// where the last call was heard
static uint16_t AckWait;	// ms of free channel left before answering, 0 = nothing to answer
static uint16_t AnswerWait;	// the same before giving up on the answers to our own status
static uint32_t LastFree;
static char Answers[ACK_NAMES][SELCALL_CODE_LEN];
static uint8_t AnswerCount;
#endif

#if SELCALL_STATUS_CHANNELS
static char LastSent;	// last status sent, 0 = none

// Heard on the selected VFO since it was put on this frequency
typedef struct {
	uint32_t Frequency;
	uint32_t Time;
	uint16_t Count;
	uint16_t Rssi;		// strongest
	char Digits[11];	// last DTMF digits, [0] = 0 if there were none
} Signals_t;

static Signals_t Signals;

// The setting is 3 on a blank flash
static uint8_t CurrentList(void)
{
	return gExtendedSettings.StatusList < SELCALL_CountLists() ? gExtendedSettings.StatusList : 0;
}

static const char *ListName(void)
{
	static const char Lists[3][SELCALL_STATUS_LEN + 1] = {
#include "helper/selcall_lists.h"
	};

	return Lists[CurrentList()];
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
	if (SELCALL_CountLists() == 1) {
		return false;
	}
	gColorForeground = COLOR_GREEN;
	DrawUpper(X, Y, ListName(), SELCALL_STATUS_LEN);

	return true;
}

static void ForgetSent(void)
{
	LastSent = 0;
#ifdef ENABLE_SELCALL_ACK
	AnswerCount = 0;
#endif
}

void SELCALL_NoteSent(void)
{
	const char *pFrame = gDTMF_Input.String;

	if (gDTMF_Input.Length == SELCALL_CALL_LEN && pFrame[3] == '*' && SELCALL_StatusCode(pFrame[7], pFrame[8])) {
		LastSent = SELCALL_StatusCode(pFrame[7], pFrame[8]);
#ifdef ENABLE_SELCALL_ACK
		SELCALL_TakeAck(LastSent);	// a late one, for the previous time
		AnswerCount = 0;
		AnswerWait = SELCALL_OnStatusChannel() ? ACK_START * 2 + ACK_SLOT * (SELCALL_CountUsers() + 1) : 0;
#endif
		SELCALL_DrawStatus();
	}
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

void SELCALL_NoteSignal(void)
{
	const uint32_t Frequency = gVfoState[gCurrentVfo].RX.Frequency;

	if (gCurrentVfo != gSettings.CurrentVfo) {
		return;
	}
	if (Signals.Frequency != Frequency) {
		Signals = (Signals_t){ .Frequency = Frequency };
	}
	Signals.Time = gTimeSinceBoot;
	if (Signals.Count < 999) {
		Signals.Count++;
	}
}

// Without the minus sign
static uint16_t ToDbm(uint16_t Rssi)
{
	return Rssi < 354 ? 177 - Rssi / 2 : 0;
}

// In 3 characters
static void PutNumber(char *pOut, uint16_t Number)
{
	for (int8_t i = Number > 99 ? 2 : Number > 9; i >= 0; i--) {
		pOut[i] = '0' + Number % 10;
		Number /= 10;
	}
}

// Of the selected VFO. Row 0: tone and age of the last signal. Row 1: its DTMF digits, else how many signals and the strongest.
static void DrawSignals(uint8_t Row, uint8_t Y)
{
	const uint8_t Vfo = gSettings.CurrentVfo;
	const bool bValid = Signals.Count && Signals.Frequency == gVfoState[Vfo].RX.Frequency;
	char Text[] = "nessuno    ";
	char Time[] = "   ";

	if (Row == 0) {
		const char *pTone = UI_FormatCss(gVfoInfo[Vfo].CodeType, gVfoInfo[Vfo].Code, Vfo);

		for (uint8_t i = 0; i < 11 && pTone[0] != 'O'; i++) {	// not OFF
			Text[i] = i < 5 ? pTone[i] : ' ';
		}
		if (bValid) {
			SELCALL_FormatTime(Time, gTimeSinceBoot - Signals.Time);
		}
		DrawRow(Y, "TONO    ", Text, Time);
		return;
	}
	if (bValid && gRadioMode == RADIO_MODE_RX && gCurrentVfo == Vfo) {
		const uint16_t Rssi = BK4819_GetRSSI();

		if (Rssi > Signals.Rssi) {
			Signals.Rssi = Rssi;
		}
		if (gDTMF_WriteIndex) {
			const uint8_t First = gDTMF_WriteIndex > sizeof(Signals.Digits) ? gDTMF_WriteIndex - sizeof(Signals.Digits) : 0;

			for (uint8_t i = 0; i < sizeof(Signals.Digits); i++) {
				Signals.Digits[i] = First + i < gDTMF_WriteIndex ? gDTMF_String[First + i] : ' ';
			}
		}
	}
	if (bValid && Signals.Digits[0]) {
		DrawRow(Y, "DTMF    ", Signals.Digits, Time);
		return;
	}
	if (bValid) {
		for (uint8_t i = 0; i < 11; i++) {
			Text[i] = "    max-   "[i];
		}
		PutNumber(Text, Signals.Count);
		PutNumber(Text + 8, ToDbm(Signals.Rssi));
	}
	DrawRow(Y, "SEGNALI ", Text, Time);
}

#ifdef ENABLE_HEARD_TONE
// Radios recognized by their tone (helper/tone_names.h), the latest first
static struct {
	const char *pName;
	uint32_t Time;
	uint16_t Rssi;
} Voices[2];

void SELCALL_NoteVoice(void)
{
	const char *pName = gHeardType == CODE_TYPE_CTCSS ? CSS_ToneName(gHeardCode) : 0;

	if (!pName || gCurrentVfo != gSettings.CurrentVfo || !SELCALL_OnStatusChannel()) {
		return;
	}
	if (Voices[0].pName != pName) {
		Voices[1] = Voices[0];
	}
	Voices[0].pName = pName;
	Voices[0].Time = gTimeSinceBoot;
	Voices[0].Rssi = BK4819_GetRSSI();
}
#endif

void SELCALL_DrawPanel(uint8_t Y)
{
	const bool bStatusChannel = SELCALL_OnStatusChannel();
	uint8_t Index = 0;
#ifdef ENABLE_HEARD_TONE
	uint8_t Voice = 0;
#endif

	for (uint8_t Row = 0; Row < 2; Row++, Y -= 19) {
		char Name[] = "        ";
		char Time[] = "   ";
		const char *pName = Row ? Name : "RADIO   ";
		const char *pStatus = Row ? "              " : "nessuna       ";
		const SelCall_Entry_t *pEntry = 0;

		if (!bStatusChannel) {
			DrawSignals(Row, Y);
			continue;
		}
		while (Index < SELCALL_Count() && SELCALL_IsRepeat(Index)) {
			Index++;
		}
		if (Index < SELCALL_Count()) {
			pEntry = SELCALL_Get(Index);
		}
#ifdef ENABLE_HEARD_TONE
		if (Voice < 2 && Voices[Voice].pName && (!pEntry || Voices[Voice].Time > pEntry->Time)) {
			char Text[] = "Voce   -   ";

			for (uint8_t i = 0; i < 5; i++) {
				Name[i] = Voices[Voice].pName[i];
			}
			SELCALL_FormatTime(Time, gTimeSinceBoot - Voices[Voice].Time);
			PutNumber(Text + 8, ToDbm(Voices[Voice++].Rssi));
			DrawRow(Y, Name, Text, Time);
			continue;
		}
#endif
		if (pEntry) {
			Index++;
			SELCALL_FormatTime(Time, gTimeSinceBoot - pEntry->Time);
			pName = SELCALL_Name(pEntry->From);
			if (!pName) {
				for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
					Name[i] = pEntry->From[i];
				}
				pName = Name;
			}
			pStatus = SELCALL_Status(pEntry->Status);
			if (!pStatus) {
				pStatus = "Chiamata      ";
			}
		}
		DrawRow(Y, pName, pStatus, Time);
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
#ifdef ENABLE_SELCALL_ACK
		if (AnswerCount) {
			gColorForeground = COLOR_GREEN;
		}
#endif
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

// Like UI_DrawDialog(), one line taller
static void DrawTallDialog(void)
{
	DISPLAY_Fill(4, 156, 19, 77, COLOR_BACKGROUND);
	UI_DrawFrame(4, 156, 19, 77, 2, COLOR_BLUE);
	gColorForeground = COLOR_FOREGROUND;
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
	DrawTallDialog();
	if (SELCALL_Count() == 0) {
		UI_DrawString(10, 48, "Nessuna chiamata", 16);
	} else {
		UI_DrawString(10, 70, pEntry->All ? "TUTTI da " : "Da ", Length);
		UI_DrawString(10, 54, pStatus ? pStatus : "Chiamata      ", SELCALL_STATUS_LEN);
		SELCALL_FormatAge(Line, Index, gTimeSinceBoot);
		UI_DrawString(10, 38, Line, SELCALL_LINE_LEN);
		UI_DrawString(124, 38, pEntry->From, SELCALL_CODE_LEN);
#if SELCALL_ALARM_STATUS
		gColorForeground = IsAlarm(pEntry->Status) ? COLOR_RED : COLOR_GREEN;
#else
		gColorForeground = COLOR_GREEN;
#endif
		UI_DrawString(10 + Length * 8, 70, pName ? pName : pEntry->From, pName ? SELCALL_NAME_LEN : SELCALL_CODE_LEN);
	}
	gRedrawScreen = true;
	VOX_Timer = 10000;
}

// Not BEEP_Play(): these must sound with the key beep off too.
static void Ring(uint16_t First, uint16_t Second, uint8_t Count)
{
	BEEP_Enable();
	SPEAKER_TurnOn(SPEAKER_OWNER_SYSTEM);
	for (uint8_t i = 0; i < Count; i++) {
		BEEP_SetFrequency((i & 1) ? Second : First);
		DELAY_WaitMS(120);
	}
	BEEP_Disable();
}

#ifdef SELCALL_KEEP_CALL
bool SELCALL_KeyPressed(void)
{
	bShow = false;
#if SELCALL_ALARM_STATUS
	if (bAlarm) {
		bAlarm = false;
		SetSiren(0);
		return true;
	}
#endif

	return false;
}
#endif

#if SELCALL_STATUS_CHANNELS
// Sends gDTMF_Input. False if the radio cannot transmit here.
static bool Transmit(bool bUseMic)
{
	gDTMF_InputMode = true;
	RADIO_StartTX(bUseMic);
	if (gRadioMode != RADIO_MODE_TX) {	// TX lock, or no TX on this band
		DTMF_ResetString();
		gDTMF_InputMode = false;
		return false;
	}
	RADIO_EndTX();

	return true;
}
#endif

#ifdef ENABLE_SELCALL_ACK
static bool IsSelected(void)
{
	return gCurrentVfo == gSettings.CurrentVfo && SELCALL_OnStatusChannel() && !gScannerMode && !gEnableLocalAlarm
		&& gSettings.DtmfState == DTMF_STATE_NORMAL
#ifdef ENABLE_FM_RADIO
		&& gFM_Mode == FM_MODE_OFF
#endif
		;
}

void SELCALL_NoteCall(void)
{
	AckChannel = IsSelected() ? gSettings.VfoChNo[gSettings.CurrentVfo] : 0xFFFF;
}

static bool IsAckChannel(void)
{
	return IsSelected() && gSettings.VfoChNo[gSettings.CurrentVfo] == AckChannel;
}

// Only statuses heard on a status channel of the selected VFO are confirmed.
static void PrepareAck(void)
{
	const SelCall_Entry_t *pEntry = SELCALL_Get(0);
	const uint8_t Slot = SELCALL_Name(SELCALL_Own()) ? SELCALL_GetUser() : SELCALL_CountUsers();

	AckWait = 0;
	if (pEntry->Status && IsAckChannel()) {
		for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
			AckCall[i] = pEntry->From[i];
		}
		AckCall[SELCALL_CODE_LEN] = pEntry->Status;
		AckWait = ACK_START + ACK_SLOT * Slot;
	}
}

// The user did not press anything: microphone off, no roger, and the call stays as it was.
static void SendAck(void)
{
	const char Status = AckCall[SELCALL_CODE_LEN];
	const uint8_t Roger = gSettings.RogerBeep;
	const uint8_t Mode = gDTMF_Settings.Mode;
	const bool bWasMissed = bMissed;
	const bool bWasShown = bShow;
#if SELCALL_ALARM_STATUS
	const bool bWasAlarm = bAlarm;
#endif

	if (!IsAckChannel() || gPttLock
			|| gTimeSinceBoot - SELCALL_Get(0)->Time > ACK_MAX_AGE) {
		return;
	}
	DTMF_ResetString();
	for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
		gDTMF_Input.String[i] = AckCall[i];
		gDTMF_Input.String[SELCALL_CODE_LEN + 1 + i] = SELCALL_Own()[i];
	}
	gDTMF_Input.String[SELCALL_CODE_LEN] = '#';
	SELCALL_PutStatus(gDTMF_Input.String + SELCALL_FRAME_LEN, Status);
	gDTMF_Input.Length = SELCALL_CALL_LEN;
	gSettings.RogerBeep = 0;
	gDTMF_Settings.Mode = DTMF_MODE_OFF;
	Transmit(false);
	gSettings.RogerBeep = Roger;
	gDTMF_Settings.Mode = Mode;
	bShow = bWasShown;
#if SELCALL_ALARM_STATUS
	bAlarm = bWasAlarm;
#endif
	bMissed = bWasMissed;
	SELCALL_DrawStatus();
}

static void DrawStatusDialog(const char *pTitle, uint8_t Length, const char *pStatus);

static void AddAnswer(const char *pCode)
{
	if (AnswerCount == ACK_NAMES) {
		return;
	}
	for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
		Answers[AnswerCount][i] = pCode[i];
	}
	AnswerCount++;
	gSelCallStatus = 0;
	DrawTallDialog();
	UI_DrawString(10, 70, "Ricevuto da:", 12);
	gColorForeground = COLOR_GREEN;
	for (uint8_t i = 0; i < AnswerCount; i++) {
		const char *pName = SELCALL_Name(Answers[i]);

		UI_DrawString((i & 1) ? 82 : 10, i < 2 ? 54 : 38, pName ? pName : Answers[i], pName ? SELCALL_NAME_LEN : SELCALL_CODE_LEN);
	}
	SELCALL_DrawStatus();
	gRedrawScreen = true;
	VOX_Timer = 5000;
	Ring(1400, 1400, 1);
}

static bool Elapsed(uint16_t *pWait, uint32_t Time)
{
	if (!*pWait) {
		return false;
	}
	*pWait = Time < *pWait ? *pWait - Time : 0;

	return !*pWait;
}

// Runs only while the channel is free. The radios answer in phonebook order: whoever hears another one start waits for it to finish.
static void CheckAcks(void)
{
	const uint32_t Time = gTimeSinceBoot - LastFree;
	const char *pCode = SELCALL_TakeAck(LastSent);

	LastFree = gTimeSinceBoot;
	if (pCode) {
		AddAnswer(pCode);
	} else if (Elapsed(&AnswerWait, Time) && !AnswerCount && LastSent) {
		DrawStatusDialog("Nessuna risposta", 16, SELCALL_Status(LastSent));
		VOX_Timer = 5000;
		Ring(440, 440, 3);
	}
	// Not while the user is typing or about to confirm a status
	if (!gInputBoxWriteIndex && !gSelCallStatus && Elapsed(&AckWait, Time)) {
		SendAck();
		LastFree = gTimeSinceBoot;
	}
	if (AckWait || AnswerWait) {
		gSaveModeTimer = 300;	// awake and on this VFO
	}
}
#endif

// Rings once the caller has released the PTT, so the voice is never covered.
void Task_SelCall(void)
{
	if (gRadioMode != RADIO_MODE_QUIET || gScreenMode != SCREEN_MAIN
			|| gDTMF_InputMode || gFrequencyDetectMode || gFlashlightMode || gReceptionMode) {
#if SELCALL_ALARM_STATUS
		SetSiren(0);
#endif
#ifdef ENABLE_SELCALL_ACK
		LastFree = gTimeSinceBoot;
#endif
		return;
	}
	if (gSelCallPending) {
		gSelCallPending = false;
		SCREEN_TurnOn();
		bMissed = true;
		SELCALL_DrawStatus();
		ListIndex = 0;
		Show(0);
#ifdef SELCALL_KEEP_CALL
		bShow = true;
		RingTime = gTimeSinceBoot;
#endif
#ifdef ENABLE_SELCALL_ACK
		PrepareAck();
#endif
#if SELCALL_ALARM_STATUS
		if (IsAlarm(SELCALL_Get(0)->Status) && gSettings.DtmfState == DTMF_STATE_NORMAL) {
			bAlarm = true;
		}
		if (!bAlarm)
#endif
		Ring(1000, 1400, 6);
	}
#ifdef ENABLE_SELCALL_ACK
	CheckAcks();
#endif
#if SELCALL_ALARM_STATUS
	if (bAlarm) {
		const uint16_t Phase = (gTimeSinceBoot - RingTime) % 1500;

		gSaveModeTimer = 300;	// awake and on this VFO
		SetSiren(Phase >= 900 ? 0 : Phase / 150 & 1 ? 1500 : 900);
		if (gSettings.DtmfState != DTMF_STATE_NORMAL) {	// stunned: no key could stop it
			SELCALL_KeyPressed();
		}
	}
#endif
#ifdef SELCALL_KEEP_CALL
#if SELCALL_ALARM_STATUS
	// The dialog also keeps VOX off: the siren must not key it
	if (bShow && !gRedrawScreen && (bAlarm || !gInputBoxWriteIndex)) {
		bShow = bAlarm || gTimeSinceBoot - RingTime < 10000;
#else
	if (bShow && !gRedrawScreen && !gInputBoxWriteIndex) {
		bShow = gTimeSinceBoot - RingTime < 10000;
#endif
		if (bShow) {
			Show(0);
		}
	}
#endif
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
	gSelCallStatus = 0;
	UI_DrawDialog();
	gColorForeground = COLOR_FOREGROUND;
	UI_DrawString(10, 54, pTitle, Length);
	gColorForeground = COLOR_GREEN;
	UI_DrawString(10, 38, pStatus, SELCALL_STATUS_LEN);
	gRedrawScreen = true;
}

void SELCALL_SwitchList(void)
{
	if (SELCALL_CountLists() == 1) {
		return;
	}
	gExtendedSettings.StatusList = (CurrentList() + 1) % SELCALL_CountLists();
	SETTINGS_SaveGlobals();
	ForgetSent();
	SELCALL_DrawStatus();
	DrawStatusDialog("Lista stati:", 12, ListName());
	VOX_Timer = 2000;
	BEEP_Play(740, 2, 100);
}

void SELCALL_SendStatus(char Digit, bool bConfirmed)
{
	char Title[] = "Premi ancora 0:";
	const char Separator = "*#A"[CurrentList()];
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
	if (!Transmit(true)) {
		BEEP_Play(440, 4, 80);
		return;
	}
#ifdef ENABLE_SELCALL_ACK
	LastFree = gTimeSinceBoot;
#endif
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
	ForgetSent();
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
