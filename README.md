# RT-890 firmware with selective calling

Custom firmware for the **Radtel RT-890**, based on
[OEFW-community/RT-890-custom-firmware](https://github.com/OEFW-community/RT-890-custom-firmware). It adds DTMF
selective calling with a phonebook, and a cleaner screen.

| Main | Receiving | Menu | Incoming call |
|---|---|---|---|
| ![Main screen](docs/images/main.png) | ![Receiving](docs/images/rx.png) | ![Menu](docs/images/menu.png) | ![Call](docs/images/call.png) |

*Drawn on a PC by the firmware's own screen code ([tools/uisim](tools/uisim)).*

> **Use at your own risk.** Back up the SPI flash before anything else: it holds the calibration, which is unique to
> your radio.

## What has been tried

| Part | Status |
|---|---|
| Boot, channels, settings and calibration kept | an earlier build without the new look, on one radio (PCB 2.0) |
| New look | on a PC only |
| Selective calling | tested on a PC, not yet between two radios |
| Confirmations, alarm status, heard tone | tested on a PC only |

## What this version adds

- **Selective calling**: dial a 3-digit code and only that radio rings. `000` rings all of them.
- **Numbered statuses**: dial `102*5` and radio 102 shows "Running late". Nine texts, sent as plain DTMF.
- **Phonebook and call list**: the screen shows who called and how long ago, for the last 8 calls. The code of a missed call stays in the top bar.
- **New look**: sans-serif font, readable small text, clearer colors, highlighted menu row, and the frequency
  you are not using is dimmed.
- **English or Italian** menus.

Everything else comes from OEFW: spectrum with waterfall, 8 scan lists, frequency and tone detector, FM radio, AM fix,
SSB reception, TX lock. See the [original README](docs/OEFW-README.md).

To make room, voice prompts, NOAA and the light theme are off by default. They can be [built back in](#build).

## Which radio

| Board | Status |
|---|---|
| PCB 2.0 | the released files are for this one |
| PCB 2.1 / 2.1Q | **do not flash the released files.** `make PCB_VER_2_1=1` builds, but nobody has tried it |

## Install

You need the programming cable and a charged battery.

1. **Back up.** Radio on as usual, cable connected:
   ```
   pip install pyserial
   python3 tools/mb_tool.py -p /dev/ttyUSB0 dump-spi --banked spi_backup.bin
   ```
   It takes several minutes per copy. The file must be 4194304 bytes. Make two and check that they are identical. Keep your current firmware file
   too, if you have it: it cannot be read back from the radio.
2. **Download** `rt890-selcall-en.bin` or `rt890-selcall-it.bin` from
   [Releases](https://github.com/mnemrc/rt890-selcall-firmware/releases).
3. **Enter flashing mode.** Turn the radio off, hold **both side keys** and turn it on. The screen may stay dark.
4. **Flash** with [RT-890-Flasher](https://github.com/OEFW-community/radtel-rt-890-flasher) on Windows, or
   [RT-890-python-flasher](https://github.com/OEFW-community/RT-890-python-flasher) on macOS and Linux:
   ```
   python3 rt_890_flasher.py /dev/ttyUSB0 rt890-selcall-en.bin
   ```

Channels and settings are kept. The factory bootloader is not touched: if the radio does not start, repeat from step 3
with this or your previous firmware.

## Use

The [user guide](docs/GUIDE.md) covers the keys, the menus and selective calling. Also
[in Italian](docs/GUIDA.it.md).

## Build

With `arm-none-eabi-gcc` installed:

```
git clone --recursive https://github.com/mnemrc/rt890-selcall-firmware
cd rt890-selcall-firmware
make
```

The result is `firmware.bin`. For Italian, first run `git checkout italian`. Run `make clean` whenever you change
options. Your own phonebook goes in [helper/selcall_names.h](helper/selcall_names.h), your status
texts in [helper/selcall_status.h](helper/selcall_status.h).

| Option | Default | Effect |
|---|---|---|
| `ENABLE_SELCALL` | 1 | Selective calling |
| `SELCALL_STATUS_CHANNELS` | 0 | On channels 1 to N, keys 1-9, pressed twice, send that status to everyone, see the [guide](docs/GUIDE.md#one-key-statuses). It only fits with `ENABLE_SPECTRUM_PRESETS=0` |
| `ENABLE_SELCALL_ROGER` | 0 | Roger beep 1 becomes a six-tone melody made from the radio's own code, different on every radio |
| `ENABLE_SELCALL_ACK` | 0 | Radios confirm the statuses they receive. **They transmit by themselves**, see the [guide](docs/GUIDE.md#confirmations). Needs `SELCALL_STATUS_CHANNELS`, and to fit also `ENABLE_FM_RADIO=0` |
| `SELCALL_ALARM_STATUS` | 0 | Number of the status, in both lists, that sounds a siren until a key is pressed, see the [guide](docs/GUIDE.md#alarm-status) |
| `ENABLE_HEARD_TONE` | 0 | Shows the CTCSS or DCS code of the signal on channels without one, or the name given to it in `helper/tone_names.h`, see the [guide](docs/GUIDE.md#finding-a-frequency-or-a-tone) |
| `ENABLE_NOAA` | 0 | NOAA weather channels. They only just fit with the other defaults |
| `ENABLE_VOICE_PROMPT` | 0 | Voice prompts |
| `ENABLE_LIGHT_THEME` | 0 | Light theme and its menu entry |
| `ENABLE_MULTIBOOT` | 0 | Up to 5 firmwares on one radio. Also needs `ENABLE_SPECTRUM_PRESETS=0` and either `ENABLE_SELCALL=0` or `ENABLE_FREQ_DETECTOR=0` |

Checks: `make -C tests/selcall` tests the calling protocol on a PC.

## Credits and license

[Apache 2.0](LICENSE), like the original.

- [DualTachyon](https://github.com/DualTachyon/radtel-rt-890-oefw), who wrote the first open firmware for this radio
- [OEFW-community](https://github.com/OEFW-community/RT-890-custom-firmware) and its contributors
- [Spleen](https://github.com/fcambus/spleen) font by Frederic Cambus, [BSD 2-Clause](LICENSES/Spleen-BSD-2-Clause.txt)
- Selective calling and interface changes by [mnemrc](https://github.com/mnemrc)

Transmit only where you are licensed or allowed to.
