#!/usr/bin/env bash
# Compiles, cooks and stages the Linux build into Saved/StagedBuilds/Linux. Prints BUILD SUCCESSFUL on success.
here=$(cd "$(dirname "$(readlink -f "$0")")/../.." && pwd)
"${UE_ROOT:-$HOME/tools/UE_5.4}/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$here/Kurukshetra.uproject" -platform=Linux -clientconfig=Development -build -cook -stage -pak -nop4 -utf8output -unattended
