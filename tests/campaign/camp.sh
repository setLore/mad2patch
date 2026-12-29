#!/bin/bash
# camp.sh PART ...: parts of the final campaign, one after the other, each inside slot.py with ONE place (so two parts run side by side, never more than two games). Results: logs/camp/PART.txt
#  lock-I-N[-START[-SEED]]  every N-th level from I on, step by step against the original at 60: 240, 30 and mixed fps, poses blended (PICS= empty)      lockp-I-N  the same with pictures compared (Smooth off)
#  lev-I-N-FPS     levels in real time, ~20 s each, pad moving, box test asked twice (MAD2BOX=2), last picture      exit-FPS   Exit Story from 6 levels      tour-FPS   all 43 levels in one game
#  boost-SEED      landing boosts counted at 240      race   sounds stopped by a second thread all the time      long-SECONDS-SEED   random play for so long, memory written down
cd "$(dirname "$(readlink -f "$0")")/.."; [ -n "$MAD2SLOT" ] || { echo "only inside fps/slot.py"; exit 1; }; mkdir -p logs/camp
L=(animal_chess BraveNewWild Card_Match_Game ConvoyChase Credits Dam_Busters DivingLocation_IslandFever DivingLocation_PrepareToLaunch DivingLocation_RitesOfPassage DivingLocation_Waterhole DrMelman DutyFree FixThePlane golf_3holes golf_baggagecheck golf_cake golf_cratercrossing golf_crossedpaths golf_foosaBall golf_junkyard golf_lovelylumps golf_maze Golf_minigame golf_ravenousRhinos golf_targetTree HungryHippo IslandFever map MartyRace Minigame_Diving_Location_Menu Minigame_HotDurian Morts_Adventure MultiplayerTourneyFinish penguins penguins2 Prepare2Launch Prepare2Launch_Plane RitesOfPassage RoP_MusicalChairs Soccer title VolcanoRave Watercaves Waterhole Wooing_Gloria)
for part in "$@"; do IFS=- read -r what a b c d <<< "$part"; O=logs/camp/$part.txt; t0=$SECONDS
case $what in
lock|lockp) C=(); for ((i=a; i<${#L[@]}; i+=b)); do l=${L[i]}; w=79; q=5; [ $l = title ] && q=3; case $l in golf*|Golf*|ConvoyChase) w=76;; esac; C+=("$l::${d:-$q}:$w"); [ -n "$c" ] && [ "$c" != 0 ] && C[-1]="$l:$c:${d:-5}:$w"; done
   P=""; [ $what = lockp ] && P=60; env TAG=$part PICS=$P STEPS=${STEPS:-1300} SECS=60 MODES="${MODES:-ref 240 30 0}" python3 fps/lockrun.py "${C[@]}" > $O 2>&1;;
lev) TAG=$part MAD2CAP=$c MAD2BOX=2 HUD=0 DXVK="d3d9.maxFrameRate = 0" python3 fps/levels.py $a $b 20 1 0 > $O 2>&1; for f in logs/L1${part}_*.bin.box; do [ -e $f ] && echo "$f: $(tail -1 $f)"; done >> $O;;
exit) TAG=$part python3 fps/exits.py $a Morts_Adventure penguins IslandFever Prepare2Launch Waterhole VolcanoRave > $O 2>&1;;
tour) TAG=$part SECS=${SECS:-240} python3 fps/tour.py $a > $O 2>&1;;
boost) rm -f logs/$part.bin*; env LEVEL=Waterhole MAD2SEED=$a MAD2CAP=240 HUD=0 DXVK="d3d9.maxFrameRate = 0" timeout 80 python3 fps/run_test.py $part 0 64 1 land > /dev/null 2>&1; { python3 -B fps/analyse.py $part 2>/dev/null | grep "ticks/s"; python3 -B fps/landings.py $part; } > $O 2>&1;;
race) env LEVEL=MartyRace MAD2RACE=3:7 MAD2STALL=92:106:6 MAD2CAP=240 HUD=0 DXVK="d3d9.maxFrameRate = 0" timeout 60 python3 fps/run_test.py $part 0 44 1 "0:0:0:0;500:0:0:32767;2500:4096:0:32767;2600:0:0:32767" > $O 2>&1;;
long) TAG=$part SECS=$a EXTRA="python3 $PWD/fps/memory.py 60 $((a / 60 - 1))" python3 fps/monkey.py ${LV:-Waterhole}:$b:${WHAT:-895} > $O 2>&1;;
*) echo "camp.sh: what is $part?"; continue;; esac
rm -rf test-lv/*$part*; echo "$part: $((SECONDS - t0)) s"; done
