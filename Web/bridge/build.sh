#!/usr/bin/env bash
# Builds KurukshetraCore to WebAssembly for the interim browser build. Needs emsdk 3.1.74 on PATH.
set -euo pipefail
cd "$(dirname "$0")/../.."
python3 Tools/content/build.py >/dev/null
CORE=Source/KurukshetraCore
em++ -O2 -std=c++17 -fexceptions -I$CORE/Public -I$CORE/ThirdParty \
  $CORE/Private/Campaign.cpp $CORE/Private/Companion.cpp $CORE/Private/Exchange.cpp $CORE/Private/Recognition.cpp $CORE/Private/Save.cpp \
  Web/bridge/Bridge.cpp -lembind -lidbfs.js \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1 -sEXPORTED_RUNTIME_METHODS=FS,IDBFS \
  --preload-file Content/Kurukshetra/Chapters@/content/Chapters --preload-file Content/Kurukshetra/Knowledge@/content/Knowledge \
  -o Web/src/wasm/kuru.js
