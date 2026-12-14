#!/usr/bin/env python3
"""Emit runtime JSON under Content/Kurukshetra from the authoring sources in this folder."""
import json, pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).parent))
import day01, day02, day03, outline
import day04, day05, day06, day07, day08, day09, day10, day11, day12, day13, day14, day14n, day15, day16, day17, day18, after01, after02
DAYS = (day01, day02, day03, day04, day05, day06, day07, day08, day09, day10, day11, day12, day13, day14, day14n, day15, day16, day17, day18, after01, after02)

ROOT = pathlib.Path(__file__).resolve().parents[2] / "Content" / "Kurukshetra"

def write(rel, data):
    p = ROOT / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(data, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")

strings = dict(outline.PEOPLE_STRINGS)

# Authored days
lines = []
for day in DAYS:
    cid = day.CHAPTER["id"]; strings.update({k: v for k, v in day.STRINGS.items()})
    write(f"Chapters/{day.CHAPTER['order']:03d}_{cid}.json", day.CHAPTER)
    dl = []
    for row in day.LINES:
        key, speaker, beat, text = row[:4]
        kind = row[4] if len(row) > 4 else "original"
        entry = {"key": key, "speaker": speaker, "beat": beat, "kind": kind}
        if len(row) > 5: entry["source"] = row[5]
        if len(row) > 6: entry.update(row[6])
        if "source" in entry:
            # Keep the full scene description in Dialogue, not above the speaker.
            ref = entry["source"].partition(":")[0]
            label = "Paraphrase" if kind == "paraphrase" else "After"
            strings[f"Source.{kind}.{ref}"] = f"{label} · {ref}"
        dl.append(entry)
        assert key not in strings, key
        strings[key] = text
    write(f"Dialogue/{cid}.json", {"chapter": cid, "lines": dl}); lines += dl
outline.CHAPTERS = [c for c in outline.CHAPTERS if c["id"] not in {d.CHAPTER["id"] for d in DAYS}]
for d in DAYS[1:]:
    outline.LEDGER = list(outline.LEDGER) + d.LEDGER
    outline.PEOPLE = list(outline.PEOPLE) + d.PEOPLE

# Days 2-18 and aftermath
order = [d.CHAPTER["id"] for d in DAYS] + [c["id"] for c in outline.CHAPTERS]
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

interface = json.loads(pathlib.Path(__file__).with_name("interface.json").read_text(encoding="utf-8"))
overlap = strings.keys() & interface.keys()
if overlap: sys.exit(f"interface strings shadow chapter text: {sorted(overlap)}")
strings = {**dict(sorted(strings.items())), **interface}
missing_speakers = {"Speaker." + line["speaker"] for line in lines} - strings.keys()
if missing_speakers: sys.exit(f"missing speaker labels: {sorted(missing_speakers)}")
write("Localization/en.json", strings)
write("Knowledge/people.json", {"people": outline.PEOPLE})
write("Knowledge/secrets.json", outline.SECRETS)
write("Ledger/sources.json", [dict(id=i, status=s, summary=t, source=src, verified=v) for i, s, t, src, v in outline.LEDGER])

ledger_ids = {row[0] for row in outline.LEDGER}
missing = sorted({l for c in [d.CHAPTER for d in DAYS] + [{"sourceLedger": c["ledger"]} for c in outline.CHAPTERS] for l in c["sourceLedger"]} - ledger_ids)
if missing: sys.exit(f"ledger ids referenced but not defined: {missing}")
print(f"wrote {len(order)} chapters, {len(lines)} authored lines, {len(strings)} strings, {len(ledger_ids)} ledger entries")
