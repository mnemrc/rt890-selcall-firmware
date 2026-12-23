#!/usr/bin/env bash
# Usage: sheet.sh <dir with .ppm> -> one enlarged PNG per screen plus sheet.png
exec uv run -q --with pillow python - "$1" <<'P'
import sys,glob,os
from PIL import Image
fs=sorted(glob.glob(sys.argv[1]+"/*.ppm")); ims=[Image.open(f).resize((480,291),0) for f in fs]
for f,i in zip(fs,ims): i.save(f[:-3]+"png")
c=3; s=Image.new("RGB",(c*490+10,(len(ims)+c-1)//c*301+10),(90,90,110))
for k,i in enumerate(ims): s.paste(i,(10+k%c*490,10+k//c*301))
s.save(sys.argv[1]+"/sheet.png")
P
