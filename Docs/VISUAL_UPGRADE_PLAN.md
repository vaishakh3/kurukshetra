# Visual upgrade plan (owner feedback, 4 Dec: "graphics very bad, characters look like toy dolls, no originality; make it 1000x better; evaluate Blender first, else go three.js-native; permission given, do not wait")

Reference target: `ArtSource/Reference/Art/Characters/{Arjuna,Krishna,Day-01-Chariot}.png` (photoreal concept: wavy tied-back dark hair, stubble, aged dark-bronze leaf-scale cuirass over dark blue quilt with gold trim, leather baldric with buckle, deep red fringed sash, cream dhoti with deep folds and rust border, engraved bracers; Krishna blue-grey skin, curly shoulder-length hair, gold diadem + peacock feather, saffron pitambara with brocade border; carved bronze-and-wood chariot with lotus reliefs; hazy warm battlefield).

## Why the first pass reads as dolls (diagnosis from our own renders)
1. Skin: the 2K photographic MakeHuman diffuse was flattened by luminance-normalised tinting; no pores/normal map, no subsurface, uniform specular.
2. Hair is a solid helmet mesh; no strands, no stubble, thin brows; eyes have no wet highlight or lid shadow.
3. Costume is clean procedural shells: no real scales, no folds, no wear, no fringe.
4. A-pose procedural motion; flat lighting; no image-based light, AO, bloom, grading; empty flat ground; skin-modifier horse.

## Decision being evaluated
Blender is the authoring/baking tool; three.js is only the interim renderer. "Blender vs three.js" is therefore decided per feature: author in Blender, then check how much survives in the browser renderer.
Evaluation step: build Arjuna v2 bust in Blender (Cycles), compare to reference; then export and render the same asset in three.js with an upgraded pipeline; compare all three side by side and report honestly.

## Work list (in order)
A. `Tools/blender/hero_lib.py` + `arjuna2.py`:
   - skin: keep photographic detail (colour-grade in linear, do not flatten), stubble/brow/lip masks rasterised into UV space from vertex positions, pore normal map from high-pass of diffuse, roughness map, Cycles SSS.
   - hair: procedurally generated strands (flow over the skull to a bun; loose wavy locks at temples and nape). Cycles: curves + hair BSDF. Realtime: hair cards (ribbons) with a multi-strand alpha texture + dark scalp cap.
   - cuirass: real leaf-scale geometry placed row by row on the torso by raycast (BVH), each scale rigidly weighted to its nearest body vertex; aged bronze with rim wear; dark blue quilt shell underneath with gold trim; leather baldric + buckle.
   - cloth: deep pleats for the dhoti (try Blender cloth sim pinned at the waist; fall back to sculpted pleat displacement), fringed sash, woven normal maps.
   - eyes: cornea/wet highlight, lid shadow.
B. Same for Krishna (`krishna2.py`): curly hair locks, diadem, feather with real barbs (alpha card), brocade border.
C. three.js renderer: PMREM environment from the sky, MeshPhysicalMaterial skin with wrap/subsurface term, anisotropic hair shader for cards, GTAO + bloom + grade + vignette + grain (postprocessing), cinematic depth of field in dialogue shots, PBR ground with tiling albedo/normal, grass cards, lit dust.
D. Motion: MPFB can build a `cmu_mb` rig that matches CMU mocap BVH (free licence; record in ledger) — use real walk/idle/run clips instead of procedural legs.
E. Horse: rebuild with ring lofts (barrel, neck, head, jointed legs), hair-card mane and tail.
F. Supporting cast and ranks reuse A–C.

## Facts needed to resume
- MPFB data: `~/.config/blender/4.5/extensions/.user/user_default/mpfb/data/` (skins 2048² diffuse only, 12 eyebrow sets, 4 eyelash sets, hair meshes are low-poly helmets, eyes high-poly + materials).
- Existing library `Tools/blender/kuru_human.py` (build_human, shell, loft, prop, strip_helpers, export_glb with children_recursive, setup_render, shoot).
- Web build: see PIPELINE_NOTES "Browser interim build". Preview server: `cd Web && npx vite preview --host 0.0.0.0 --port 5173` (must be restarted after VM sleep; then call browser_preview again).

