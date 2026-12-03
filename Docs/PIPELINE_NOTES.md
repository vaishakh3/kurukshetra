# Pipeline notes (working facts, verified on this machine)

## Core
- Build + test: `cmake -S Source/KurukshetraCore -B build/core -G Ninja -DCMAKE_CXX_COMPILER=g++ && cmake --build build/core && build/core/kuru_tests`
  (clang++ cannot link here: no libstdc++ for it. Use g++.)
- Story audit: `python3 Tools/content/build.py && build/core/kuru_audit Content/Kurukshetra` (exit 0 = no errors).
- Content source of truth is `Tools/content/day01.py` and `Tools/content/outline.py`; `Content/Kurukshetra/**.json` is generated.
- Chapter `order` = day * 10 (D14N = 145, A01 = 190, A02 = 200).

## Characters (Blender 4.5.17 at ~/tools/blender-4.5.17-linux-x64/blender)
- Base humans come from MPFB 2.0.18 (GPL tool, output and bundled assets CC0), installed as extension `bl_ext.user_default.mpfb`.
- CC0 MakeHuman system assets + faceunits01 + visemes01 are unpacked in
  `~/.config/blender/4.5/extensions/.user/user_default/mpfb/data/` (skins, hair, eyes, eyebrows, eyelashes, teeth, tongue, targets/faceunits, targets/visemes).
  Downloads kept in `~/tools/mh_packs/`.
- Working recipe: `Tools/blender/human_test.py` (create_human with macro dict, set_character_skin, add_mhclo_asset, add_builtin_rig "game_engine" = 53 bones). Cycles OptiX render of a head takes ~5 s on the T4.
- Base mesh: 19158 verts, 1.88 m tall at scale 0.1. Hair assets are card meshes.
- Still to do: face shaping toward the references, skin tone (Arjuna warm brown, Krishna blue-grey), costume, faceunit shape keys for speech, glTF export.

## Interim playable
- Decision: while UE5 is unavailable, Day 1 is made playable in the browser (three.js) with KurukshetraCore compiled to WASM (emscripten, not yet installed) and Blender glTF exports. Labelled as interim, not the UE build.

## Characters: current state (verified renders in ArtSource/Characters/renders)
- `Tools/blender/kuru_human.py` is the shared library (build_human, shell = garment cut from the body by a signed field, loft = draped ring cloth, prop = rigid bone prop, strip_helpers, export_glb, setup_render/shoot).
- `Tools/blender/arjuna.py`, `Tools/blender/krishna.py` generate `ArtSource/Characters/{Arjuna,Krishna}.blend`, textures, three renders each, and `Web/public/assets/{arjuna,krishna,gandiva}.glb` (about 3.5 MB each, WEBP textures, 53-bone `game_engine` rig, 27 ARKit-style face shape keys on the body mesh).
  Run: `blender -b --python Tools/blender/arjuna.py -- $PWD/ArtSource/Characters` (about 40 s each; add `--norender` to skip renders).
- Axes in Blender: character faces -Y, +X is the character's left, Z up; 1.88 m tall. Bone names: pelvis, spine_01..03, neck_01, head, clavicle/upperarm/lowerarm/hand_{l,r}, thigh/calf/foot/ball_{l,r}, fingers.
- Gotcha: set `image.colorspace_settings` BEFORE writing pixels, or the generated image is wiped.
- No animations are authored in Blender yet; the web build animates bones procedurally.
- Still missing: chariot, horses, Bhishma/Drona/others (plan: recolour/re-dress variants from the same library), environment kit.

## Browser interim build (Web/)
- emsdk 3.1.74 at `~/tools/emsdk` (`source ~/tools/emsdk/emsdk_env.sh`). Node 24 / npm 11 present.
- `Web/bridge/build.sh` compiles the core + `Web/bridge/Bridge.cpp` (embind, JSON-string API) to `Web/src/wasm/kuru.{js,wasm,data}`; content is preloaded at `/content`, saves use the real SaveStore on `/saves` (mount IDBFS there from JS and call `FS.syncfs`).
- Bridge functions: init, newGame(chapter), state, beat, complete(id), skip, advance, check(exprJson), autosave, saveSlot, loadSlot(""=latest), listSaves, labelFor(person), lookUpdate(dt, candidatesJson), lookCycle, lookRelease, exchangeStart(patternJson, assist, firstLesson), exchangeAssist, exchangePress("brace"|"evade"|"act"|"call"), exchangeStillness, exchangeTick(dtMs), companionIssue(intent, target, now, verdict, reason), companionTick, companionProgress/Complete/Fail/Find, companionSilent, companionScripted, companionMaySpeak.
- Not yet written: the three.js game itself (Web/src), Vite project, world/chariot/horse assets.
