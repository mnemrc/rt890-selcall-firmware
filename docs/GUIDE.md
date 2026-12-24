# User guide

Names in **bold** are keys or menu entries. "Long" means held down.

## First steps

| To | Do |
|---|---|
| Switch between frequency and channel | **#** |
| Go to a channel | type 3 digits, such as `001`; with fewer, confirm with **MENU** |
| Go to a frequency | type it, confirm with **MENU** |
| Switch between the upper and lower line | **EXIT** |
| Next, previous | **UP**, **DOWN** |
| Open the menu | **MENU**; type a 2-digit number to jump to an entry |

The **MAIN** badge marks the line you are using. The frequency of the other one is dimmed.

## Reading the screen

- **Left**: `FM`, `AM`, `LSB` or `USB`; `RX` or `TX` while active.
- **Digits 1 to 8**: the scan lists the channel belongs to.
- **Right**: channel, tone, power (`H` or `L`), bandwidth (`W` wide, `N` narrow).
- **Receiving**: signal bar and level in dBm.
- **A slashed circle instead of H or L**: transmission is locked.

## Default keys

These apply to a radio without saved shortcuts. If you come from another firmware, your old ones may remain.
Change them in the menu (**Key 0 Long** and following), or restore them with **Reset Keys**.

| Key | Long press |
|---|---|
| 0 | FM radio |
| 1 | Scan |
| 2 | AM fix |
| 3 | VOX |
| 4 | TX power |
| 5 | Squelch level |
| 6 | Dual standby |
| 7 | Backlight |
| 8 | Frequency step |
| 9 | Preset channel |
| * | Show the TX frequency |
| # | Lock |
| MENU | Dial DTMF |
| EXIT | One or two lines |

| Side key | Short | Long |
|---|---|---|
| 1 | Monitor | Frequency detector |
| 2 | Roger beep | Flashlight |

**Spectrum** and **Call List** have no default key: assign them in the menu.

## At power on

| Hold | Effect |
|---|---|
| Both side keys | Flashing mode |
| Side key 1 + # | Turns the transmit lock on or off: the radio only listens |
| Side key 2 + # | Turns the band limits on or off |

## Selective calling

Each radio has a 3-digit code. A call rings only on the radio it is meant for.

### Set up

1. Write this radio's code, such as `101`, in **DTMF contact 16** with [CHIRP](https://chirpmyradio.com) and the
   driver in [tools/chirp](../tools/chirp). An empty contact turns selective calling off.
2. Leave **DTMF Mode** off, or the radio sends a contact at every PTT.
3. Leave the kill and stun codes empty: anyone who sends them can disable the radio.
4. Turn the radio off and on.
5. Assign **Call List** to a key.

Names for codes from 101 on are in [selcall_names.h](../helper/selcall_names.h), up to 8 characters each. Changing them
requires a rebuild. A code without a name is shown as a number.

### Call

Open DTMF dialing (**MENU** long by default), type the code and press PTT. The radio adds its own code: `102`
is sent as `102*101`. Use `000` to call everyone. Once a code is set, every 3-digit DTMF dial becomes a call.

### Send a status

Dial the code, **\***, a number from 1 to 9 and press PTT: `102*5` is sent as `102*101*5`. The text appears before you
send it, and on the other radio next to your name. `000*5` sends it to everyone.

| No. | Text | No. | Text | No. | Text |
|---|---|---|---|---|---|
| 1 | OK, copied | 4 | Arrived | 7 | Heading back |
| 2 | Call me back | 5 | Running late | 8 | Need help |
| 3 | On my way | 6 | On a break | 9 | Where are you? |

Only the number goes on air, so every radio needs the same list. The texts are in
[selcall_status.h](../helper/selcall_status.h), up to 14 characters each. Changing them requires a rebuild. Radios with version 0.1.0 show
a plain call.

### Who is using the radio

The last menu item, **Own Code**, picks the user from the phonebook: the radio takes that person's code, saves it in DTMF contact 16 and
keeps it at power off. The others see the name of whoever holds the radio. Two radios must not use the same entry. In
`selcall_names.h`, `""` skips a code.

### One-key statuses

Not in the released files: build with `make SELCALL_STATUS_CHANNELS=6 ENABLE_SPECTRUM_PRESETS=0` to use channels 1 to 6, or another number.

On those channels, a short press on **1** to **9** shows the status. Press the same key again within 5 seconds to transmit it to
everyone, without PTT. Any other key cancels. To type a channel number
there, press **0** first, then the three digits. If the channel is busy nothing is sent and you hear a low beep. The key lock
prevents sending by accident.

In this build the top bar shows the radio's own code and name on every channel, in the place of the roger beep and dual watch icons. On
those channels it also shows the last status sent (the name of the status list in green before the first one), in the place of VOX and voltage.

