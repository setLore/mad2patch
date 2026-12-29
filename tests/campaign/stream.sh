#!/bin/bash
# stream.sh DLL PART ...: parts of camp.sh one after the other, each with its own booking of ONE place (two streams at the same time = the whole campaign; other tests get in between)
cd "$(dirname "$(readlink -f "$0")")/.."; d=$1; shift; for p in "$@"; do python3 fps/slot.py --as=main --dll=$d --max=1500 campaign/camp.sh $p; done
