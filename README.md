<div align="center">

# कुरुक्षेत्र
# Kurukshetra · The Eighteen Days

**A single-player, offline telling of the Mahabharata war, from the first conch to the last pyre.**

*You stand in Arjuna's chariot. Krishna holds the reins. Across the field stands everyone who raised you.*

![Arjuna and Krishna](Docs/media/heroes.jpg)

`UE 5.4 LINUX DEVELOPMENT BUILD · INTERIM BROWSER VERSION`

</div>

---

## Where it stands

The Linux development build stages all 21 chapters. It is not a release build. Day 1 still shows Arjuna’s reaction in place of a depiction of the cosmic form, pending portrayal review. The browser notes below describe the earlier prototype, not the current Unreal staging.

| | State |
|---|---|
| **Day 1, "Between Two Armies"** | Playable start to finish in the browser, with two routes through the broken line and the evening roll |
| **Day 2, "The Standard in the Dust"** | Playable start to finish in the browser: the morning with Ila, finding the left company by a mended standard, the Kalinga press, the fallen standard, the second evening roll. First pass: no elephants are modelled and Bhima's fight is told, not shown |
| **Day 3, "When the Driver Steps Down"** | Playable start to finish in the browser (first pass): the call that goes unanswered, Krishna on foot with the discus, the run across the field, the pledge choice, the walk back to the car, the third evening roll. Staging is rough: the restraint is a procedural pose, not authored animation |
| **Day 4, "Another Sky"** | Playable start to finish in the browser (first pass), as Bhima: the morning meal with Ghatotkacha, the elephants at the eastern rise, the sky that changes when he comes (scale and distance shift; the drum and the lamp stay true), the farewell choice, and Arjuna's evening roll. Ghatotkacha is a re-dressed Bhima body, not his own sculpt |
| **Day 5, "The Empty Bench"** | Playable start to finish in the browser (first pass), as Satyaki: the morning bench with his ten sons, three calls at once on the field (the order you answer them in is recorded), Bhurishravas and the fallen sons, Bhima taking Satyaki up, and the choice of who is told first at dusk |
| **Day 6, "Where Bhima Went"** | Playable start to finish in the browser (first pass), as Dhrishtadyumna: Bhima's empty car and his driver Visoka, three traces followed into the Kaurava lines with Visoka kept beside you (he stops if you outpace him), Bhima found alive, the choice of whose account of the order is written, and the evening roll. Dhrishtadyumna and Visoka are re-dressed cast models, not their own sculpts |
| **Day 7, "A Teacher's Habit"** | Playable start to finish in the browser (first pass), as Arjuna and then Girika: Drona's count learned at the practice butts with Shankha, the same count met on the field with one beat changed, Shankha's fall, and the arrows left in the straw at dusk. Both answers to the changed beat are recorded in the shared core |
| **Day 8, "A Son of Two Worlds"** | Playable start to finish in the browser (first pass), as Iravan and then Manika: the reed margin at dawn, Alambusha's false ground whose dry edge keeps moving, the choice between sending Ulupi's word by a rider or leaving a cut reed, Iravan's fall, and the evening after |
| **Day 9, "The Vow Strains"** | Playable start to finish in the browser (first pass), as Arjuna: Krishna leaves the car with the whip and is held at the tenth step, the unlit walk to Bhishma's lamp in which the brothers keep abreast and nobody leads, the choice of who asks, and Bhishma's answer |
| **Unreal Engine 5** | Days 1–18, the night of Day 14 and two aftermath chapters. Autosaves, three manual places, chapter replay, key bindings, sound captions and a steady camera option. |
| **Voices** | Synthetic English drafts, not actor performances |
| **Movement** | Procedural, not authored or captured |
| **Languages** | English primary. Hindi text is a machine draft awaiting fluent human review. Some prompts remain English. |

## Build and play on Linux

Fetch Git LFS assets and install Unreal Engine 5.4.4 for Linux separately. With the checked-in imports, Blender and the editor import scripts are not required to play.

