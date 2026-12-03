#!/usr/bin/env python3
"""Emit runtime JSON under Content/Kurukshetra from the authoring sources in this folder."""
import json, pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).parent))
import day01, outline

ROOT = pathlib.Path(__file__).resolve().parents[2] / "Content" / "Kurukshetra"

def write(rel, data):
    p = ROOT / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(data, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")

strings = dict(day01.STRINGS)
strings.update(outline.PEOPLE_STRINGS)

# Day 1
write("Chapters/010_D01.json", day01.CHAPTER)
lines = []
for row in day01.LINES:
    key, speaker, beat, text = row[:4]
    kind = row[4] if len(row) > 4 else "original"
    entry = {"key": key, "speaker": speaker, "beat": beat, "kind": kind}
    if len(row) > 5: entry["source"] = row[5]
    if len(row) > 6: entry.update(row[6])
    lines.append(entry)
    assert key not in strings, key
    strings[key] = text
write("Dialogue/D01.json", {"chapter": "D01", "lines": lines})

# Days 2-18 and aftermath
order = [day01.CHAPTER["id"]] + [c["id"] for c in outline.CHAPTERS]
for i, c in enumerate(outline.CHAPTERS):
    cid = c["id"]
    nxt = outline.CHAPTERS[i + 1]["id"] if i + 1 < len(outline.CHAPTERS) else "@credits"
    key, options = c["choice"]
    strings[f"{cid}.Title"] = c["title"]
    strings[f"{cid}.Open.Obj"] = c["place"]
    strings[f"{cid}.Rule"] = c["rule"]
    beats = [
        {"id": f"{cid}.Open", "objective": f"{cid}.Open.Obj", "saveAnchor": f"{cid}.Start", "placeholder": True,
         "completions": [{"id": "arrived", "next": f"{cid}.Turn", "writes": {}}]},
        {"id": f"{cid}.Turn", "objective": "", "saveAnchor": f"{cid}.Turn", "placeholder": True,
         "completions": [dict({"id": o[0], "next": f"{cid}.Close", "writes": {"set": {key: o[0]}}}, **({"requires": o[1]} if o[1] else {}))
                         for o in [(x, None) if isinstance(x, str) else x for x in options]]},
        {"id": f"{cid}.Close", "objective": "", "saveAnchor": f"{cid}.End", "placeholder": True, "fixedFacts": c["fixed"],
         "completions": [{"id": "ended", "next": "@end", "writes": {}}]},
    ]
    if c["turn_persp"]: beats[1]["perspective"] = c["turn_persp"]
    if c["close_persp"]: beats[2]["perspective"] = c["close_persp"]
    write(f"Chapters/{c['order']:03d}_{cid}.json", {
        "id": cid, "order": c["order"], "day": c["day"], "titleKey": f"{cid}.Title", "perspective": c["persp"],
        "map": c["place"], "uniqueRule": c["rule"], "startBeat": f"{cid}.Open", "next": nxt,
        "entersWith": c["enters"], "sourceLedger": c["ledger"], "beats": beats})

write("Localization/en.json", dict(sorted(strings.items())))
write("Knowledge/people.json", {"people": outline.PEOPLE})
write("Knowledge/secrets.json", outline.SECRETS)
write("Ledger/sources.json", [dict(id=i, status=s, summary=t, source=src, verified=v) for i, s, t, src, v in outline.LEDGER])

ledger_ids = {row[0] for row in outline.LEDGER}
missing = sorted({l for c in [day01.CHAPTER] + [{"sourceLedger": c["ledger"]} for c in outline.CHAPTERS] for l in c["sourceLedger"]} - ledger_ids)
if missing: sys.exit(f"ledger ids referenced but not defined: {missing}")
print(f"wrote {len(order)} chapters, {len(lines)} Day 1 lines, {len(strings)} strings, {len(ledger_ids)} ledger entries")
