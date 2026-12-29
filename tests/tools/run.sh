#!/bin/sh
# Runs the test copy in Proton with its own prefix: tools/run.sh [GAME_FOLDER]. FPS=0 (default) no limit, FPS=60 a limit of 60. DXVK="..." other DXVK settings instead. PROTON=path: another Proton. RUNTIME=folder of the Steam Linux Runtime. DLOG=folder for the DXVK log.
H=$(cd "$(dirname "$0")/.." && pwd); G=${1:-$H/test}
export STEAM_COMPAT_DATA_PATH="${PREFIX:-$H/test-prefix}" STEAM_COMPAT_CLIENT_INSTALL_PATH="$HOME/.local/share/Steam" SteamAppId=0 SteamGameId=0 MAD2_TEST=1
export STEAM_COMPAT_INSTALL_PATH="$G" STEAM_COMPAT_MOUNTS="$H"
export DXVK_CONFIG="${DXVK:-d3d9.presentInterval = 0; d3d9.maxFrameRate = ${FPS:-0}}" DXVK_LOG_PATH="${DLOG:-$H/logs}" DXVK_HUD=${HUD:-fps}
cd "$G" && exec "${RUNTIME:-$HOME/.local/share/Steam/steamapps/common/SteamLinuxRuntime_4}/_v2-entry-point" --verb=waitforexitandrun -- "${PROTON:-/usr/share/steam/compatibilitytools.d/proton-cachyos-slr/proton}" waitforexitandrun "$G/Mad2.exe"
