#!/bin/sh
# muffin.sh N: an X screen of its own (:N, 1920x1080) with Muffin, Cinnamon's window manager. Needs the packages muffin cinnamon-desktop cinnamon-settings-daemon startup-notification xenity unpacked (pacman -Sp gives the links) and, in their schemas folder, all schemas compiled together; path below
Xwayland :$1 -geometry 1920x1080 -noreset & 
i=0; while [ ! -S /tmp/.X11-unix/X$1 ] && [ $i -lt 50 ]; do sleep .1; i=$((i+1)); done
export DISPLAY=:$1 GSETTINGS_BACKEND=memory XDG_CURRENT_DESKTOP=X-Cinnamon; unset XAUTHORITY
(sleep 2; o=$(xrandr | awk "/ connected/{print \$1; exit}"); xrandr --output $o --mode 1920x1080; sleep 1; xrandr | grep -E "Screen|\*") &
exec bwrap --dev-bind / / --overlay-src /usr --overlay-src "${MUFFIN:?folder with an unpacked muffin package, .../usr}" --ro-overlay /usr env -u WAYLAND_DISPLAY muffin --x11