With a single frequency on screen, the free half lists the last two radios heard on those channels: name, last status and how long ago.
It only knows radios that called or sent a status since power on: a radio that is on but silent is not listed. While fewer than two radios
have been heard, and always on the other channels, it shows what was heard on this frequency:

- `TONE`: tone of the channel, or of the last signal if built with `ENABLE_HEARD_TONE=1`, and how long ago the last signal came.
- `DTMF`: last digits received. Before the first ones, `SIGNALS`: how many, and the strongest in dBm.

A second and a third list of nine statuses can be added in `selcall_status.h`, with names in `selcall_lists.h`. On those channels **\*** switches
between the lists, and the name of the one in use takes the place of the scan lists under the frequency. The second list is sent as `000#5` instead of `000*5`, the third as `000A5`, so the receiver always shows the right text.

### Receive

The radio rings when the caller releases PTT, even with the key beep off, and shows the caller for 10 seconds.
The caller's code then stays in green in the top bar, in the place of the VOX icon, until you open **Call List** or transmit.
**Call List** shows the last 8 calls: press it again to go further back. The list is cleared at power off.

Unless [confirmations](#confirmations) are built in, a lost digit means a lost call and nobody knows. If the first digit goes missing, raise **DTMF Delay**.
Other radios can call too, by sending `101*102` or `101*102*5` as plain DTMF.

### Confirmations

Not in the released files: build with `make SELCALL_STATUS_CHANNELS=6 ENABLE_SELCALL_ACK=1 ENABLE_SPECTRUM_PRESETS=0 ENABLE_FM_RADIO=0`.

A radio that receives a status on a status channel confirms it. The sender sees **Received by:** with up to four names,
and the status in the top bar turns green. If nobody confirms within a few seconds of free channel, it shows **No answer**.

- **The radio transmits by itself**, for about two seconds, with the microphone off, even with the keys locked. The transmit lock prevents it.
- It means that the radio got the status, not that somebody read it.
- The radios answer in phonebook order and wait while the channel is busy. Two radios that cannot hear each other may answer
  together, and both confirmations can be lost.
- Every radio needs its own phonebook entry, and the same phonebook.
- Calls without a status, statuses heard on other channels and radios left in the menu do not confirm.

Other radios can confirm status 5 of radio 101 by sending `101#102*5`, or `101#102#5` and `101#102A5` for the second and third list.

### Alarm status

Not in the released files: build with `make SELCALL_ALARM_STATUS=8` to use status 8, "Need help", or another number.

On the radios that receive it, a siren sounds until any key is pressed, even with the keys locked. That key does nothing
else. PTT stops it too, and transmits. The siren is silent while somebody talks, and the caller's name is red. It starts on the main
screen: a radio left in the menu sounds it on leaving the menu.

### Your own roger melody

Not in the released files: build with `make ENABLE_SELCALL_ROGER=1`. **Roger Beep** 1 then plays six quick tones made from the radio's
own code, so you can hear who has just talked. The tones sit halfway between the ZVEI ones, to keep real selective calling
decoders from reacting.

## Finding a frequency or a tone

Open the **frequency detector** and transmit close by. **#** switches between VHF and UHF.

To find the tone used on the current channel, press **\*** in the detector. The CTCSS or DCS code appears while somebody
transmits. You do not need it to listen: with no RX tone set you hear everything.

Built with `make ENABLE_HEARD_TONE=1`, the radio also looks for the tone during normal reception. On FM channels with no RX tone, after
about a second of signal, the code appears in green in the place of `OFF` and stays there until the next signal. It is only
shown: to transmit with it, set it in the menu. The same DCS code can have two names, such as `D023N` and `D047I`: the `N` one is shown.

This can also tell radios apart: give each one its own CTCSS TX tone and a five-letter name in `helper/tone_names.h`, and the name
appears in the place of the tone. The channel must have no RX tone, so you also hear everybody else on it. Anyone using the same
tone gets the same name.

## Spectrum

| Key | Effect |
|---|---|
| UP, DOWN | Move the center, or the frequency when on hold |
| 1 | Number of steps |
| 2, 5 | Next, previous band preset |
| 3 | Modulation |
| 4 | Step size |
| 6, 9 | Squelch trigger up, down |
| 7 | Hold on a frequency |
| 8 | Display mode |
| 0 | Filter |
| * | Scan delay |
| # | Narrow or wide |
| MENU | Go to that frequency |
| EXIT | Leave |

## If something is wrong

| Problem | Try |
|---|---|
| Typing a number enters a frequency | Press **#** to go to channels |
| It does not transmit | Is there a slashed circle? Turn the transmit lock off |
| Aircraft are distorted | Set **Modulation** to `AM` |
| It does not start | Enter flashing mode and flash again |
