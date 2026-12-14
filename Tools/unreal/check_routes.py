"""Run story and movement checks on a staged Linux build, never on campaign saves."""
import argparse
from pathlib import Path
import re
import subprocess
import tempfile


BUILD = Path(__file__).resolve().parents[2] / "Saved/StagedBuilds/Linux"
NEXT = "advance -> chapter "
CASES = {
    "elders": ("D01", [], ["complete promise_tune ", "alongside: bhima", "gaze -2, read 2",
                           "complete saw_elders ", "next beat D01.Roll", NEXT + "D02"]),
    "all": ("D01", ["-KuruSeeAll", "-KuruMenuPicks=1-0"],
            ["complete promise_face ", "gaze 3, read 4", "complete saw_many ", NEXT + "D02"]),
    "list": ("D01", ["-KuruStandardList", "-KuruMenuPicks=0-1"],
             ["complete no_promise ", "complete saw_many ", NEXT + "D02"]),
    "company": ("D02", [], ["called 1", "wind: called the matsya standard",
                             "wind: called the hari standard", "complete misled_once ",
                             NEXT + "D03", "direct action G: D03.Action.Left", NEXT + "D04"]),
    "mend": ("D02", ["-KuruStandardList", "-KuruMenuPicks=0-1-1-0"],
             ["say D02.Wind.Arjuna.Whole", "say D02.Wind.Arjuna.Mend",
              "wind: called the hari standard", "complete read_mend ", NEXT + "D03"]),
    "mouse": ("D03", ["-KuruLang=hi"],
              ["settings: text hi (1)", "direct action RMB: D03.Action.Left", NEXT + "D04"]),
    "pause": ("D03", ["-KuruPauseAt=3", "-KuruPausePick=2"],
              ["paused at ", "key E is now G", "resumed time ", "direct action G: D03.Action.Left", NEXT + "D04"]),
    "pad": ("D03", ["-KuruPad", "-KuruPauseAt=3", "-KuruPausePick=2"],
            ["paused at ", "key Gamepad_FaceButton_Bottom is now Gamepad_RightShoulder",
             "resumed time ", "direct action RB: D03.Action.Left", NEXT + "D04"]),
    "calls": ("D05", ["-KuruCaptions"], ["support ranks ", "call sons answered 1", "complete sons_first ", NEXT + "D06"]),
    "line": ("D05", ["-KuruPick=1"], ["call line answered 1", "complete line_first ", NEXT + "D06"]),
    "runner": ("D05", ["-KuruPick=2"], ["call runner answered 1", "complete runner_first ", NEXT + "D06"]),
    "search": ("D06", [], ["support ranks ", "say D06.Turn.Trace1.Visoka",
                           "complete believed_driver ", NEXT + "D07"]),
    "reeds": ("D08", [], ["complete message_passed ", "say D08.Close.Tura.Pass", NEXT + "D09"]),
    "sign": ("D08", ["-KuruPick=1"], ["say D08.Turn.Iravan.Sign2", "complete sign_left ",
                                       "say D08.Close.Tura.Sign", NEXT + "D09"]),
    "lake": ("D18", [], ["next beat D18.Turn", "next beat D18.Close", NEXT + "A01"]),
    "roha": ("D13", ["-KuruLagRoha", "-KuruPick=1"],
             ["Roha left behind", "Roha caught up", NEXT + "D14"]),
    "hall": ("A01", [], [NEXT + "A02", "next beat A02.Close", "end of staged content"]),
}
FAIL = re.compile(r"SIGSEGV|Assertion failed|Fatal error|Error:|Default Material will be used"
                  r"|Failed to compile material|Failed to (?:load|find).*?/Game/Kuru/", re.I)


def run(case, timeout):
    day, args, expected = CASES[case]
    with tempfile.TemporaryDirectory(prefix="kuru-" + case) as folder:
        if case in {"company", "mouse", "pad"}:
            config = Path(folder) / "Saved/Config/Linux"
            config.mkdir(parents=True)
            action = "RightMouseButton" if case == "mouse" else "G"
            (config / "GameUserSettings.ini").write_text(f"[Kuru]\nBind_E={action}\n")
        cmd = ["./Kurukshetra/Binaries/Linux/Kurukshetra", "Kurukshetra",
               "-nullrhi", "-nosound", "-unattended", "-stdout",
               "-UserDir=" + folder, "-KuruAuto", "-KuruSkipVoice", "-KuruSpeed=8",
               "-KuruChapter=" + day, *args]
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
            at = 0
            for event in expected:
                index = text.find(event, at)
                if index < 0:
                    raise RuntimeError("Did not reach " + event)
                at = index + len(event)
            if case in {"list", "mend"} and "KURU gaze " in text:
                raise RuntimeError("List fallback used gaze")
            if case == "pad":
                saved = (config / "GameUserSettings.ini").read_text().splitlines()
                for entry in ["Pad_E=Gamepad_RightShoulder", "Pad_Tab=Gamepad_FaceButton_Bottom", "Bind_E=G"]:
                    if entry not in saved:
                        raise RuntimeError("Missing binding " + entry)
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
    options = parser.parse_args()
    for name in options.cases or CASES:
        if name not in CASES:
            parser.error(f"unknown route: {name}")
        run(name, options.timeout)
