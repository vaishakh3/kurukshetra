# Imports the Blender-authored glTF exports into /Game/Kuru as Unreal assets (Interchange).
# Interchange imports asynchronously on the editor tick, so this runs in the full editor, not a commandlet:
#   UnrealEditor Kurukshetra.uproject -ExecutePythonScript="Tools/unreal/import_assets.py [names...]" -nullrhi -unattended -nosplash
import os, sys, time, unreal
root = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
src = os.path.join(root, "Web/public/assets")
names = [a for a in sys.argv[1:] if not a.startswith("-")] or sorted(f[:-4] for f in os.listdir(src) if f.endswith(".glb"))
reg = unreal.AssetRegistryHelpers.get_asset_registry()
mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
state = {"i": 0, "t0": time.time(), "busy": False}
def found(n): return reg.get_assets_by_path("/Game/Kuru/" + n, recursive=True)
def tick(dt):
    if state["busy"]:
        n = names[state["i"]]
        a = found(n); now = time.time()
        if len(a) != state.get("n"): state["n"] = len(a); state["ts"] = now
        # done when assets exist and the set has been stable for a few seconds
        if (a and now - state["ts"] > 6) or now - state["t0"] > 600:
            unreal.log("KURU_IMPORT %s: %s" % (n, ", ".join("%s(%s)" % (x.asset_name, x.asset_class_path.asset_name) for x in a)))
            state["busy"] = False; state["i"] += 1
        return
    if state["i"] >= len(names):
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.EditorAssetLibrary.save_directory("/Game/Kuru", only_if_is_dirty=False, recursive=True)
        unreal.log("KURU_IMPORT done")
        unreal.SystemLibrary.quit_editor()
        return
    n = names[state["i"]]
    params = unreal.ImportAssetParameters(); params.is_automated = True; params.replace_existing = True
    mgr.import_asset("/Game/Kuru/" + n, unreal.InterchangeManager.create_source_data(os.path.join(src, n + ".glb")), params)
    state["busy"] = True; state["t0"] = state["ts"] = time.time(); state["n"] = 0
handle = unreal.register_slate_post_tick_callback(tick)
