#!/usr/bin/env python3
"""Draft Hindi strings from Localization/en.json into Localization/hi.json.
Machine draft only: every line needs review by a Hindi writer before release.
Needs OPENAI_API_KEY in the environment. Re-running only fills keys that are missing or whose English changed."""
import json, os, re, sys, hashlib, urllib.request, concurrent.futures as cf
ROOT = os.path.join(os.path.dirname(__file__), "..", "..", "Content", "Kurukshetra", "Localization")
en = json.load(open(os.path.join(ROOT, "en.json"), encoding="utf-8"))
hp, sp = os.path.join(ROOT, "hi.json"), os.path.join(ROOT, "hi.source.json")
hi = json.load(open(hp, encoding="utf-8")) if os.path.exists(hp) else {}
src = json.load(open(sp, encoding="utf-8")) if os.path.exists(sp) else {}
h = lambda s: hashlib.sha1(s.encode()).hexdigest()[:10]
todo = [k for k in en if k not in hi or src.get(k) != h(en[k])]
if "--verify" in sys.argv:
    tokens = lambda s: sorted(re.findall(r"\{[^{}]+\}", s))
    invalid = set(todo) | (hi.keys() ^ en.keys()) | (src.keys() ^ en.keys())
    invalid.update(k for k in en.keys() & hi.keys()
                   if not hi[k].strip() or tokens(en[k]) != tokens(hi[k]))
    invalid.update(k for k in hi if k.startswith("Source.") and
                   (not re.search(r"[\u0900-\u097f]", hi[k]) or re.search(r"[A-Za-z]", hi[k])))
    if invalid:
        sys.exit("Missing, stale or malformed Hindi entries: " + ", ".join(sorted(invalid)))
    print(f"{len(en)} keys/hashes/tokens match")
    sys.exit(0)
SYS = ("You translate the script of a serious narrative game about the Kurukshetra war into Hindi (Devanagari). "
       "Register: plain, dignified, spoken literary Hindi (shuddh but not stiff), short sentences, no English words, no transliteration. "
       "Use the traditional Hindi forms of names (Arjuna -> अर्जुन, Krishna -> कृष्ण, Bhishma -> भीष्म, Kurukshetra -> कुरुक्षेत्र). "
       "Keep the meaning exactly; do not add, explain or embellish. Keep any {placeholders}, digits and punctuation marks like · as they are. "
       "Keys tell you the context: .Obj is an objective shown on screen, .Fallback/.Sub a short hint, Choice.* a menu option, others are spoken lines by the named character. "
       "Reply with one JSON object mapping every given key to its Hindi string.")
def batch(keys):
    body = json.dumps({"model": os.environ.get("KURU_MT_MODEL", "gpt-4.1"), "temperature": 0.2, "response_format": {"type": "json_object"},
                       "messages": [{"role": "system", "content": SYS}, {"role": "user", "content": json.dumps({k: en[k] for k in keys}, ensure_ascii=False)}]}).encode()
    for _ in range(4):
        try:
            r = urllib.request.urlopen(urllib.request.Request("https://api.openai.com/v1/chat/completions", body, {"Authorization": "Bearer " + os.environ["OPENAI_API_KEY"], "Content-Type": "application/json"}), timeout=180)
            out = json.loads(json.load(r)["choices"][0]["message"]["content"])
            if all(isinstance(out.get(k), str) and out[k].strip() for k in keys): return out
        except Exception as e: print("retry:", type(e).__name__, file=sys.stderr)
    return {}
groups = [todo[i:i + 40] for i in range(0, len(todo), 40)]
with cf.ThreadPoolExecutor(6) as ex:
    for keys, out in zip(groups, ex.map(batch, groups)):
        for k in keys:
            if k in out: hi[k] = out[k]; src[k] = h(en[k])
for k in list(hi):
    if k not in en: hi.pop(k); src.pop(k, None)
json.dump(dict(sorted(hi.items())), open(hp, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
json.dump(dict(sorted(src.items())), open(sp, "w", encoding="utf-8"), indent=0)
print(f"hi.json: {len(hi)}/{len(en)} strings, {len([k for k in en if k not in hi])} missing")
