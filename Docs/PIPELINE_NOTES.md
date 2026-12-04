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

## Chariot and horse (verified renders in ArtSource/Vehicles/renders)
- `Tools/blender/chariot_horse.py -- $PWD/ArtSource/Vehicles` writes Chariot.blend, Horse.blend, `Web/public/assets/chariot.glb` (0.26 MB) and `horse.glb` (0.04 MB).
- Chariot: faces -Y in Blender (so -Z... after glTF Y-up export forward is +Z? check in three.js), origin on ground under axle, wheel radius 0.72, floor top at z = 0.87, driver's step forward/lower at y = -0.95, pole to y = -3.6, yoke at y = -3.55 (x ±1.25). Nodes: Chariot (root empty), Chariot_Body/Frame/Fittings/Canopy/Banner, Wheel_L / Wheel_R (spin about local X).
- Horse: faces -Y, about 1.6 m at the withers, armature `Horse_Rig`, bones named `b_<joint>`: hip, belly, chest, withers, neck1, neck2, head, muzzle, nose, tail1-4, fthigh/fknee/ffet/fhoof{L,R}, hthigh/hstifle/hhock/hfet/hhoof{L,R}.
- Quality note: chariot is good; the horse is a stylised first pass (head too heavy) and Arjuna/Krishna faces are still generic. Both need another art pass.
- Supporting cast (Ila, Nakula, Bhima, Yudhishthira, Bhishma, Drona, Dhruva, Mitra, Vasu, Kalinga captain, soldiers) not built yet. Plan: a `cast.py` using build_human with different macros/tints and simple loft/shell clothing, exported small (512 px textures).
- Cast templates built: `Tools/blender/cast.py -- $PWD/ArtSource/Cast` writes man/soldier/elder/youth `.glb` (about 1.4 MB each, same 53-bone rig, 512 px textures). Runtime-tintable material names: Cast_Lower, Cast_Upper, Cast_Wrap, Cast_Metal (all authored near-white). Soldier and Elder wear a cuirass (+ helm prop on `head`); Man and Youth wear a shoulder cloth. Elder and Youth have ankle-length lower cloth.

## Browser interim build: how it is put together (verified working end to end)
- Run: `cd Web && npm install && bridge/build.sh` (needs emsdk env) `&& npx vite build && npx vite preview --host 0.0.0.0 --port 5173`. Dev: `npx vite --host 0.0.0.0 --port 5173`.
- `Web/src`: `core.js` (WASM authority wrapper), `input.js`, `audio.js` (all sound synthesised), `ui.js`, `actors.js` (Rig = procedural bone posing, Human, Horse, Chariot, standard), `world.js` (terrain, sky presets, camp, ranks, places `P`), `game.js` (player, camera, dialogue, recognition, request card, exchange runner), `day01.js` (one async function per beat), `main.js` (boot, runner, menus, settings).
- Content is embedded in the WASM (`--embed-file`), so there is no `.data` file to serve. Saves: C++ SaveStore on IDBFS `/saves`.
- Input gotcha: scripts resume after the frame callback, so pressed keys are held in a per-frame set swapped in `Input.poll()`; synthetic input must go to `input.pending`.
- Export gotcha: MPFB hair/eyes/brows are children of the body, not the rig; `export_glb` uses `children_recursive`.
- Route smoke test: `node Web/tests/autoplay.mjs <outDir> "<choice indexes>" 3 "" [miss]` drives the running build through Day 1 via Chrome CDP (port 29229) with synthetic input and screenshots each beat. Needs playwright-core (installed in `~/tools/pw`). Three routes verified reaching D02 with 0 console errors: grove+entrust, channel+no promise, and all encounter inputs missed.
- Dev hook: `__kuru.jump([...completion ids])` starts at any beat. 60 fps on the T4 (about 1.5 M triangles in the field).

## Interface type and style (browser build)
The interface is drawn as a palm-leaf pothi: leaf-coloured folios with ruled sindoor margins, lamp-black ink, gold leaf, Devanagari names beside the Latin and Devanagari numerals on choices. All of it is CSS in `Web/src/style.css`; no image assets.
Bundled fonts (SIL Open Font License 1.1, shipped in the build, no network at run time): Eczar (Rosetta Type Foundry), Rozha One (Indian Type Foundry), Tiro Devanagari Sanskrit (Tiro Typeworks), installed from the `@fontsource/*` npm packages.
- Faces: each principal's face is data in `Tools/blender/faces.py` (MPFB proportions, complexion, lips, brows, kohl, moustache, tilak) and is used by `arjuna2.py` / `krishna2.py`. `Tools/blender/face_lab.sh ARJUNA|KRISHNA` renders one bare head from three angles in about a minute for iterating. Skin is graded at 2x the source resolution; eyes are regraded by `H.eye_grade`. The four cast templates (`cast.py`) take their faces from `faces.CAST`; named people who share a template still share a face.
- Walk bob in `Web/src/actors.js` is an offset (`_bob`), not accumulated; accumulated bob lifted walkers off the ground at low frame times.
