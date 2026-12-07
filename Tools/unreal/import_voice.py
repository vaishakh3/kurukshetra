# Imports draft synthetic voice lines (converted to WAV in Intermediate/KuruVoice) into /Game/Kuru/Voice.
#   UnrealEditor-Cmd Kurukshetra.uproject -run=pythonscript -script="Tools/unreal/import_voice.py"
import os, unreal
root = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
src = os.path.join(root, "Intermediate/KuruVoice")
tasks = []
for f in sorted(os.listdir(src)):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, f); t.destination_path = "/Game/Kuru/Voice"
    t.automated = True; t.replace_existing = True; t.save = True
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
unreal.log("KURU_VOICE imported %d" % sum(1 for t in tasks if t.get_objects()))
