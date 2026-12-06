<div align="center">

# कुरुक्षेत्र
# Kurukshetra · The Eighteen Days

**A single-player, offline telling of the Mahabharata war, from the first conch to the last pyre.**

*You stand in Arjuna's chariot. Krishna holds the reins. Across the field stands everyone who raised you.*

![Arjuna and Krishna](Docs/media/heroes.jpg)

`INTERIM BROWSER BUILD · NOT THE UNREAL BUILD`

</div>

---

## Where it stands

This repository is a work in progress, and this page says plainly what exists.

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
| **Days 10–18, the night of Day 14, the aftermath** | Chapter outlines only |
| **Unreal Engine 5 build** (the intended shipping game) | Not started; needs engine access |
| **Voices** | None recorded; sound is synthesised |
| **Movement** | Procedural, not authored or captured |
| **Languages** | English text; Devanagari names in the interface. No Hindi script yet |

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

The story rules live in one C++ library with no engine in it. The browser build runs that library as WebAssembly; the Unreal build is meant to link the same code, so a save or a promise behaves the same in both.

### Tests

```bash
# story core: unit tests and an audit that walks every route to the credits
cmake -S Source/KurukshetraCore -B build/core && cmake --build build/core
build/core/kuru_tests && build/core/kuru_audit Content/Kurukshetra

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

## Sources and originality

The story follows the Mahabharata's account of the war. Lines that paraphrase the text carry their reference in the game (for example *Bhagavad Gita 18.73*), and `Content/Kurukshetra/Ledger/sources.json` records what is fixed by the text, what is adapted, and what is invented for the game, such as Ila, Dhruva, Mitra and Vasu. Most references in the ledger are still marked unverified: they have not yet been checked line by line against a critical edition.

All models, textures and interface art are made for this project or generated from CC0 base data. Fonts are under the SIL Open Font License 1.1. No assets from other games, films or series are used.

## Roadmap

1. Movement and performance: authored motion, recorded voices
2. Day 3 to 7 visual pass, then Day 8 onward, one playable day at a time
3. The Unreal Engine 5 build, linking the same story core
4. Hindi text

<div align="center">

॥ यतो धर्मस्ततो जयः ॥

</div>
