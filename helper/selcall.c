#include "selcall.h"

static char Own[SELCALL_CODE_LEN];
static bool bEnabled;
static char Frame[SELCALL_FRAME_LEN];
static uint8_t FrameLen;
static uint8_t StatusStep;	/* after a call: 1 = '*' or '#' may follow, then that character until the status */
static uint32_t LastDigit;
static SelCall_Entry_t History[SELCALL_HISTORY];
static uint8_t Count;
#ifdef ENABLE_SELCALL_ACK
static bool bAck;	/* the last frame was a confirmation: its status is not a call's */
static char AckFrom[SELCALL_CODE_LEN];
static char AckStatus;
#endif

static bool IsDigits(const char *p)
{
	for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
		if (p[i] < '0' || p[i] > '9') {
			return false;
		}
	}

	return true;
}

static bool Same(const char *pA, const char *pB)
{
	return pA[0] == pB[0] && pA[1] == pB[1] && pA[2] == pB[2];
}

static bool IsAll(const char *p)
{
	return Same(p, "000");
}

bool SELCALL_SetOwn(const char *pCode, uint8_t Length)
{
	bEnabled = Length == SELCALL_CODE_LEN && IsDigits(pCode) && !IsAll(pCode);
	FrameLen = 0;
	StatusStep = 0;
	if (bEnabled) {
		for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
			Own[i] = pCode[i];
		}
	}

	return bEnabled;
}

bool SELCALL_Enabled(void)
{
	return bEnabled;
}

const char *SELCALL_Own(void)
{
	return Own;
}

bool SELCALL_IsRepeat(uint8_t Index)
{
	for (uint8_t i = 0; i < Index; i++) {
		if (Same(History[i].From, History[Index].From)) {
			return true;
		}
	}

	return false;
}

static void Store(const char *pFrom, bool bAll, uint32_t Now)
{
	uint8_t i;

	if (Count == 0 || !Same(History[0].From, pFrom) || History[0].All != bAll
			|| Now - History[0].Time > SELCALL_REPEAT_MS) {
		if (Count < SELCALL_HISTORY) {
			i = Count++;
		} else {
			/* Full: drop the oldest repeat, so that every radio stays in the list */
			for (i = Count - 1; i > 0 && !SELCALL_IsRepeat(i); i--) {
			}
			if (i == 0) {
				i = Count - 1;
			}
		}
		for (; i > 0; i--) {
			History[i] = History[i - 1];
		}
	}
	for (i = 0; i < SELCALL_CODE_LEN; i++) {
		History[0].From[i] = pFrom[i];
	}
	History[0].All = bAll;
	History[0].Status = 0;
	History[0].Time = Now;
}

bool SELCALL_Feed(char Digit, uint32_t Now)
{
	const char *pFrom = Frame + SELCALL_CODE_LEN + 1;
	bool bAll;

	if (!bEnabled) {
		return false;
	}
	if (Now - LastDigit > SELCALL_GAP_MS) {
		FrameLen = 0;
		StatusStep = 0;
	}
	LastDigit = Now;

	if (StatusStep == 1 && (Digit == '*' || Digit == '#' || Digit == 'A')) {
		StatusStep = Digit;
	} else {
		if (StatusStep > 1 && SELCALL_StatusCode(StatusStep, Digit)) {
#ifdef ENABLE_SELCALL_ACK
			if (bAck) {
				AckStatus = SELCALL_StatusCode(StatusStep, Digit);
			} else
#endif
			History[0].Status = SELCALL_StatusCode(StatusStep, Digit);
		}
		StatusStep = 0;
	}

	if (FrameLen == SELCALL_FRAME_LEN) {
		for (uint8_t i = 1; i < SELCALL_FRAME_LEN; i++) {
			Frame[i - 1] = Frame[i];
		}
		FrameLen--;
	}
	Frame[FrameLen++] = Digit;

	if (FrameLen < SELCALL_FRAME_LEN || !IsDigits(pFrom)) {
		return false;
	}
#ifdef ENABLE_SELCALL_ACK
	bAck = Frame[SELCALL_CODE_LEN] == '#' && Same(Frame, Own) && !Same(pFrom, Own);
	if (bAck) {
		for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
			AckFrom[i] = pFrom[i];
		}
		AckStatus = 0;
		FrameLen = 0;
		StatusStep = 1;
		return false;
	}
#endif
	if (Frame[SELCALL_CODE_LEN] != '*') {
		return false;
	}
	bAll = IsAll(Frame);
	if ((!bAll && !Same(Frame, Own)) || Same(pFrom, Own) || IsAll(pFrom)) {
		return false;
	}
	FrameLen = 0;
	StatusStep = 1;
	Store(pFrom, bAll, Now);

	return true;
}

uint8_t SELCALL_BuildCall(char *pInput, uint8_t Length, uint8_t Size)
{
	const bool bStatus = SELCALL_InputStatus(pInput, Length) != 0;

	if (!bEnabled || (Length != SELCALL_CODE_LEN && !bStatus) || Size < SELCALL_CALL_LEN || !IsDigits(pInput)) {
		return Length;
	}
	if (bStatus) {
		pInput[SELCALL_FRAME_LEN] = pInput[SELCALL_CODE_LEN];
		pInput[SELCALL_FRAME_LEN + 1] = pInput[SELCALL_CODE_LEN + 1];
	}
	pInput[SELCALL_CODE_LEN] = '*';
	for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
		pInput[SELCALL_CODE_LEN + 1 + i] = Own[i];
	}

	return bStatus ? SELCALL_CALL_LEN : SELCALL_FRAME_LEN;
}

