#!/usr/bin/env python3
"""Draft spoken lines for one chapter: Dialogue/<chapter>.json -> Web/public/voice/en/<key>.mp3.
Synthetic placeholder voices (OpenAI text-to-speech), to time scenes until actors record the parts. Not final performances.
Needs OPENAI_API_KEY. Re-running only makes lines that are missing or whose text changed.  usage: voice_draft.py D01"""
import json, os, sys, hashlib, urllib.request, concurrent.futures as cf
ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
CH = sys.argv[1] if len(sys.argv) > 1 else "D01"
OUT = os.path.join(ROOT, "Web", "public", "voice", "en")
BASE = "Calm, grave, unhurried delivery for a serious historical drama. Neutral, lightly Indian-English pronunciation of Sanskrit names. No theatrical exaggeration. "
VOICES = {
    "krishna": ("ballad", "A young man, warm, serene and gently amused; quiet certainty, never loud."),
    "arjuna": ("ash", "A warrior in his prime, controlled, troubled under the surface."),
    "ila": ("sage", "A young woman, a camp record-keeper: practical, dry, tired."),
    "bhishma": ("onyx", "A very old commander: deep, slow, weighty."),
    "bhima": ("onyx", "A huge, blunt man: heavy and direct."),
    "yudhishthira": ("echo", "A careful, soft-spoken king."),
    "nakula": ("verse", "A younger brother, quick and light."),
    "mitra": ("fable", "A common soldier, plain speech."),
    "vasu": ("verse", "A boy of sixteen, eager."),
    "dhruva": ("echo", "A veteran soldier, flat and worn."),
    "arjuna_child": ("coral", "A boy of about ten, earnest."),
    "karna": ("ash", "A proud, generous warrior with an old wound in him; steady, a little bitter."),
    "ghatotkacha": ("onyx", "A giant young man, rough-voiced, fond of his father."),
    "abhimanyu": ("verse", "A youth of sixteen, bright and fearless."),
    "dhritarashtra": ("fable", "A blind old king, hollow with grief."),
    "satyaki": ("echo", "A loyal fighter, terse."),
    "dhrishtadyumna": ("ash", "A commander giving orders, brisk."),
    "iravan": ("verse", "A young stranger from the river people, shy and formal."),
    "manika": ("shimmer", "An older woman attendant, low and steady."),
    "kunti": ("shimmer", "An old mother, quiet, carrying a long-kept secret."),
    "duryodhana": ("onyx", "A defiant king, proud even when beaten."),
    "drona": ("fable", "An old teacher, exact and dry."),
    "sanjaya": ("echo", "A narrator-witness, even and sorrowful."),
    "shikhandi": ("coral", "A resolute warrior, level and cold."),
    "sahadeva": ("verse", "A younger brother, thoughtful."),
    "shalya": ("fable", "An older king, sardonic."),
    "kalinga_captain": ("ash", "An enemy captain, hard and clipped."),
}
MINOR = ["echo", "fable", "ash", "verse"]
en = json.load(open(os.path.join(ROOT, "Content", "Kurukshetra", "Localization", "en.json"), encoding="utf-8"))
lines = json.load(open(os.path.join(ROOT, "Content", "Kurukshetra", "Dialogue", CH + ".json"), encoding="utf-8"))["lines"]
os.makedirs(OUT, exist_ok=True)
idx_path = os.path.join(OUT, "index.json")
idx = json.load(open(idx_path)) if os.path.exists(idx_path) else {}

def make(l):
    key, text = l["key"], en.get(l["key"], "")
    voice, how = VOICES.get(l.get("speaker")) or (MINOR[sum(map(ord, l.get("speaker") or "")) % len(MINOR)], "A soldier or camp hand, plain speech.")
    h = hashlib.sha1((voice + how + text).encode()).hexdigest()[:10]
    path = os.path.join(OUT, key + ".mp3")
    if not text or (idx.get(key) == h and os.path.exists(path)): return key, idx.get(key)
    body = json.dumps({"model": os.environ.get("KURU_TTS_MODEL", "gpt-4o-mini-tts"), "voice": voice, "input": text,
                       "instructions": BASE + how, "response_format": "mp3"}).encode()
    for attempt in range(4):
        try:
            r = urllib.request.urlopen(urllib.request.Request("https://api.openai.com/v1/audio/speech", body,
                {"Authorization": "Bearer " + os.environ["OPENAI_API_KEY"], "Content-Type": "application/json"}), timeout=120)
            open(path, "wb").write(r.read()); return key, h
        except Exception as e: err = e
    print("failed", key, err); return key, None

with cf.ThreadPoolExecutor(5) as ex:
    for key, h in ex.map(make, lines):
        if h: idx[key] = h
json.dump(dict(sorted(idx.items())), open(idx_path, "w"), indent=0)
print(CH, sum(1 for l in lines if l["key"] in idx), "/", len(lines), "lines voiced")
