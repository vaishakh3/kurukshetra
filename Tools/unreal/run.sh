#!/usr/bin/env bash
# Runs the staged build for T seconds, saving a frame every E seconds to /tmp/ueshots and the log to /tmp/uerun.log.
# T=300 E=1.5 Tools/unreal/run.sh -KuruAuto -KuruSpeed=3 -KuruChapter=D18
here=$(cd "$(dirname "$(readlink -f "$0")")/../.." && pwd)
rm -rf /tmp/ueshots; mkdir -p /tmp/ueshots; cd "$here/Saved/StagedBuilds/Linux"
DISPLAY=${DISPLAY:-:0} timeout ${T:-300} ./Kurukshetra.sh -KuruShots=/tmp/ueshots -KuruShotEvery=${E:-5} -windowed -ResX=1600 -ResY=900 -nosplash -stdout "$@" > /tmp/uerun.log 2>&1
true
