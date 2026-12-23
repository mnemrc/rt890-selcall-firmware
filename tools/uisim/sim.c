// Renders the real UI code on a PC. The fonts come from an SPI flash dump.
// Usage: sim spi_dump.bin outdir
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app/css.h"
#include "app/radio.h"
#include "app/menu.h"
#include "driver/battery.h"
#include "helper/inputbox.h"
#include "helper/dtmf.h"
#include "helper/selcall.h"
#include "misc.h"
#include "radio/settings.h"
#include "radio/scheduler.h"
#include "task/selcall.h"
#include "ui/dialog.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/menu.h"
#include "ui/vfo.h"

#ifdef ENABLE_LIGHT_THEME
#define LAST 0
#else
#define LAST 1
#endif
#define H 97
static uint16_t Fb[160][256];
static uint8_t PX, PY;
static uint8_t *Spi;
static const char *Out;

void ST7735S_SetPosition(uint8_t X, uint8_t Y) { PX = X; PY = Y; }
void ST7735S_SendU16(uint16_t D) { if (PX < 160) Fb[PX][PY] = D; PY++; }
void ST7735S_SetPixel(uint8_t X, uint8_t Y, uint16_t C) { if (X < 160) Fb[X][Y] = C; }
void SFLASH_Read(void *p, uint32_t a, uint32_t n) { memcpy(p, Spi + a, n); }

static void Save(const char *Name)
{
	char Path[512];
	snprintf(Path, sizeof Path, "%s/%s.ppm", Out, Name);
	FILE *f = fopen(Path, "wb");
	fprintf(f, "P6 160 %d 255\n", H);
	for (int y = H - 1; y >= 0; y--) {
		for (int x = 0; x < 160; x++) {
			uint16_t c = Fb[x][y];
			uint8_t p[3] = { (c & 31) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c >> 11) * 255 / 31 };
			fwrite(p, 1, 3, f);
		}
	}
	fclose(f);
}

static void Vfo(int v, const char *Name, uint32_t F, uint8_t Mod, uint8_t Type, uint16_t Code, int Narrow, int Ch)
{
	memset(&gVfoState[v], 0, sizeof gVfoState[v]);
	memcpy(gVfoState[v].Name, Name, 10);
	gVfoState[v].RX.Frequency = gVfoState[v].TX.Frequency = F;
	gVfoState[v].RX.CodeType = gVfoState[v].TX.CodeType = Type;
	gVfoState[v].RX.Code = gVfoState[v].TX.Code = Code;
	gVfoState[v].gModulationType = Mod;
	gVfoState[v].bIsNarrow = Narrow;
	gVfoState[v].IsInscanList = 5;
	gVfoInfo[v] = gVfoState[v].RX;
	gSettings.VfoChNo[v] = Ch;
}

static void Menu(const char *Name, uint8_t Index)
{
	gScreenMode = SCREEN_MENU;
	gMenuIndex = Index;
	DISPLAY_Fill(0, 159, 0, 81, COLOR_BACKGROUND);
	MENU_Redraw(true);
	Save(Name);
	gScreenMode = SCREEN_MAIN;
}

int main(int argc, char **argv)
{
	FILE *f = argc == 3 ? fopen(argv[1], "rb") : NULL;
	Spi = malloc(1 << 22);
	if (!f || fread(Spi, 1, 1 << 22, f) != 1 << 22) return 1;
	Out = argv[2];
	for (int i = 0; i < 15; i++) gCalibration.BatteryCalibration[i] = 60 + i;
	gBatteryVoltage = 72;
	gSettings.BorderColor = 0xFFFF;
	gSettings.DualDisplay = 1; gSettings.DualStandby = 1; gSettings.WorkMode = 1; gSettings.WorkModeB = 1;
	gSettings.RogerBeep = 1;
	for (int Dark = 1; Dark >= LAST; Dark--) {
		char n[40];
#define N(s) (snprintf(n, sizeof n, "%s_%s", Dark ? "dark" : "light", s), n)
		gExtendedSettings.DarkMode = Dark;
		gSettings.BorderColor = Dark ? 0xFFFF : 0;
		UI_SetColors(Dark);
		Vfo(0, "PMR 8     ", 44609375, 0, CODE_TYPE_CTCSS, 1148, 1, 0);
		Vfo(1, "AIRBAND   ", 12150000, 1, CODE_TYPE_OFF, 0, 0, 1);
		gCurrentVfo = 0; gSettings.CurrentVfo = 0; gRadioMode = RADIO_MODE_QUIET;
		UI_DrawMain(false); Save(N("main"));
		gRadioMode = RADIO_MODE_RX;
		UI_DrawMain(false); UI_DrawBar(72, 0); ConvertRssiToDbm(180); UI_DrawRxDBM(0, false); Save(N("rx"));
		gRadioMode = RADIO_MODE_TX;
		UI_DrawMain(false); UI_DrawBar(50, 0); Save(N("tx"));
		gRadioMode = RADIO_MODE_QUIET;
		SELCALL_SetOwn("101", 3);
		for (const char *p = "101*102*3"; *p; p++) SELCALL_Feed(*p, 1000);
		gTimeSinceBoot = 121000;
		UI_DrawMain(false); gSelCallPending = true; Task_SelCall(); Save(N("call"));
		UI_DrawMain(false); Save(N("missed")); SELCALL_ShowList();
		memcpy(gDTMF_Input.String, "102*5---------", 14); gDTMF_Input.Length = 5;
		UI_DrawMain(false); UI_DrawDialog(); UI_DrawDTMF(); Save(N("dial"));
		UI_DrawMain(false); UI_DrawDialogText(DIALOG_VOX, true); Save(N("dialog"));
		UI_DrawMain(false); Menu(N("menu"), 4);
		gScreenMode = SCREEN_SETTING; MENU_DrawSetting(); Save(N("setting")); gScreenMode = SCREEN_MAIN;
		gSettings.DualDisplay = 0; UI_DrawMain(false); Save(N("single")); gSettings.DualDisplay = 1;
	}
	return 0;
}
