#!/usr/bin/env bash
# Runs one of the Tools/unreal Python scripts headless in the editor:  Tools/unreal/import.sh import_assets.py world_d01
set -eo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd); script=$1; shift
"${UE_ROOT:-$HOME/tools/UE_5.4}/Engine/Binaries/Linux/UnrealEditor-Cmd" "$here/Kurukshetra.uproject" \
    -run=pythonscript -script="$here/Tools/unreal/$script $*" -nullrhi -unattended -nosplash \
    -stdout -FullStdOutLogOutput 2>&1 |
    awk '/KURU_|Error:|Success -/ {print substr($0,1,300)} /Error: KURU_/ {failed=1} END {exit failed}' |
    tail -40