```bash
git lfs pull
export UE_ROOT="$HOME/tools/UE_5.4"  # change to your installation
Tools/unreal/pack.sh
Saved/StagedBuilds/Linux/Kurukshetra.sh
```

With GNU binutils installed, packaging strips debug information from staged Vulkan layers only. The game symbols and Unreal installation are unchanged. Set `KURU_KEEP_LAYER_DEBUG=1` to keep the layer debug information in the package too.

Use WASD and mouse look, Shift to hurry, E to act and Esc to pause. On the chariot, keep a standard in view until the line beneath it fills. A/D cycle and Tab opens a list. After recognizing Bhishma and Drona, press E to leave or keep looking. In the first day's memory sequence, walk up to Bhishma. Remap keyboard and mouse buttons in **Keys**.

On Day 5, press Tab or RB to locate a call. Press again to cycle through the unanswered calls and hide the marker. You answer whichever call you reach first.

Controller defaults (Xbox labels): left stick moves, right stick looks, D-pad moves or navigates, RB switches view or opens the list. A confirms, B hurries or steps aside, X braces, RT performs the timed action and Start pauses.

In **Keys** on the title or pause screen, each action shows its keyboard / controller binding. Select an action, then press a key, mouse button or controller button. A button already assigned swaps places with the old one on that device only. Esc or Start cancels. Stick axes and Start are fixed. Reset restores both layouts.

## What Day 1 is

The camp at dawn and a promise about a bell. The practice yard. The chariot ride out between the armies, where Arjuna names the men he is about to fight, and the bow slips. Krishna's answer. Then the conches, a line that breaks, a choice about who gets carried out, and the roll call at dusk, where what you did is read back to you by name.

Nothing is scored. What you promise is remembered, and by whom.

<div align="center">

![Camp at dawn](Docs/media/camp.jpg)
![On the field](Docs/media/field.jpg)
![Choices](Docs/media/choices.jpg)

</div>

## The look

**Characters** are built in Blender from scripts in `Tools/blender`, so every face, hair strand and armour scale can be regenerated and edited. Faces are original designs, described in `Tools/blender/faces.py`: no scans, no actor likenesses.

**The interface** is drawn as a palm-leaf *pothi*: leaf-coloured folios, lamp-black ink, sindoor margins and gold leaf, with Devanagari names and numerals. It is set in Eczar, Rozha One and Tiro Devanagari Sanskrit, bundled with the build.

**The standard** on Arjuna's chariot is a swallow-tailed cloth pennant carrying the *kapi-dhvaja*.

<div align="center">

![Title](Docs/media/title.jpg)

</div>

## Play it

Needs Node 20+, and Emscripten 3.1.74 on `PATH` to compile the story core. Assets are stored with Git LFS.

```bash
git lfs install
git clone https://github.com/vaishakh3/kurukshetra.git
cd kurukshetra/Web
npm install
bridge/build.sh          # story core (C++) -> WebAssembly
npm run build
npm run preview          # http://localhost:5173
```

After the build nothing is fetched from the network: no accounts, no telemetry, fonts and assets are local. A GPU-backed browser is needed; on an NVIDIA T4 most of Day 1 runs at 50–60 fps.

### Controls

| Action | Keyboard / mouse | 
|---|---|
| Move | `W` `A` `S` `D` |
| Look | Mouse |
| Speak, act, advance | `E` |
| Call Krishna | `Q` |
| Brace | `Space` |
| Step aside | `Shift` |
| Stillness | `F` |
| Hint | `H` |
| Skip scene | `K` |
| Pause, saves, settings | `Esc` |

A controller works too, and every binding can be changed in the pause menu.

### Accessibility

Text size, reading time, high-contrast interface, subtitle backgrounds, reduced camera motion, stronger navigation markers, look sensitivity and full rebinding are in the pause menu.

## How it is built

```
Source/KurukshetraCore   C++17 story core: chapters, beats, facts, promises, recognition, saves
Content/Kurukshetra      Chapter graphs, dialogue, knowledge, source ledger (JSON)
Tools/content            Scripts that write the chapter data
Tools/blender            Scripts that build characters, horses and the chariot in Blender 4.5
ArtSource                Editable .blend sources, textures and reference
Web                      Interim browser game: three.js + the same story core as WebAssembly
Docs                     Brief, decisions, pipeline notes, status
```