## Progress log
- 4 Dec: `Tools/blender/hero_lib.py` + `Tools/blender/arjuna2.py` exist and run (about 2 min incl. two 160-sample Cycles renders): `blender -b --python Tools/blender/arjuna2.py -- $PWD/ArtSource/Characters` -> `ArtSource/Characters/Arjuna2.blend`, `textures2/Arjuna_{Skin_D,Skin_N,Skin_R,Hair}.png`, `renders/arjuna2_{head,side}.png`.
  Verified result (viewed): face now reads as a real person, hair as real combed hair with a knot, stubble present, subsurface skin. Evaluation answer so far: **Blender can carry the characters**; the doll look came from our first-pass materials/hair, not from the tool.
  hero_lib API: `Head(base, rig)` landmarks (`c`, `rx/ry/rz`, `nose_z`, `chin_z`, `polar(p)`, `scalp(p, front, side, back)`), `grade_skin(base, hd, src_png, tex_dir, name, target=linear rgb, stubble=)` -> (diffuse, normal, roughness) images, `skin_material(base, d, n, r)`, `hair_texture(path, name, col=)`, `hair_material(name, img)`, `HairBuilder(base, hd)` with `.roots(count, field)`, `.swept(root, nrm, goal)`, `.falling(root, nrm, length, curl=, out=, back=)`, `.coil(centre, radius, count)`, `.cards(name, material, width=, rig=)`.
  Valid MPFB target names live under `~/.config/blender/4.5/extensions/user_default/mpfb/data/targets/<group>/` (an unknown name raises "Must specify a valid path").
  Still to tune on the head: finer stubble dots, less grey hair sheen, slightly wavy locks, thicker brows (try eyebrow sets 006-012), eye wetness.
- Next: leaf-scale cuirass geometry, quilt + trim, baldric, sash with fringe, dhoti folds, bracers, sandals in `arjuna2.py`; full-body render vs `Arjuna.png`; then export GLB (hair cards alpha-tested) and upgrade the three.js renderer (task C), then Krishna.
- 4 Dec (later): `arjuna2.py` now builds the full figure: leaf-scale cuirass as real geometry (`H.scale_armour`, about 1,200 scales), tarnished-bronze scale texture (`H.scale_texture`), worn leather/bronze/wood/quilt (`H.worn`), woven cloth with normal maps, skull-hugging circlet (`H.skull_band`), `H.ensure_uvs()` for shells. It reuses the first-pass garment code by exec-ing the middle of `arjuna.py` (from `B = {b.name` to `vf = vest_field`, minus the old cuirass shell, hair trim, bun and brow band); note that code rebinds `hb`, so the HairBuilder is kept as `hairb`.
  Renders: `ArtSource/Characters/renders/arjuna2_{head,bust,front}.png`; comparison sheet saved at `Docs/arjuna2_evaluation.jpg` (viewed: reads as the reference design; a clear class above v1). Look-dev render uses AgX "Medium High Contrast", exposure -0.55 (default AgX washed the cloth out).
  **Evaluation verdict: stay with Blender for character authoring.** Not yet done on Arjuna: deep dhoti folds, sash fringe and knot, baldric buckle, engraved bracers, wavy locks, thicker brows, natural standing pose.
- Immediate next steps: (1) add `K.export_glb(Web/public/assets/arjuna.glb, rig)` to arjuna2.py (hair cards + scales export; check size; the web loader converts BLEND materials to alpha-test), remove the old bow attach assumptions if the mesh names changed; (2) three.js renderer upgrade (task C in this file); (3) `krishna2.py` using the same library (curly locks via `falling(curl=0.012, freq=60)`, blue-grey `target`, no stubble); (4) rebuild cast templates with graded skin + hair cards; (5) restart the preview server and re-run `Web/tests/autoplay.mjs`; (6) send the owner the side-by-side (reference / v1 / v2 Blender / v2 in browser).
