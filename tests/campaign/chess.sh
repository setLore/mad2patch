#!/bin/sh
# chess.sh NAME CAP [SECONDS]: Jungle Chess, 1 player, team Madagascar = the computer moves first; pictures every 3 s -> logs/NAME*.png. Run inside slot.py
cd "$(dirname "$(readlink -f "$0")")/.."; n=$1; cap=$2; s=${3:-58}
PAD=${PAD:-"0:0:0:0;13000:4096:0:0;13150:0:0:0;16500:0:-32767:0;16700:0:0:0;17500:4096:0:0;17650:0:0:0;21000:0:32767:0;21200:0:0:0;22000:0:32767:0;22200:0:0:0;23000:4096:0:0;23150:0:0:0;27500:4096:0:0;27650:0:0:0"}
LEVEL=animal_chess MAD2RAW=1 HUD=0 DXVK="d3d9.maxFrameRate = ${LIM:-0}" MAD2CAP=$cap MAD2SET="${SET:-who_controls_RED?:${AI:-12}:30000;who_controls_BLUE?:${AI:-12}:30500}" MAD2SEC=250 SHOT="${SHOT:-14 16 18 20 22 24 26 28 30 33 36 40 45 50 55}" python3 fps/run_test.py $n 0 $s ${TICK:-1} "$PAD"
