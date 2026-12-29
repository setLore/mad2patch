#!/bin/sh
# starts.sh GAMEDIR PREFIX NAME FPS COUNT: starts that copy COUNT times; a picture 8 s and 9.5 s after each start, and what the threads do if it is black
cd "$(dirname "$0")/.."; for i in $(seq $5); do
  GAME=$1 PREFIX=$2 SHOT="8 9" timeout 30 python3 fps/run_test.py $3_$i $4 11 1 >/dev/null & (python3 fps/threads.py $3_$i 8.2 1 > logs/$3_$i.threads 2>&1) & wait; done
