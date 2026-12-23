#include "selcall.h"

static char Own[SELCALL_CODE_LEN];
static bool bEnabled;
static char Frame[SELCALL_FRAME_LEN];
static uint8_t FrameLen;
static uint32_t LastDigit;
static SelCall_Entry_t History[SELCALL_HISTORY];
static uint8_t Count;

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

static void Store(const char *pFrom, bool bAll, uint32_t Now)
{
	uint8_t i;

	if (Count == 0 || !Same(History[0].From, pFrom) || History[0].All != bAll
			|| Now - History[0].Time > SELCALL_REPEAT_MS) {
		if (Count < SELCALL_HISTORY) {
			Count++;
		}
		for (i = Count - 1; i > 0; i--) {
			History[i] = History[i - 1];
		}
	}
	for (i = 0; i < SELCALL_CODE_LEN; i++) {
		History[0].From[i] = pFrom[i];
	}
	History[0].All = bAll;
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
	}
	LastDigit = Now;

	if (FrameLen == SELCALL_FRAME_LEN) {
		for (uint8_t i = 1; i < SELCALL_FRAME_LEN; i++) {
			Frame[i - 1] = Frame[i];
		}
		FrameLen--;
	}
	Frame[FrameLen++] = Digit;

	if (FrameLen < SELCALL_FRAME_LEN || Frame[SELCALL_CODE_LEN] != '*' || !IsDigits(pFrom)) {
		return false;
	}
	bAll = IsAll(Frame);
	if ((!bAll && !Same(Frame, Own)) || Same(pFrom, Own) || IsAll(pFrom)) {
		return false;
	}
	FrameLen = 0;
	Store(pFrom, bAll, Now);

	return true;
}

uint8_t SELCALL_BuildCall(char *pInput, uint8_t Length, uint8_t Size)
{
	if (!bEnabled || Length != SELCALL_CODE_LEN || Size < SELCALL_FRAME_LEN || !IsDigits(pInput)) {
		return Length;
	}
	pInput[SELCALL_CODE_LEN] = '*';
	for (uint8_t i = 0; i < SELCALL_CODE_LEN; i++) {
		pInput[SELCALL_CODE_LEN + 1 + i] = Own[i];
	}

	return SELCALL_FRAME_LEN;
}

uint8_t SELCALL_Count(void)
{
	return Count;
}

const SelCall_Entry_t *SELCALL_Get(uint8_t Index)
{
	return &History[Index];
}

const char *SELCALL_Name(const char *pCode)
{
	static const char Names[][SELCALL_NAME_LEN + 1] = {
#include "selcall_names.h"
	};
	uint8_t Index;

	if (pCode[0] != '1') {
		return 0;
	}
	Index = (pCode[1] - '0') * 10 + pCode[2] - '1';

	return Index < sizeof(Names) / sizeof(Names[0]) ? Names[Index] : 0;
}

void SELCALL_FormatAge(char *pOut, uint8_t Index, uint32_t Now)
{
	static const char Tail[] = " ago";
	uint32_t Age = (Now - History[Index].Time) / 60000U;
	char Unit = 'm';
	uint8_t i;

	for (i = 0; i < SELCALL_LINE_LEN; i++) {
		pOut[i] = ' ';
	}
	if (Age > 99) {
		Age /= 60;
		Unit = 'h';
		if (Age > 99) {
			Age = 99;
		}
	}
	pOut[0] = '1' + Index;
	pOut[1] = '/';
	pOut[2] = '0' + Count;
	pOut[4] = Age > 9 ? '0' + (Age / 10) : ' ';
	pOut[5] = '0' + (Age % 10);
	pOut[6] = Unit;
	for (i = 0; i < 4; i++) {
		pOut[7 + i] = Tail[i];
	}
}
