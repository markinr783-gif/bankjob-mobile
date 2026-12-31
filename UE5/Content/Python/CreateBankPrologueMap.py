import os
import runpy
import unreal

MAP_PATH = "/Game/Maps/BankPrologue"
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
IMPORT_SCRIPT = os.path.join(SCRIPT_DIR, "ImportBankProps.py")

# The C++ game mode builds the first blockout when Play begins.
unreal.EditorLevelLibrary.new_level(MAP_PATH)

if os.path.isfile(IMPORT_SCRIPT):
    runpy.run_path(IMPORT_SCRIPT)
else:
    unreal.log_warning("ImportBankProps.py was not found; source meshes remain unimported.")

world = unreal.EditorLevelLibrary.get_editor_world()
if world:
    settings = world.get_world_settings()
    game_mode = unreal.load_class(None, "/Script/BadThefAuto.BadThefAutoGameMode")
    if game_mode:
        settings.set_editor_property("default_game_mode", game_mode)
    unreal.EditorLevelLibrary.save_current_level()
    unreal.log("Bad Thef Auto bank prologue map created: " + MAP_PATH)
else:
    unreal.log_error("Could not access the new editor world.")
