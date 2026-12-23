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

#include "misc.h"
#include "radio/scheduler.h"
#include "ui/dialog.h"
#include "ui/gfx.h"
#include "ui/helper.h"

void UI_DrawDialogText(UI_DialogText_t Text, bool bSet)
{
	UI_DrawDialog();

	gColorForeground = COLOR_FOREGROUND;

	switch (Text) {
	case DIALOG_AM_FIX:
		if (bSet) {
			UI_DrawString(10, 48, "AM Fix: Si", 10);
		} else {
			UI_DrawString(10, 48, "AM Fix: Off", 11);
		}
		break;
	case DIALOG_TX_PRIORITY:
		if (bSet) {
			UI_DrawString(10, 48, "TX PRI: Occ.", 12);
		} else {
			UI_DrawString(10, 48, "TX PRI: Sel.", 12);
		}
		break;

	case DIALOG_VOX:
		if (bSet) {
			UI_DrawString(10, 48, "VOX: Si ", 8);
		} else {
			UI_DrawString(10, 48, "VOX: Off", 8);
		}
		break;

	case DIALOG_TX_POWER:
		if (bSet) {
			UI_DrawString(10, 48, "Potenza: Bassa", 14);
		} else {
			UI_DrawString(10, 48, "Potenza: Alta ", 14);
		}
		break;

	case DIALOG_DUAL_STANDBY:
		if (bSet) {
			UI_DrawString(10, 48, "Doppio asc: Si   ", 17);
		} else {
			UI_DrawString(10, 48, "Doppio asc: Off  ", 17);
		}
		break;
	
	case DIALOG_KEY_BEEP:
		if (bSet) {
			UI_DrawString(10, 48, "Beep: Si     ", 13);
		} else {
			UI_DrawString(10, 48, "Beep: Off    ", 13);
		}
		break;

	case DIALOG_TOGGLE_SCANLIST:
		if (bSet) {
			UI_DrawString(10, 48, "Canale in lista", 15);
		} else {
			UI_DrawString(10, 48, "Canale tolto     ", 17);
		}
		break;

	case DIALOG_PLEASE_CHARGE:
		UI_DrawString(10, 48, "Batt. scarica!", 14);
		break;

	case DIALOG_NO_CH_AVAILABLE:
		UI_DrawString(10, 48, "Nessun canale  ", 15);
		break;
	}

	gRedrawScreen = true;
	VOX_Timer = 1200;
}