The browser runs the story library as WebAssembly; Unreal links the same C++ rules.

### Tests

```bash
# story core: unit tests and an audit that walks every route to the credits
cmake -S Source/KurukshetraCore -B build/core && cmake --build build/core
build/core/kuru_tests && build/core/kuru_audit Content/Kurukshetra

# offline: check Hindi keys, source hashes and placeholders, not translation quality
python3 Tools/content/translate_hi.py --verify

# packaged Linux: isolated profiles, no rendering or human input
python3 Tools/unreal/check_routes.py  # optional: --jobs 3 for concurrent isolated profiles
python3 Tools/unreal/check_routes.py --timeout 900 campaign  # title through ending, then replay with a different answer and compare saves
python3 Tools/unreal/check_routes.py --render hall wait  # GPU check for the moving lamp in both endings
python3 Tools/unreal/check_routes.py --render --timeout 600 speech  # real-time Day 3, requires an audio device

# browser: drives Days 1 to 9 through to the Day 10 morning card (expects a Chrome with remote debugging)
node Web/tests/autoplay.mjs out "0,0,0,0,0"
```

### Rebuilding the art

```bash
blender -b --python Tools/blender/arjuna2.py  -- $PWD/ArtSource/Characters
blender -b --python Tools/blender/krishna2.py -- $PWD/ArtSource/Characters
blender -b --python Tools/blender/chariot2.py -- $PWD/ArtSource/Vehicles
Tools/blender/face_lab.sh ARJUNA      # one head, three views, for working on a face
```

These need the MPFB extension for Blender and its CC0 skin and hair packs.

After reimporting cast meshes, run `Tools/unreal/import.sh dress_skin.py` and then `Tools/unreal/import.sh dress_skin.py verify` in a fresh editor process. This preserves the individual colour, roughness and normal maps while replacing glTF's generic opaque shading with UE's preintegrated skin lighting. The Day 2 and 3 dialogue gestures are additive keyframes, not motion capture.

Day 1's cart rescue uses two native Unreal animation sequences, not captured motion. After changing Arjuna's or the water carrier's skeleton, run `Tools/unreal/import.sh rescue_motion.py` to bake the paired performances again. The key poses and contact targets are in centimetres at 30 fps.

The Interchange import strips facial shapes. After rebuilding the editor and reimporting cast meshes, run `Tools/unreal/import.sh restore_faces.py` to restore the eyelids and jaw from the original GLBs, plus lip and brow shapes for Arjuna and Krishna. The script also splits their unskinned teeth into upper and lower arches, keeping the source intact. Append character names to rebuild only those meshes. Run `Tools/unreal/import.sh restore_faces.py verify` in a fresh editor process before cooking.

Krishna’s collar thread and flower string are fitted to the original bind pose and follow the chest, not the head. Rebuild them with `blender -b -P Tools/blender/mala.py`, `Tools/unreal/import.sh import_assets.py krishna/Adornment` and `Tools/unreal/import.sh dress_mala.py`. Run `Tools/unreal/import.sh dress_mala.py verify` to check the saved materials and scale.

After reimporting Krishna, run `python3 Tools/unreal/pitambara.py` (NumPy, SciPy, Pillow), then `Tools/unreal/import.sh dress_pitambara.py` to restore the woven borders and fold normals on his existing cloth material. The pattern shares the UVs of the shoulder drape, waistband and dhoti.

The tied reins on Day 3 are a separate prop for the stationary chariot. Rebuild with `blender -b -P Tools/blender/tied_reins.py`, `Tools/unreal/import.sh import_assets.py tied_reins` and `Tools/unreal/import.sh dress_reins.py`. Both dressing scripts accept `verify` to check the saved assets without modifying them.

