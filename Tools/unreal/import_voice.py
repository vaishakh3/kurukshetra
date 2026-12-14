# Imports draft synthetic voice lines (converted to WAV in Intermediate/KuruVoice) into /Game/Kuru/Voice.
#   UnrealEditor-Cmd Kurukshetra.uproject -run=pythonscript -script="Tools/unreal/import_voice.py"
from pathlib import Path
import sys
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
if "verify" in sys.argv:
    rows = (root / "Content/Kurukshetra/Speech.txt").read_text().splitlines()
    assert rows
    for row in rows:
        key, _, cues = row.split()
        wave = unreal.EditorAssetLibrary.load_asset("/Game/Kuru/Voice/" + key.replace(".", "_"))
        assert isinstance(wave, unreal.SoundWave), key
        seconds = wave.get_editor_property("duration")
        assert abs(seconds - len(cues) / 50) < .03, (key, seconds, len(cues) / 50)
    unreal.log(f"KURU_VOICE verified {len(rows)} recordings against mouth tracks")
else:
    tasks = []
    for f in sorted((root / "Intermediate/KuruVoice").glob("*.wav")):
        t = unreal.AssetImportTask()
        t.filename = str(f)
        t.destination_path = "/Game/Kuru/Voice"
        t.automated = True
        t.replace_existing = True
        t.save = True
        tasks.append(t)
    assert tasks, "No voice WAVs found"
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    unreal.log("KURU_VOICE imported %d" % sum(1 for t in tasks if t.get_objects()))
