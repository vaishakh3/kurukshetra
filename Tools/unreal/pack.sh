#!/usr/bin/env bash
# Compiles, cooks and stages the Linux build into Saved/StagedBuilds/Linux. Prints BUILD SUCCESSFUL on success.
set -eu
here=$(cd "$(dirname "$(readlink -f "$0")")/../.." && pwd)
profile="$here/Saved/StagedBuilds/Linux/Kurukshetra/Saved"
if [[ -d "$profile/KuruSaves" || -d "$profile/Config" ]]; then
    backup=$(mktemp -d "$here/Saved/pre-stage.XXXXXXXX")
    for part in KuruSaves Config; do
        if [[ -d "$profile/$part" ]]; then cp -a "$profile/$part" "$backup/"; fi
    done
    restore_profile() {
        mkdir -p "$profile"
        cp -an "$backup/." "$profile/"
        for part in KuruSaves Config; do
            if [[ -d "$backup/$part" ]] && ! diff -qr "$backup/$part" "$profile/$part"; then
                echo "Staged $part differs; original retained at $backup" >&2
                return 1
            fi
        done
        rm -r -- "$backup"
    }
    trap restore_profile EXIT
fi
"${UE_ROOT:-$HOME/tools/UE_5.4}/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$here/Kurukshetra.uproject" -platform=Linux -clientconfig=Development -build -cook -stage -pak -nop4 -utf8output -unattended
