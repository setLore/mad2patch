#!/bin/bash
# menus.sh "SETTINGS" ... (up to 4): the same level (LEVEL=, default the card game's menu) with each, side by side, no buttons pressed; pictures at SHOT= -> logs/cmp.png, a row for each
cd "$(dirname "$(readlink -f "$0")")/.."; export HUD=0 LEVEL=${LEVEL:-Card_Match_Game} SHOT="${SHOT:-7.5 9 10.5 12}" MAD2RAW=1; x=("" -c -d -e); i=0; rm -f logs/m[0-3]*.png
for s in "$@"; do (env DXVK="d3d9.maxFrameRate = 0" $s PREFIX=$PWD/test-prefix${x[$i]} timeout $((${T:-14}+12)) python3 fps/run_test.py m$i 0 ${T:-14} 1 "${PAD:-0:0:0:0}" | grep CRASH) & i=$((i+1)); done; wait; rm -rf test-lv
python3 - <<'P'
from PIL import Image
import os
o=Image.new('RGB',(4*330,4*190),'red')
for r in range(4):
  for k in range(4):
    f=(lambda q:__import__('os').path.join(__import__('os').environ.get('MAD2TESTS','.'),q))('logs/')+f'm{r}{"" if not k else "-%d"%(k+1)}.png'
    if os.path.exists(f): im=Image.open(f).convert('RGB'); im.thumbnail((328,188)); o.paste(im,(k*330,r*190))
o.save((lambda q:__import__('os').path.join(__import__('os').environ.get('MAD2TESTS','.'),q))('logs/cmp.png'))
P
