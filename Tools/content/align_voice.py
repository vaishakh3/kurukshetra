"""Bake 50 Hz mouth cues from the English scripts and audio. No runtime recognizer."""
import argparse
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
CONTENT = ROOT / "Content/Kurukshetra"
VOICE = ROOT / "Web/public/voice/en"
OUTPUT = CONTENT / "Speech.txt"
SCRIPT = json.loads((CONTENT / "Localization/en.json").read_text())

# Approximate the English draft performances for words missing from CMUdict.
EXTRA = """
arjuna AA R JH UW N AH
bhima B IY M AH
drona D R OW N AH
karna K AA R N AH
vasu V AA S UW
ashvatthama AH SH V AH T AA M AH
bhishma B IH SH M AH
satyaki S AH T Y AA K IY
bhurishravas B UW R IH SH R AH V AH S
jayadratha JH AY AH D R AH TH AH
duryodhana D UH R Y OW D AH N AH
dhrishtadyumna D R IH SH T AH D Y UW M N AH
matsya M AH T S Y AH
kanu K AA N UW
dhruva D R UW V AH
shalya SH AA L Y AH
visoka V IH SH OW K AH
tura T UW R AH
yudhishthira Y UW D IH SH T IH R AH
shikhandi SH IH K AH N D IY
vetra V EY T R AH
sanjaya S AH N JH AY AH
virata V IH R AA T AH
kalingas K AH L IH NG G AH Z
roha R OW HH AH
kripa K R IH P AH
waistcloth W EY S T K L AO TH
subala S UW B AH L AH
nakula N AH K UW L AH
duhshasana D UH SH AA S AH N AH
girika G IH R IH K AH
drupada D R UW P AH D AH
pandu P AA N D UW
uttara UH T AH R AH
spearmen S P IH R M EH N
sumitra S UW M IH T R AH
alambusha AH L AH M B UW SH AH
pandava P AA N D AH V AH
shveta SH V EY T AH
malava M AA L AH V AH
kunti K UH N T IY
shankha SH AH NG K AH
ulupi UW L UW P IY
kritavarma K R IH T AH V AA R M AH
radha R AA D AH
sahadeva S AH HH AH D EY V AH
draupadi D R AW P AH D IY
vrishni V R IH SH N IY
susharma S UW SH AA R M AH
quivers K W IH V ER Z
madri M AA D R IY
jackals JH AE K AH L Z
bhagadatta B AH G AH D AH T AH
pragjyotisha P R AA G JH Y OW T IH SH AH
supratika S UW P R AH T IY K AH
partha P AA R TH AH
kurus K UH R UW Z
bowstring B OW S T R IH NG
shakuni SH AH K UW N IY
torchlight T AO R CH L AY T
kesava K EY SH AH V AH
naga N AA G AH
vikarna V IH K AA R N AH
chitrasena CH IH T R AH S EY N AH
durmukha D UH R M UH K AH
jalasandha JH AH L AH S AH N D AH
abhimanyu AH B IH M AH N Y UW
iravan IH R AH V AH N
ghatotkacha G AH T OW T K AH CH AH
indrasena IH N D R AH S EY N AH
ganga G AH NG G AH
satyajit S AH T Y AH JH IH T
manika M AH N IH K AH
gandhari G AA N D AA R IY
indra IH N D R AH
"""
GROUPS = {
    "-": "SIL +SPN+ +NSN+", "M": "M B P", "F": "F V", "O": "OW AO AW OY",
    "U": "UW UH W", "A": "AA AE AY AH", "E": "EH EY IH IY Y",
    "S": "S Z SH ZH CH JH", "R": "R ER", "T": "D G K L N NG T TH DH HH",
}
CUE = {p: c for c, phones in GROUPS.items() for p in phones.split()}


def words_for(key):
    return re.findall(r"[a-z]+(?:'[a-z]+)?", SCRIPT[key].lower().replace("’", "'"))


