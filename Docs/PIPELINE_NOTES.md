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
