/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include "app/radio.h"
#include "driver/battery.h"
#include "helper/dtmf.h"
#include "helper/inputbox.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "task/selcall.h"
#include "ui/main.h"
#include "ui/vfo.h"

#if SELCALL_STATUS_CHANNELS
static bool bStatusChannel;	// how the bar on screen was drawn
#endif

void UI_DrawLock(void)
{
#if SELCALL_STATUS_CHANNELS
	SELCALL_DrawStatus();
#else
	const bool bStunned = gSettings.DtmfState == DTMF_STATE_STUNNED;

	UI_DrawStatusIcon(STATUS_LOCK_X, ICON_LOCK, bStunned || gSettings.Lock, bStunned ? COLOR_RED : COLOR_FOREGROUND);
#endif
}

static void DrawStatusIcons(void)
{
#if SELCALL_STATUS_CHANNELS
	bStatusChannel = SELCALL_OnStatusChannel();
#endif
	UI_DrawLock();
#if !SELCALL_STATUS_CHANNELS
	UI_DrawStatusIcon(56, ICON_DUAL_WATCH, gSettings.DualStandby, COLOR_FOREGROUND);
#endif
#ifdef ENABLE_SELCALL
	SELCALL_DrawStatus();
#else
	UI_DrawStatusIcon(80, ICON_VOX, gSettings.Vox, COLOR_FOREGROUND);
#endif
	UI_DrawRoger();
	UI_DrawRepeaterMode();
	UI_DrawStatusIcon(139, ICON_BATTERY, true, COLOR_FOREGROUND);
	UI_DrawBattery(!gSettings.RepeaterMode);
}

void DrawStatusBar(void)
{
	DISPLAY_Fill(0, 159, 0, 96, COLOR_BACKGROUND);
	// DISPLAY_DrawRectangle0(0, 41, 160, 1, gSettings.BorderColor);

	#ifdef ENABLE_STATUS_BAR_LINE
		DISPLAY_DrawRectangle0(0, 83, 160, 1, COLOR_GREY);
	#endif

	DrawStatusIcons();
}

#if SELCALL_STATUS_CHANNELS
void UI_UpdateStatusChannel(void)
{
	const uint8_t Y = gSettings.CurrentVfo ? 42 : 1;	// the half without the selected VFO

	if (SELCALL_OnStatusChannel() == bStatusChannel) {
		return;
	}
	DISPLAY_Fill(0, 159, 84, 96, COLOR_BACKGROUND);
	DrawStatusIcons();
	if (gScannerMode) {
		UI_DrawScan();
	}
	if (gSettings.DualDisplay == 0 && gCurrentVfo == gSettings.CurrentVfo) {
		DISPLAY_Fill(1, 158, Y, Y + 39, COLOR_BACKGROUND);
		UI_DrawVoltage(!gSettings.CurrentVfo);
	}
	gColorForeground = COLOR_FOREGROUND;
}
#endif

void UI_DrawMain(bool bSkipStatus)
{
	if (bSkipStatus) {
		DISPLAY_Fill(0, 159, 0, 81, COLOR_BACKGROUND);
		// DISPLAY_DrawRectangle0(0, 41, 160, 1, gSettings.BorderColor);
	} else {
		DrawStatusBar();
	}

	if (gSettings.DualDisplay == 0 && (gRadioMode != RADIO_MODE_RX || gSettings.CurrentVfo == gCurrentVfo)) {
		UI_DrawVfo(gSettings.CurrentVfo);
		UI_DrawVoltage(!gSettings.CurrentVfo);
	} else {
		UI_DrawVfo(!gCurrentVfo);
		UI_DrawVfo(gCurrentVfo);
	}

	if (gInputBoxWriteIndex != 0) {
		if (WORKMODE(gSettings.CurrentVfo)) {
			UI_DrawDigits(gInputBox, gSettings.CurrentVfo);
		} else {
			UI_DrawFrequencyEx(gInputBox, gSettings.CurrentVfo, gFrequencyReverse);
		}
	}
	if (gRadioMode != RADIO_MODE_RX && gRadioMode != RADIO_MODE_TX) {
		UI_DrawMainBitmap(true, gSettings.CurrentVfo);
	}
	if (gRadioMode == RADIO_MODE_RX && gDTMF_WriteIndex != 0) {
		gDataDisplay = false;
		UI_DrawDTMFString();
		if (gDTMF_Settings.Display) {
			gDataDisplay = true;
		}
	}
}

void UI_DrawRepeaterMode(void)
{
	if (SELCALL_OnStatusChannel()) {
#ifdef ENABLE_SELCALL
		SELCALL_DrawStatus();
#endif
		return;
	}
	if (gSettings.RepeaterMode) {
		DISPLAY_DrawRectangle0(109, 86, 30, 8, gColorBackground);
		UI_DrawStatusIcon(109, gSettings.RepeaterMode == 1 ? ICON_TR : ICON_RR, true, COLOR_FOREGROUND);
	}
}

void UI_DrawBattery(bool bDisplayVoltage)
{
	uint8_t i;
	uint16_t Color;

	for (i = 15; i > 0; i--) {
		if (gBatteryVoltage > gCalibration.BatteryCalibration[i - 1]) {
			break;
		}
	}
	if (i < 6) {
		Color = COLOR_RED;
	} else if (i < 7) {
		Color = COLOR_RGB(31, 41, 0);
	} else {
		Color = COLOR_GREEN;
	}
	DISPLAY_DrawRectangle0(142, 86, 15 - i, 8, gColorBackground);
	DISPLAY_DrawRectangle0(157 - i, 86, i, 8, Color);

	// Battery voltage
	if (bDisplayVoltage && !SELCALL_OnStatusChannel()) {
		UI_DrawStatusIcon(109, ICON_RR, false, 0);	// Clear Repeater icon
		gColorForeground = COLOR_FOREGROUND;
		Int2Ascii(gBatteryVoltage, 2);
		gShortString[2] = gShortString[1];
		gShortString[1] = '.';
		gShortString[3] = 'V';
		UI_DrawSmallString(109, 86, gShortString, 4);
	}
}