def align(path):
    import pocketsphinx
    import soundfile
    from scipy.signal import resample_poly

    decoder = pocketsphinx.Decoder(lm=None, loglevel="FATAL")
    extra = dict(line.split(" ", 1) for line in EXTRA.strip().splitlines())
    words = words_for(path.stem)
    if not words:
        return "-" * round(soundfile.info(path).duration * 50)
    for word in sorted(set(words)):
        if decoder.lookup_word(word):
            continue
        base = word.removesuffix("'s")
        if word == "matsyas":
            base = "matsya"
        phones = extra.get(base) or decoder.lookup_word(base)
        if not phones:
            raise ValueError(f"{path.stem}: missing pronunciation for {word}")
        decoder.add_word(word, phones + (" Z" if word != base else ""))

    samples, rate = soundfile.read(path, always_2d=True)
    mono = resample_poly(samples.mean(axis=1), 16000, rate)
    pcm = (mono.clip(-1, 1) * 32767).astype("<i2").tobytes()

    def decode():
        decoder.start_utt()
        decoder.process_raw(pcm, full_utt=True)
        decoder.end_utt()

    track = ["-"] * round(len(mono) / 160)
    decoder.set_align_text(" ".join(words))
    try:
        decode()
        decoder.set_alignment()
        decode()
        for phone in decoder.get_alignment().phones():
            track[phone.start:phone.start+phone.duration] = [CUE[phone.name]] * phone.duration
    except RuntimeError:
        # Some takes deviate from the script. Recognize phones without forcing words.
        print(f"{path.stem}: using audio-only timing", flush=True)
        model = Path(pocketsphinx.get_model_path()) / "en-us/en-us-phone.lm.bin"
        decoder = pocketsphinx.Decoder(allphone=str(model), loglevel="ERROR")
        decode()
        for seg in decoder.seg():
            track[seg.start_frame:seg.end_frame+1] = [CUE[seg.word]] * (seg.end_frame+1-seg.start_frame)
    return "".join(track[::2])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--verify", action="store_true")
    mode.add_argument("--force", action="store_true")
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args()
    tracks = {}
    if OUTPUT.is_file() and not args.force:
        for line in OUTPUT.read_text().splitlines():
            key, digest, cues = line.split()
            if key in tracks:
                raise ValueError(f"{key}: duplicate mouth track")
            tracks[key] = digest, cues
    files = sorted(VOICE.glob("*.mp3"))
    expected = {line["key"] for chapter in (CONTENT / "Dialogue").glob("*.json")
                for line in json.loads(chapter.read_text())["lines"]}
    if expected != {p.stem for p in files}:
        raise SystemExit("Dialogue and English recording keys differ")
    hashes = {p.stem: hashlib.sha256(p.read_bytes() + SCRIPT[p.stem].encode()).hexdigest()[:16] for p in files}
    stale = [p for p in files if tracks.get(p.stem, ("",))[0] != hashes[p.stem]]
    if not files or (args.verify and (stale or tracks.keys() != hashes.keys())):
        raise SystemExit(f"Missing or outdated speech tracks: {len(stale)} changed, {len(tracks.keys()-hashes.keys())} obsolete")
    if stale:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(args.jobs) as pool:
            for path, cues in zip(stale, pool.map(align, stale), strict=True):
                tracks[path.stem] = hashes[path.stem], cues
    for key in hashes:
        cues = tracks[key][1]
        if bool(cues.strip("-")) != bool(words_for(key)) or set(cues) - GROUPS.keys():
            raise ValueError(f"{key}: invalid mouth cues")
    if not args.verify:
        OUTPUT.write_text("".join(f"{k} {h} {tracks[k][1]}\n" for k, h in hashes.items()))
    print(f"{len(files)} speech tracks checked, {len(stale)} rebuilt")


if __name__ == "__main__":
    main()