#ifdef ENABLE_SELCALL_ACK
const char *SELCALL_TakeAck(char Status)
{
	if (!Status || AckStatus != Status) {
		return 0;
	}
	AckStatus = 0;

	return AckFrom;
}
#endif

uint8_t SELCALL_Count(void)
{
	return Count;
}

const SelCall_Entry_t *SELCALL_Get(uint8_t Index)
{
	return &History[Index];
}

/* "" = unused code */
static const char Names[][SELCALL_NAME_LEN + 1] = {
#include "selcall_names.h"
};

const char *SELCALL_Entry(uint8_t N, char *pCode)
{
	for (uint8_t i = 0; i < sizeof(Names) / sizeof(Names[0]); i++) {
		if (Names[i][0] && N-- == 0) {
			pCode[0] = '1';
			pCode[1] = '0' + (i + 1) / 10;
			pCode[2] = '0' + (i + 1) % 10;
			return Names[i];
		}
	}

	return 0;
}

const char *SELCALL_Name(const char *pCode)
{
	uint8_t Index;

	if (pCode[0] != '1') {
		return 0;
	}
	Index = (pCode[1] - '0') * 10 + pCode[2] - '1';

	return Index < sizeof(Names) / sizeof(Names[0]) && Names[Index][0] ? Names[Index] : 0;
}

/* 9 texts for each list, up to 3 lists */
static const char Texts[][SELCALL_STATUS_LEN + 1] = {
#include "selcall_status.h"
};
_Static_assert(sizeof(Texts) / sizeof(Texts[0]) % 9 == 0 && sizeof(Texts) / sizeof(Texts[0]) <= 27, "selcall_status.h");

static const char Separators[] = { '*', '#', 'A' };

uint8_t SELCALL_CountLists(void)
{
	return sizeof(Texts) / sizeof(Texts[0]) / 9;
}

const char *SELCALL_Status(char Code)
{
	const uint8_t Index = Code < 'A' ? Code - '1' : Code - 'A' + 9;

	return Index < sizeof(Texts) / sizeof(Texts[0]) ? Texts[Index] : 0;
}

char SELCALL_StatusCode(char Separator, char Digit)
{
	for (uint8_t i = 0; i < SELCALL_CountLists(); i++) {
		if (Separators[i] == Separator && Digit >= '1' && Digit <= '9') {
			return i ? Digit - '1' + 'A' + (i - 1) * 9 : Digit;
		}
	}

	return 0;
}

void SELCALL_PutStatus(char *pOut, char Status)
{
	const uint8_t Index = Status < 'A' ? Status - '1' : Status - 'A' + 9;

	pOut[0] = Separators[Index / 9];
	pOut[1] = '1' + Index % 9;
}

const char *SELCALL_InputStatus(const char *pInput, uint8_t Length)
{
	if (!bEnabled || Length != SELCALL_CODE_LEN + 2 || !IsDigits(pInput)) {
		return 0;
	}

	return SELCALL_Status(SELCALL_StatusCode(pInput[SELCALL_CODE_LEN], pInput[SELCALL_CODE_LEN + 1]));
}

bool SELCALL_Roger(uint16_t *pTones)
{
	/* ZVEI tones raised by 4.5%, halfway to the next one, so that real ZVEI decoders ignore them */
	static const uint16_t Tones[] = { 846, 925, 1014, 1108, 1212, 1327, 1463, 1599, 1745, 1912, 2090, 2299, 2508 };
	const uint8_t Size = sizeof(Tones) / sizeof(Tones[0]);
	uint32_t Seed = ((Own[0] - '0') * 100 + (Own[1] - '0') * 10 + Own[2] - '0') * 2654435761U;
	uint8_t Last = Size;

	if (!bEnabled) {
		return false;
	}
	for (uint8_t i = 0; i < SELCALL_ROGER_LEN; i++) {
		uint8_t Tone;

		Seed = Seed * 1103515245U + 12345U;
		Tone = (Seed >> 16) % Size;
		if (Tone == Last) {
			Tone = (Tone + 5) % Size;
		}
		pTones[i] = Tones[Tone];
		Last = Tone;
	}

	return true;
}

void SELCALL_FormatTime(char *pOut, uint32_t Ms)
{
	uint32_t Age = Ms / 60000U;

	pOut[2] = 'm';
	if (Age > 99) {
		Age /= 60;
		pOut[2] = 'h';
		if (Age > 99) {
			Age = 99;
		}
	}
	pOut[0] = Age > 9 ? '0' + (Age / 10) : ' ';
	pOut[1] = '0' + (Age % 10);
}

void SELCALL_FormatAge(char *pOut, uint8_t Index, uint32_t Now)
{
	static const char Tail[] = " fa ";
	uint8_t i;

	for (i = 0; i < SELCALL_LINE_LEN; i++) {
		pOut[i] = ' ';
	}
	pOut[0] = '1' + Index;
	pOut[1] = '/';
	pOut[2] = '0' + Count;
	SELCALL_FormatTime(pOut + 4, Now - History[Index].Time);
	for (i = 0; i < 4; i++) {
		pOut[7 + i] = Tail[i];
	}
}