For Ila’s bell and Vasu’s doubled rein, run `blender -b -P Tools/blender/ila.py`, `Tools/unreal/import.sh import_assets.py ila_bell double_turn thread_turn` and `Tools/unreal/import.sh check_ila.py`. After packaging, `python3 Tools/unreal/check_routes.py turn` follows the hand clue through the channel and back to Ila at dusk.

After importing `world_d01`, rebuild the editor and run `Tools/unreal/import.sh dress_bell_line.py` to separate the brass fittings from the old cones. The camp line instances the same bell as Ila holds. Rebuild the three shoulder cloths with `python3 Tools/unreal/drapes.py` and `Tools/unreal/import.sh dress_drapes.py`. Both dressing scripts accept `verify`; the original world mesh and shared Youth material remain unchanged.

Ila, Sudha and Roha use the Youth rig with separate face shapes. After a Youth reimport, restore the shared skin and hair materials, then run `Tools/unreal/import.sh restore_faces.py youth` to rebuild the contours, jaw, eyelids and gathered hair. The paint coordinates and sculpt strokes depend on the original Youth UVs and bind pose.

To rebuild Sudha’s coil and Roha’s folded cloth, run `blender -b -P Tools/blender/headwear.py` then `Tools/unreal/import.sh import_assets.py Headwear`. Keep these meshes outside the Youth folder: the game attaches only the selected piece to the head. Run `python3 Tools/unreal/portraits.py`, `Tools/unreal/import.sh dress_portraits.py` and `Tools/unreal/import.sh dress_portraits.py verify` to paint and check the portraits and set the headwear materials.

The game samples `Content/Kurukshetra/Speech.txt` using the voice playback position. Jaw opening depends on both sound and mouth shape; Arjuna and Krishna also round, spread and press their lips, and their lower teeth and tongue pivot with the jaw. Selected lines have keyed brow, eye and lip-corner changes in `KuruMotion.cpp`. Without timing data the jaw follows amplitude alone. These are estimated cues for the English draft, not facial capture. Hindi changes the text, not the recording.

After changing a voice or its script, run `python3 Tools/content/align_voice.py` with PocketSphinx 5.0.4, SoundFile 0.13.1, NumPy and SciPy installed. The tool aligns English words to each recording, falling back to audio-only phone recognition if alignment fails. Use `--force` after changing the pronunciation list or cue groups. `--verify` checks cue coverage and source hashes with only the Python standard library. Run `Tools/unreal/import.sh import_voice.py verify` to check each imported sound against its track duration. No speech tools are required to play.

Rebuild the field, carts, banks and sky with Blender 4.5 and the Unreal 5.4 editor, then repackage. The earth and cloud bakes use NumPy, SciPy and Pillow. These generators do not need MPFB.

```bash
for asset in Reeds Stubble Groves Carts; do
    blender -b --python "Tools/blender/${asset,,}.py"
    Tools/unreal/import.sh import_assets.py "$asset"
    Tools/unreal/import.sh "dress_${asset,,}.py"
done
python3 Tools/unreal/earth_detail.py
Tools/unreal/import.sh dress_world.py world_d01
Tools/unreal/import.sh make_water.py
Tools/unreal/import.sh make_dust.py
python3 Tools/unreal/cloud_sheet.py
Tools/unreal/import.sh make_clouds.py
Tools/unreal/pack.sh
```

## Sources and originality

The story follows the Mahabharata's account of the war. Lines that paraphrase the text carry their reference in the game (for example *Bhagavad Gita 18.73*), and `Content/Kurukshetra/Ledger/sources.json` records what is fixed by the text, what is adapted, and what is invented for the game, such as Ila, Dhruva, Mitra and Vasu. Most references in the ledger are still marked unverified: they have not yet been checked line by line against a critical edition.

All models, textures and interface art are made for this project or generated from CC0 base data. Fonts are under the SIL Open Font License 1.1. No assets from other games, films or series are used.

## Roadmap

1. Movement and performance: authored motion, recorded voices
2. Distinct supporting cast, environment detail and composition
3. First-time player trials and hardware testing
4. Hindi editorial review

<div align="center">

॥ यतो धर्मस्ततो जयः ॥

</div>
