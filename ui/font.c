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

#include "driver/serial-flash.h"
#include "driver/st7735s.h"
#include "misc.h"
#include "ui/font.h"
#include "ui/font_spleen.h"
#include "ui/gfx.h"

static void DrawAscii(uint8_t X, uint8_t Y, uint8_t c)
{
	const uint8_t *pRows = FontSpleen[(c < ' ' || c > '~') ? 0 : c - ' '];

	for (uint8_t i = 0; i < 8; i++) {
		ST7735S_SetPosition(X + i, Y - 16);
		for (uint8_t j = 16; j-- > 0; ) {
			const bool bSet = j > 0 && j < 15 && ((pRows[j - 1] << i) & 0x80U);

			ST7735S_SendU16(bSet ? gColorForeground : gColorBackground);
		}
	}
}

// 16x16 characters (two bytes, Chinese), from the SPI flash
static void DrawWide(uint8_t X, uint8_t Y, uint16_t c)
{
	uint8_t Bitmap[32];
	uint16_t Mask = 0x8000;

	SFLASH_Read(Bitmap, 0x002F8000 + (c * 34), 32);
	for (uint8_t i = 0; i < 16; i++) {
		ST7735S_SetPosition(X + i, Y - 16);
		for (uint8_t j = 0; j < 32; j += 2) {
			const uint16_t Pixel = (Bitmap[30 - j] << 8) | Bitmap[31 - j];

			ST7735S_SendU16((Pixel & Mask) ? gColorForeground : gColorBackground);
		}
		Mask >>= 1;
	}
}

void FONT_Draw(uint8_t X, uint8_t Y, const char *pString, uint8_t Size)
{
	uint8_t x = 0;

	for (uint8_t i = 0; i < Size; i++) {
		const uint8_t c = pString[i];

		if ((c >> 4) == 0xF) {
			i++;
			DrawWide(X + x, Y, ((c & 0xF) << 8) | (uint8_t)pString[i]);
			x += 16;
		} else {
			DrawAscii(X + x, Y, c);
			x += 8;
		}
		if (X + x >= 160) {
			x = 0;
			if (Y < 32) {
				Y = 96;
			} else {
				Y -= 16;
			}
		}
	}
}
