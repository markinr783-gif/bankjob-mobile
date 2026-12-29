import os
import glob
import unreal

# Import the repository's OBJ prop kit into the Unreal Content Browser.
script_dir = os.path.dirname(os.path.abspath(__file__))
asset_dir = os.path.abspath(os.path.join(script_dir, "..", "..", "ArtSource"))
destination = "/Game/Environment/BankProps"

obj_files = sorted(glob.glob(os.path.join(asset_dir, "*.obj")))
if not obj_files:
    unreal.log_error("No OBJ assets found in: " + asset_dir)
else:
    tasks = []
    for source in obj_files:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source)
        task.set_editor_property("destination_path", destination)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        task.set_editor_property("replace_existing", True)
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    unreal.log("Imported " + str(len(tasks)) + " Bad Thef Auto bank prop OBJ file(s).")
