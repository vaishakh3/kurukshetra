"""Run story and movement checks on a staged Linux build, never on campaign saves."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess
import tempfile


BUILD = Path(__file__).resolve().parents[2] / "Saved/StagedBuilds/Linux"
NEXT = "advance -> chapter "
CASES = {
    "elders": ("D01", [], ["knot: bell on thread", "say D01.Knot.Ila.Tune", "complete promise_tune ",
                           "alongside: bhima", "elder bhishma via gaze", "elder drona via gaze",
                           "gaze -2, read 2", "complete saw_elders ", "next beat D01.Memory",
                           "next beat D01.Roll", "roll: low bell returned", NEXT + "D02"]),
    "turn": ("D01", ["-KuruMenuPicks=1-0-2-2-0"],
             ["drape Ila", "knot: bell on thread", "say D01.Knot.Ila.01 [ila]", "knot: two turns shown",
              "say D01.Knot.Ila.Face [ila]", "complete promise_face ", "say D01.BrokenLine.Arjuna.Face",
              "complete follow_channel ", "height vasu soldier ", "channel: two turns recognised", "say D01.Channel.Vasu.02",
              "next beat D01.Roll", "roll: two turns recalled", "say D01.Roll.Ila.Spoken",
              "complete spoke_truth ", NEXT + "D02"]),
    "all": ("D01", ["-KuruSeeAll", "-KuruMenuPicks=1-0", "-KuruLang=hi"],
            ["settings: text hi (1)", "complete promise_face ", "elder kripa via gaze",
             "gaze 3, read 4", "elder shalya via gaze", "complete saw_many ", "next beat D01.Memory",
             "choose D01.BrokenLine.Choice.Entrust", "complete carry_entrust ", "motion PullClear 4.00 s",
             "motion RaiseYoke 4.00 s", "yoke contact:", "cleared Mitra from the cart",
             "say D01.Grove.Mitra.01", "roll: two turns recalled", "roll: low bell returned",
             "complete delegated ", NEXT + "D02"]),
    "list": ("D01", ["-KuruStandardList", "-KuruMenuPicks=0-1"],
             ["complete no_promise ", "elder bhishma via list", "elder shalya via list",
              "complete saw_many ", "next beat D01.Memory", NEXT + "D02"]),
    "unasked": ("D01", ["-KuruMenuPicks=1-1-0-1-0"],
                ["knot: two turns shown", "complete no_promise ", "complete follow_channel ",
                 "say D01.Channel.Vasu.NoPromise", "say D01.Roll.Ila.NoPromise",
                 "complete saw_him_unasked ", NEXT + "D02"]),
    "company": ("D02", [], ["called 1", "wind: called the matsya standard",
                             "wind: called the hari standard", "complete misled_once ",
                             NEXT + "D03", "direct action G: D03.Action.Left", NEXT + "D04"]),
    "mend": ("D02", ["-KuruStandardList", "-KuruMenuPicks=0-1-1-0"],
             ["say D02.Wind.Arjuna.Whole", "say D02.Wind.Arjuna.Mend",
              "wind: called the hari standard", "complete read_mend ", NEXT + "D03"]),
    "mouse": ("D03", ["-KuruLang=hi"],
              ["settings: text hi (1)", "direct action RMB: D03.Action.Left", "figure tied_reins: 1 assets, 1 meshes",
               "say D03.Down.Arjuna.03 [arjuna]", "complete spoke_first ", NEXT + "D04"]),
    "held": ("D03", ["-KuruPick=1"],
             ["say D03.Down.Arjuna.Held", "complete held_him_first ", NEXT + "D04"]),
    "pause": ("D03", ["-KuruPauseAt=3", "-KuruPausePick=2"],
              ["paused at ", "key E is now G", "resumed time ", "direct action G: D03.Action.Left", NEXT + "D04"]),
    "pad": ("D03", ["-KuruPad", "-KuruPauseAt=3", "-KuruPausePick=2"],
            ["paused at ", "key Gamepad_FaceButton_Bottom is now Gamepad_RightShoulder",
             "resumed time ", "direct action RB: D03.Action.Left", NEXT + "D04"]),
    "titlepad": ("D03", ["-KuruPad", "-KuruMenu", "-KuruLang=hi", "-KuruMenuPicks=3-4-0"],
                 ["settings: text hi (1)", "key Gamepad_FaceButton_Bottom is now Gamepad_RightShoulder",
                  "direct action RB: D03.Action.Left", NEXT + "D04"]),
    "reset": ("D03", ["-KuruPad", "-KuruMenu", "-KuruMenuPicks=3-9-0"],
              ["direct action A: D03.Action.Left", NEXT + "D04"]),
    "meal": ("D04", ["-KuruLang=hi"], ["settings: text hi (1)", "choose D04.Open.Choice.Eat",
                                        "complete ate_with_him ", "height vasu soldier ", "say D04.Rise.Vasu.01", NEXT + "D05"]),
    "send": ("D04", ["-KuruPick=1"], ["choose D04.Open.Choice.Send", "complete sent_him_on ", NEXT + "D05"]),
    "calls": ("D05", ["-KuruCaptions"], ["headwear SudhaCoil", "held PortraitSudha in D05.Open.Sudha.01", "support ranks ",
                                        "call sons answered 1", "complete sons_first ", NEXT + "D06"]),
    "line": ("D05", ["-KuruPick=1"], ["call line answered 1", "complete line_first ", NEXT + "D06"]),
    "runner": ("D05", ["-KuruPick=2", "-KuruCallGuide", "-KuruLang=hi"],
               ["marked call sons", "call runner answered 1", "marked call sons",
                "call line answered 2", "say D05.Calls.Line.Late", "marked call sons",
                "call sons answered 3", "complete runner_first ", NEXT + "D06"]),
    "search": ("D06", [], ["support ranks ", "say D06.Turn.Trace1.Visoka",
                           "complete believed_driver ", NEXT + "D07"]),
    "reeds": ("D08", [], ["complete message_passed ", "say D08.Close.Tura.Pass", NEXT + "D09"]),
    "sign": ("D08", ["-KuruPick=1"], ["say D08.Turn.Iravan.Sign2", "complete sign_left ",
                                       "say D08.Close.Tura.Sign", NEXT + "D09"]),
    "lake": ("D18", [], ["next beat D18.Turn", "next beat D18.Close", NEXT + "A01"]),
    "roha": ("D13", ["-KuruLagRoha", "-KuruPick=1"],
             ["drape Roha", "headwear RohaFold", "held PortraitRoha in D13.Turn.Roha.01",
              "Roha left behind", "Roha caught up", NEXT + "D14"]),
    "hall": ("A01", [], [NEXT + "A02", "complete answered ", "next beat A02.Close", "end of staged content"]),
    "wait": ("A02", ["-KuruPick=1"], ["complete waited ", "complete ended ", "end of staged content"]),
}
SHORT_ROUTES = tuple(CASES)
CASES["speech"] = ("D03", [], ["held PortraitIla in D03.Open.Ila.01", "say D03.Down.Krishna.Promise [krishna] voice=1",
                              "say D03.Down.Arjuna.Promise [arjuna] voice=1", NEXT + "D04"])
CHAPTERS = [f"D{i:02}" for i in range(1, 15)] + ["D14N", "D15", "D16", "D17", "D18", "A01", "A02"]
CASES["campaign"] = (None, ["-KuruMenu", "-KuruMenuPicks=0"],
                     ["new game: chapter D01", *(NEXT + day for day in CHAPTERS[1:]),
                      "complete answered ", "complete ended ", "end of staged content"])
FAIL = re.compile(r"SIGSEGV|Assertion failed|Fatal error|Error:|Default Material will be used"
                  r"|Mismatched Primitive transform|Ensure condition failed|; saved !|vertices unmatched"
                  r"|Failed to compile material|Failed to (?:load|find).*?/Game/Kuru/", re.I)


def check_replay(base, saves, timeout):
    def snapshot():
        return {p.name: p.read_bytes() for p in saves.iterdir()
                if p.is_file() and not p.name.startswith("replay.kurusave")}

    before = snapshot()
    for chapter in CHAPTERS:
        if not before.get(f"start_{chapter}.kurusave"):
            raise RuntimeError("No replay checkpoint for " + chapter)
    if not any(name.startswith("auto") for name in before):
        raise RuntimeError("No campaign autosaves")
    for chapter, expected in (
        ("D02", ("held PortraitIla in D02.Open.", "held PortraitIla in D02.Close.")),
        ("D05", ("held PortraitSudha in D05.Open.", "held PortraitSudha in D05.Bench.")),
        ("D13", ("held PortraitRoha in D13.Turn.", "held PortraitRoha in D13.Close.")),
        ("A02", ("complete waited ", "complete ended ")),
    ):
        # With Continue present, Open is entry 2; each group has seven days.
        group, day = divmod(CHAPTERS.index(chapter), 7)
        args = ["-KuruMenu", f"-KuruMenuPicks=2-{group}-{day}"]
        if chapter == "A02":
            args.append("-KuruPick=1")
        replay = subprocess.run(base + args, cwd=BUILD, timeout=timeout, text=True, errors="replace",
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True).stdout
        events = (f"again {chapter}, own answers 1", *expected, "end of staged content")
        if FAIL.search(replay) or NEXT in replay or not all(s in replay for s in events):
            raise RuntimeError(f"Replay failed for {chapter}: " + "\n".join(re.findall(r"KURU .*", replay)[-12:]))
        if not (saves / "replay.kurusave").is_file() or snapshot() != before:
            raise RuntimeError(f"Missing replay snapshot or campaign saves changed after {chapter}")


def run(case, timeout, render=False):
    day, args, expected = CASES[case]
    with tempfile.TemporaryDirectory(prefix="kuru-" + case) as folder:
        if case in {"company", "mouse", "pad", "titlepad", "reset"}:
            config = Path(folder) / "Saved/Config/Linux"
            config.mkdir(parents=True)
            action = "RightMouseButton" if case == "mouse" else "G"
            pad = "Pad_E=Gamepad_RightShoulder\nPad_Tab=Gamepad_FaceButton_Bottom\n" if case == "reset" else ""
            (config / "GameUserSettings.ini").write_text(f"[Kuru]\nBind_E={action}\n{pad}")
        graphics = (["-vulkan", "-RenderOffscreen", "-ResX=1280", "-ResY=720"]
                    if render else ["-nullrhi"])
        playback = [] if case == "speech" else [
            "-KuruSpeed=3" if render else "-KuruSpeed=8", "-nosound", "-KuruSkipVoice"]
        common = ["./Kurukshetra/Binaries/Linux/Kurukshetra", "Kurukshetra",
                  *graphics, *playback, "-unattended", "-stdout",
                  "-UserDir=" + folder, "-KuruAuto"]
        cmd = common + (["-KuruChapter=" + day] if day else []) + args
        if expected[-1].startswith(NEXT):
            cmd.append("-KuruStopAt=" + expected[-1][len(NEXT):])
        result = subprocess.run(cmd, cwd=BUILD, timeout=timeout, text=True, errors="replace",
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        text = result.stdout
        try:
            error = FAIL.search(text)
            if error:
                raise RuntimeError(text[error.start():error.start()+400])
            result.check_returncode()
            for name in ("Stubble", "Sheaf"):
                if not re.search(rf"KURU grass {name}: [1-9]\d* clumps", text):
                    raise RuntimeError(f"Missing field mesh or empty set of instances: {name}")
            for name in ("Banyan", "Neem"):
                if not re.search(rf"KURU grove {name}: [1-9]\d* trees", text):
                    raise RuntimeError(f"Missing tree mesh or empty grove: {name}")
            at = 0
            for event in expected:
                index = text.find(event, at)
                if index < 0:
                    raise RuntimeError("Did not reach " + event)
                at = index + len(event)
            if case in {"list", "mend"} and "KURU gaze " in text:
                raise RuntimeError("List fallback used gaze")
            if case in {"elders", "list"} and "two turns" in text:
                raise RuntimeError("Showed the hand clue on the tune path")
            if case in {"unasked", "list"} and "KURU roll:" in text:
                raise RuntimeError("Recalled a promise that was never made")
            if case == "turn" and "roll: low bell returned" in text:
                raise RuntimeError("Returned the runner's bell after meeting Vasu directly")
            if day == "D03" or case in {"company", "campaign"}:
                contact = re.findall(r"KURU shoulder contact: ([\d.]+) ([\d.]+) cm", text)
                # Measured to the joint centre, not the skin over the shoulder.
                if len(contact) != 1 or not all(7 < float(cm) < 10 for cm in contact[0]):
                    raise RuntimeError(f"Arjuna's palms missed Krishna's shoulders: {contact}")
            if case == "campaign":
                for role in ("Ila", "Sudha", "Roha"):
                    if f"KURU drape {role}" not in text:
                        raise RuntimeError(f"Missing costume for {role}")
                    if f"KURU held Portrait{role} in " not in text:
                        raise RuntimeError(f"Missing portrait during dialogue for {role}")
                vasu = re.findall(r"KURU height vasu (\S+) ", text)
                if len(vasu) < 2 or set(vasu) != {"soldier"}:
                    raise RuntimeError(f"Inconsistent Vasu across chapters: {vasu}")
                check_replay(common, Path(folder) / "Saved/KuruSaves", timeout)
            if case == "speech":
                samples = {key: tuple(map(float, values)) for key, *values in re.findall(
                    r"KURU speech (\S+) peak jaw ([\d.]+) timed samples (\d+) "
                    r"round ([\d.]+) press ([\d.]+) expression ([\d.]+)", text)}
                for line in ("D03.Open.Ila.01", "D03.Down.Bhishma.01",
                             "D03.Down.Krishna.Promise", "D03.Down.Arjuna.Promise"):
                    peak, count, rounded, pressed, expression = samples.get(line, (0,) * 5)
                    if peak < .05 or count < 5:
                        raise RuntimeError(f"No timed jaw response for {line}: {samples}")
                    if line.endswith(".Promise") and min(rounded, pressed, expression) < .1:
                        raise RuntimeError(f"Missing lip or expression response for {line}: {samples[line]}")
                jaws = set()
                for actor, *angles in re.findall(
                        r"KURU jaw /Game/Kuru/(arjuna|krishna)/\S+ opening ([\d.]+) lower ([\d.]+) tongue ([\d.]+)", text):
                    opening, lower, tongue = map(float, angles)
                    if not .01 < tongue < lower or abs(lower - .34 * opening) > .002:
                        raise RuntimeError(f"Unexpected dental rotation for {actor}: {angles}")
                    jaws.add(actor)
                if jaws != {"arjuna", "krishna"}:
                    raise RuntimeError(f"Missing animated dental mesh; only saw {jaws}")
            if case in {"pad", "titlepad", "reset"}:
                saved = (config / "GameUserSettings.ini").read_text().splitlines()
                bindings = (["Pad_E=Gamepad_FaceButton_Bottom", "Pad_Tab=Gamepad_RightShoulder", "Bind_E=E"]
                            if case == "reset" else
                            ["Pad_E=Gamepad_RightShoulder", "Pad_Tab=Gamepad_FaceButton_Bottom", "Bind_E=G"])
                for entry in bindings:
                    if entry not in saved:
                        raise RuntimeError("Missing binding " + entry)
            if case == "pad":
                base = [arg for arg in cmd if not arg.startswith("-KuruPause") and arg != "-KuruPad"]
                for flags, label in [(["-KuruPad"], "RB"), ([], "G")]:
                    reload = subprocess.run(base + flags, cwd=BUILD, timeout=timeout, text=True,
                                            errors="replace", stdout=subprocess.PIPE,
                                            stderr=subprocess.STDOUT, check=True)
                    text = reload.stdout
                    if FAIL.search(text) or f"direct action {label}: D03.Action.Left" not in text or NEXT + "D04" not in text:
                        raise RuntimeError("Failed to reload " + label)
            if case == "roha" and (text.count("KURU Roha left behind") != 1 or
                                   text.count("KURU Roha caught up") != 1):
                raise RuntimeError("Expected one separation and reunion")
            print(case, "passed:", " / ".join(expected), flush=True)
        except Exception:
            print("\n".join(re.findall(r"KURU .*", text)[-12:]))
            raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cases", nargs="*", help=", ".join(CASES))
    parser.add_argument("--timeout", type=int, default=240)
    parser.add_argument("--jobs", type=int, default=1, help="Concurrent isolated game processes")
    parser.add_argument("--render", action="store_true", help="Exercise Vulkan scene uploads offscreen")
    options = parser.parse_args()
    if options.jobs < 1:
        parser.error("--jobs must be positive")
    for name in options.cases:
        if name not in CASES:
            parser.error(f"unknown route: {name}")
    with ThreadPoolExecutor(max_workers=options.jobs) as pool:
        jobs = [pool.submit(run, name, options.timeout, options.render) for name in options.cases or SHORT_ROUTES]
        for job in jobs:
            job.result()
