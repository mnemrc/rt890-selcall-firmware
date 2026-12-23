#!/usr/bin/env bash
# Usage: run.sh <firmware source dir> <SPI flash dump> <output dir>
# Renders the firmware screens to PNG on macOS (clang + sips). Hardware symbols are stubbed: functions return 0, data is zeroed.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); S=$(cd "$1" && pwd); O=$3; mkdir -p "$O"
SDK=$(dirname "$(dirname "$(find "$S/external" -path '*libraries/cmsis' -type d | head -1)")")
DUMP=$2
build() {
clang -w -std=c2x -fshort-enums -fno-builtin -O0 -DAT32F421C8T7 -DGIT_HASH='"sim"' \
	-DENABLE_SELCALL -DENABLE_AM_FIX -DENABLE_SPECTRUM -DENABLE_FM_RADIO -DENABLE_RX_BAR -DENABLE_TX_BAR \
	-DENABLE_SCANLIST_DISPLAY -DENABLE_FREQ_DETECTOR ${SIM_FLAGS:-} \
	-I "$S" -I "$SDK/libraries/cmsis/cm4/device_support" -I "$SDK/libraries/cmsis/cm4/core_support" -I "$SDK/libraries/drivers/inc" \
	"$HERE/sim.c" "$S"/ui/{gfx,font,helper,main,vfo,menu,dialog}.c "$S"/app/{menu,css,radio}.c "$S"/task/selcall.c \
	"$S"/helper/{helper,inputbox,dtmf,selcall}.c "$S"/radio/settings.c "$S"/driver/battery.c "$S"/radio/scheduler.c "$S"/misc.c \
	"$@"
}
echo > "$O/stubs.c"
build "$O/stubs.c" -o "$O/sim" 2>&1 | sed -n 's/^ *"_\([A-Za-z0-9_]*\)", referenced from:.*/\1/p' | sort -u > "$O/undef" || true
while read -r n; do
	if grep -rqE "^extern [^(]*\b$n\b[^(]*;" "$S" --include='*.h'; then echo "long long $n[128];"; else echo "long $n(void) { return 0; }"; fi
done < "$O/undef" > "$O/stubs.c"
build "$O/stubs.c" -o "$O/sim"
"$O/sim" "$DUMP" "$O"
