# Imports the Blender-authored glTF exports into /Game/Kuru as Unreal assets (Interchange, synchronous task).
#   UnrealEditor-Cmd Kurukshetra.uproject -run=pythonscript -script="Tools/unreal/import_assets.py [names...]"
import os, sys, unreal
root = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
src = os.path.join(root, "Intermediate/KuruGlb")   # PNG-textured copies; Unreal cannot read the web build's WebP textures
names = [a for a in sys.argv[1:] if not a.startswith("-")] or sorted(f[:-4] for f in os.listdir(src) if f.endswith(".glb"))
tools = unreal.AssetToolsHelpers.get_asset_tools()
for n in names:
    t = unreal.AssetImportTask()
    t.filename = os.path.join(src, n + ".glb"); t.destination_path = "/Game/Kuru/" + n
    t.automated = True; t.replace_existing = True; t.save = True
    t.set_editor_property("async_", False)
    tools.import_asset_tasks([t])
    objs = t.get_objects()
    unreal.log("KURU_IMPORT %s: %s" % (n, ", ".join("%s(%s)" % (o.get_name(), o.get_class().get_name()) for o in objs)))
unreal.log("KURU_IMPORT done")
