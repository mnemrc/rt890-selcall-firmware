#include <stdio.h>
#include <string.h>
#include "selcall.h"

static int Fails;
#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); Fails++; } } while (0)

static uint32_t T = 5000;
static int Send(const char *s, uint32_t Step)
{
	int Hits = 0;
	for (; *s; s++) { T += Step; Hits += SELCALL_Feed(*s, T); }
	return Hits;
}

int main(void)
{
	char b[14], l[15] = { 0 };

	CHECK(!SELCALL_SetOwn("000", 3));
	CHECK(!SELCALL_SetOwn("1A1", 3));
	CHECK(!SELCALL_SetOwn("\xff\xff\xff", 0xFF));	/* blank flash */
	CHECK(Send("101*102", 100) == 0);		/* off */
	CHECK(SELCALL_SetOwn("101", 3));
	CHECK(Send("101*102", 100) == 1);
	CHECK(SELCALL_Count() == 1 && !memcmp(SELCALL_Get(0)->From, "102", 3) && !SELCALL_Get(0)->All);
	CHECK(Send("101*102", 100) == 1 && SELCALL_Count() == 1);	/* repeated */
	T += 5000; CHECK(Send("103*102", 100) == 0);	/* for others */
	T += 5000; CHECK(Send("101*101", 100) == 0);	/* own echo */
	T += 5000; CHECK(Send("101*10", 100) == 0);	/* truncated */
	T += 5000; CHECK(Send("2", 100) == 0);		/* rest after the gap */
	T += 5000; CHECK(Send("101#102", 100) == 0);
	T += 5000; CHECK(Send("101*1A2", 100) == 0);
	T += 5000; CHECK(Send("9101*103", 100) == 1);	/* stray leading digit */
	CHECK(SELCALL_Count() == 2 && !memcmp(SELCALL_Get(0)->From, "103", 3));
	T += 5000; CHECK(Send("000*102", 100) == 1 && SELCALL_Get(0)->All);
	T += 5000; CHECK(Send("101*102", 1600) == 0);	/* too slow */
	for (int i = 0; i < 12; i++) {
		char s[8]; snprintf(s, sizeof s, "101*2%02d", i); T += 5000; CHECK(Send(s, 100) == 1);
	}
	CHECK(SELCALL_Count() == 8 && !memcmp(SELCALL_Get(0)->From, "211", 3) && !memcmp(SELCALL_Get(7)->From, "204", 3));
	SELCALL_FormatAge(l, 0, T); CHECK(!strcmp(l, "1/8  0m ago   "));
	SELCALL_FormatAge(l, 0, T + 12 * 60000); CHECK(!strcmp(l, "1/8 12m ago   "));
	SELCALL_FormatAge(l, 0, T + 120 * 60000); CHECK(!strcmp(l, "1/8  2h ago   "));
	CHECK(!memcmp(SELCALL_Name("101"), "RADIO 1 ", 8) && !memcmp(SELCALL_Name("103"), "RADIO 3 ", 8));
	CHECK(!SELCALL_Name("100") && !SELCALL_Name("104") && !SELCALL_Name("201") && !SELCALL_Name("111"));
	memcpy(b, "102-----------", 14);
	CHECK(SELCALL_BuildCall(b, 3, 14) == 7 && !memcmp(b, "102*101", 7));
	memcpy(b, "12A-----------", 14); CHECK(SELCALL_BuildCall(b, 3, 14) == 3 && b[3] == '-');
	CHECK(SELCALL_BuildCall(b, 4, 14) == 4);
	T += 5000; CHECK(Send("101*102*5", 100) == 1 && SELCALL_Get(0)->Status == '5');
	CHECK(Send("101*102", 100) == 1 && !SELCALL_Get(0)->Status);	/* repeated without status */
	T += 5000; CHECK(Send("5", 100) == 0 && !SELCALL_Get(0)->Status);
	T += 5000; CHECK(Send("101*102*", 100) == 1);
	T += 5000; CHECK(Send("5", 100) == 0 && !SELCALL_Get(0)->Status);	/* status too late */
	T += 5000; CHECK(Send("101*102*0", 100) == 1 && !SELCALL_Get(0)->Status);
	T += 5000; CHECK(Send("000*103*9", 100) == 1 && SELCALL_Get(0)->All && SELCALL_Get(0)->Status == '9');
	T += 5000; CHECK(Send("103*102*4", 100) == 0 && SELCALL_Get(0)->Status == '9');	/* for others */
	CHECK(strlen(SELCALL_Status('1')) == 14 && strlen(SELCALL_Status('9')) == 14 && !SELCALL_Status('0'));
	memcpy(b, "102*5---------", 14);
	CHECK(SELCALL_InputStatus(b, 5) == SELCALL_Status('5') && !SELCALL_InputStatus(b, 4));
	CHECK(SELCALL_BuildCall(b, 5, 14) == 9 && !memcmp(b, "102*101*5", 9));
	memcpy(b, "102*0---------", 14); CHECK(SELCALL_BuildCall(b, 5, 14) == 5 && b[5] == '-');
	memcpy(b, "10255---------", 14); CHECK(SELCALL_BuildCall(b, 5, 14) == 5);
	uint16_t r[3][SELCALL_ROGER_LEN];
	for (int i = 0; i < 3; i++) {
		char s[4]; snprintf(s, sizeof s, "10%d", i + 1); SELCALL_SetOwn(s, 3);
		CHECK(SELCALL_Roger(r[i]));
		for (int k = 1; k < SELCALL_ROGER_LEN; k++) CHECK(r[i][k] != r[i][k - 1]);	/* no two equal in a row */
	}
	CHECK(memcmp(r[0], r[1], sizeof r[0]) && memcmp(r[1], r[2], sizeof r[0]) && memcmp(r[0], r[2], sizeof r[0]));
	SELCALL_SetOwn("", 0); CHECK(!SELCALL_Roger(r[0])); SELCALL_SetOwn("101", 3);
	T += 60000; Send("101*107", 100);
	for (int i = 0; i < 12; i++) { T += 20000; Send(i & 1 ? "101*108" : "101*109", 100); }	/* chatty radios do not push out a quiet one */
	int Seen = 0;
	for (int i = 0; i < SELCALL_Count(); i++) Seen += !SELCALL_IsRepeat(i) && !memcmp(SELCALL_Get(i)->From, "107", 3);
	CHECK(Seen == 1 && SELCALL_Count() == SELCALL_HISTORY && !memcmp(SELCALL_Get(0)->From, "108", 3) && SELCALL_IsRepeat(2));
	const int Two = SELCALL_Status('I') != 0;	/* second list */
	T += 60000; CHECK(Send("101*106#3", 100) == 1 && SELCALL_Get(0)->Status == (Two ? 'C' : 0));
	T += 60000; CHECK(Send("101*106*3", 100) == 1 && SELCALL_Get(0)->Status == '3');
	T += 60000; CHECK(Send("101*106*C", 100) == 1 && SELCALL_Get(0)->Status == 0);	/* not a digit */
	T += 60000; CHECK(Send("101*106#0", 100) == 1 && SELCALL_Get(0)->Status == 0);
	memcpy(b, "102#5---------", 14); CHECK(SELCALL_BuildCall(b, 5, 14) == (Two ? 9 : 5) && !memcmp(b, Two ? "102*101#5" : "102#5----", 9));
	const int Three = SELCALL_CountLists() == 3;	/* third list */
	T += 60000; CHECK(Send("101*106A3", 100) == 1 && SELCALL_Get(0)->Status == (Three ? 'L' : 0));
	memcpy(b, "102A9---------", 14); CHECK(SELCALL_BuildCall(b, 5, 14) == (Three ? 9 : 5) && !memcmp(b, Three ? "102*101A9" : "102A9----", 9));
	for (int l = 0; l < SELCALL_CountLists(); l++) for (char d = '1'; d <= '9'; d++) {
		char p[2]; const char c = SELCALL_StatusCode("*#A"[l], d);
		SELCALL_PutStatus(p, c); CHECK(c && SELCALL_Status(c) && p[0] == "*#A"[l] && p[1] == d);
	}
	CHECK(!SELCALL_StatusCode('B', '1') && !SELCALL_StatusCode('*', '0') && !SELCALL_StatusCode(0, '1'));
	/* confirmations: no ring, not in the list, only for our own status */
	T += 60000; const int Before = SELCALL_Count(); const char Status = SELCALL_Get(0)->Status;
	CHECK(Send("101#102*5", 100) == 0 && SELCALL_Count() == Before && SELCALL_Get(0)->Status == Status);
	CHECK(!SELCALL_TakeAck(0) && !SELCALL_TakeAck('4'));
	const char *a = SELCALL_TakeAck('5'); CHECK(a && !memcmp(a, "102", 3) && !SELCALL_TakeAck('5'));
	CHECK(Send("101#103*5", 100) == 0 && (a = SELCALL_TakeAck('5')) && !memcmp(a, "103", 3));	/* the next one right after */
	T += 60000; CHECK(Send("102#103*5", 100) == 0 && !SELCALL_TakeAck('5'));	/* for others */
	T += 60000; CHECK(Send("101#101*5", 100) == 0 && !SELCALL_TakeAck('5'));
	T += 60000; CHECK(Send("101#102#5", 100) == 0 && !SELCALL_TakeAck('5') && !SELCALL_TakeAck('E') == !Two);
	T += 60000; CHECK(Send("101#102*5", 100) == 0 && Send("101*102*3", 100) == 1 && SELCALL_Get(0)->Status == '3' && SELCALL_TakeAck('5'));
	char u[4] = ""; int Users = 0;
	for (const char *n; (n = SELCALL_Entry(Users, u)); Users++) CHECK(strlen(n) == SELCALL_NAME_LEN && SELCALL_Name(u) == n);	/* menu list = phonebook */
	CHECK(Users > 0 && !SELCALL_Name("199") && !SELCALL_Name("100"));
	T = 0xFFFFFF00u; CHECK(Send("101*105", 100) == 1);	/* counter wrap */
	printf(Fails ? "%d failures\n" : "all tests ok\n", Fails);
	return Fails != 0;
}
