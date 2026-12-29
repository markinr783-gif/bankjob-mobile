import math
import os
import shutil
import unreal

# Build a compact, mobile-friendly set of assembled bank props from the OBJ source kit.
# Each assembled prop is imported as ONE Static Mesh, instead of spawning 128 loose parts.
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ART_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", "ArtSource"))
OBJ_SOURCE = os.path.join(ART_DIR, "BankPropsPack.obj")
MTL_SOURCE = os.path.join(ART_DIR, "BankPropsPack.mtl")
DESTINATION = "/Game/Environment/BankPropsMerged"
TAG = "BTA_BankPropsKit"
STAGE_DIR = os.path.join(unreal.Paths.project_saved_dir(), "BankPropsMergedImport")

# Source-kit pivots, in the same centimetre coordinate system as the bank blockout.
GROUPS = {
    "Bank_TellerCounter": (0.0, 0.0, 0.0),
    "Bank_ATM": (520.0, 0.0, 0.0),
    "Bank_VaultDoor": (1100.0, 0.0, 132.0),
    "Bank_Bench": (1580.0, 0.0, 0.0),
    "Bank_QueuePosts": (2040.0, 0.0, 5.0),
    "Bank_CeilingLight": (2460.0, 0.0, 0.0),
    "Bank_CashPile": (2880.0, 0.0, 22.0),
    "Bank_StaffDoor": (3360.0, 0.0, 145.0),
    "Bank_Planter": (3900.0, 0.0, 35.0),
    "Bank_Sign": (4440.0, 0.0, 120.0),
}


def classify_object(name):
    if name.startswith(("TellerCounter", "TellerMonitor", "TellerKeyboard", "TellerGlass")):
        return "Bank_TellerCounter"
    if name.startswith("ATM"):
        return "Bank_ATM"
    if name.startswith("Vault"):
        return "Bank_VaultDoor"
    if name.startswith("Bench"):
        return "Bank_Bench"
    if name.startswith("Queue"):
        return "Bank_QueuePosts"
    if name.startswith("CeilingLight"):
        return "Bank_CeilingLight"
    if name.startswith(("CashShelf", "CashBundle", "CashBand")):
        return "Bank_CashPile"
    if name.startswith("StaffDoor"):
        return "Bank_StaffDoor"
    if name.startswith("Planter"):
        return "Bank_Planter"
    if name.startswith("BankSign"):
        return "Bank_Sign"
    return None


def read_obj_parts(path):
    parts = []
    current = None
    global_vertex_index = 0

    def finish_part():
        if current is not None:
            parts.append(current.copy())

    with open(path, "r", encoding="utf-8") as source:
        for raw_line in source:
            line = raw_line.strip()
            if not line or line.startswith("#"):
                continue

            if line.startswith("o "):
                finish_part()
                current = {
                    "name": line[2:].strip(),
                    "material": "wood",
                    "start_index": global_vertex_index + 1,
                    "vertices": [],
                    "faces": [],
                }
            elif line.startswith("usemtl ") and current is not None:
                current["material"] = line[7:].strip()
            elif line.startswith("v ") and current is not None:
                values = [float(value) for value in line[2:].split()[:3]]
                if len(values) != 3:
                    raise RuntimeError("Invalid OBJ vertex: " + line)
                current["vertices"].append(values)
                global_vertex_index += 1
            elif line.startswith("f ") and current is not None:
                indices = []
                for token in line[2:].split():
                    indices.append(int(token.split("/")[0]))
                current["faces"].append(indices)

    finish_part()
    return parts


def write_assembled_obj(group_name, parts, output_path):
    anchor = GROUPS[group_name]
    vertices_out = []
    face_sections = []

    for part in parts:
        if not part["vertices"] or not part["faces"]:
            continue

        vertex_base = len(vertices_out)
        for vertex in part["vertices"]:
            vertices_out.append((
                vertex[0] - anchor[0],
                vertex[1] - anchor[1],
                vertex[2] - anchor[2],
            ))

        local_faces = []
        start = part["start_index"]
        for face in part["faces"]:
            remapped = [vertex_base + index - start + 1 for index in face]
            if any(index < vertex_base + 1 or index > len(vertices_out) for index in remapped):
                raise RuntimeError("Face index outside object bounds: " + part["name"])
            local_faces.append(remapped)

        face_sections.append((part["material"], local_faces))

    if not vertices_out:
        raise RuntimeError("No geometry found for " + group_name)

    with open(output_path, "w", encoding="utf-8") as output:
        output.write("# Assembled mobile bank prop generated from BankPropsPack.obj\n")
        output.write("mtllib BankPropsPack.mtl\n")
        output.write("o " + group_name + "\n")
        for vertex in vertices_out:
            output.write("v {:.6f} {:.6f} {:.6f}\n".format(*vertex))
        for material, faces in face_sections:
            output.write("usemtl " + material + "\n")
            for face in faces:
                output.write("f " + " ".join(str(index) for index in face) + "\n")


def import_assembled_props():
    if not os.path.isfile(OBJ_SOURCE) or not os.path.isfile(MTL_SOURCE):
        raise RuntimeError("BankPropsPack.obj or BankPropsPack.mtl is missing: " + ART_DIR)

    if os.path.isdir(STAGE_DIR):
        shutil.rmtree(STAGE_DIR)
    os.makedirs(STAGE_DIR, exist_ok=True)
    shutil.copyfile(MTL_SOURCE, os.path.join(STAGE_DIR, "BankPropsPack.mtl"))

    grouped_parts = {name: [] for name in GROUPS}
    for part in read_obj_parts(OBJ_SOURCE):
        group_name = classify_object(part["name"])
        if group_name:
            grouped_parts[group_name].append(part)
        else:
            unreal.log_warning("Unassigned bank kit object: " + part["name"])

    tasks = []
    for group_name, parts in grouped_parts.items():
        if not parts:
            unreal.log_warning("No OBJ parts found for " + group_name)
            continue

        output_path = os.path.join(STAGE_DIR, group_name + ".obj")
        write_assembled_obj(group_name, parts, output_path)

        task = unreal.AssetImportTask()
        task.set_editor_property("filename", output_path)
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        task.set_editor_property("replace_existing", True)
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    imported_paths = []
    for task in tasks:
        imported_paths.extend(task.get_editor_property("imported_object_paths") or [])

    unreal.log("Imported assembled bank prop meshes: " + str(len(imported_paths)))
    return len(imported_paths)


def placement_specs():
    return [
        ("Bank_TellerCounter", (-690, 650, 0), 0, 1.65),
        ("Bank_TellerCounter", (250, 650, 0), 0, 1.65),
        ("Bank_ATM", (-1080, -720, 0), 180, 1.0),
        ("Bank_ATM", (1080, -720, 0), 180, 1.0),
        ("Bank_VaultDoor", (-720, 1550, 103), 0, 1.45),
        ("Bank_Bench", (-1000, -250, 0), 0, 1.0),
        ("Bank_Bench", (1000, -250, 0), 180, 1.0),
        ("Bank_QueuePosts", (-112, 250, -5), 0, 1.0),
        ("Bank_CeilingLight", (0, -1200, 585), 0, 1.0),
        ("Bank_CeilingLight", (0, -400, 585), 0, 1.0),
        ("Bank_CeilingLight", (0, 400, 585), 0, 1.0),
        ("Bank_CeilingLight", (0, 1200, 585), 0, 1.0),
        ("Bank_CashPile", (-720, 1660, 98), 0, 1.0),
        ("Bank_StaffDoor", (520, 1760, 5), 0, 1.0),
        ("Bank_Planter", (-1180, -1250, -35), 0, 1.0),
        ("Bank_Planter", (1180, -1250, -35), 0, 1.0),
        ("Bank_Sign", (0, 1730, 290), 0, 1.0),
    ]


def remove_previous_kit_actors():
    removed = 0
    for actor in unreal.EditorLevelLibrary.get_all_level_actors():
        actor_tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if TAG in actor_tags:
            if unreal.EditorLevelLibrary.destroy_actor(actor):
                removed += 1
    return removed


def spawn_assembled_props():
    removed = remove_previous_kit_actors()
    spawned = 0

    for asset_name, location, yaw, scale in placement_specs():
        asset_path = DESTINATION + "/" + asset_name + "." + asset_name
        mesh = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not mesh:
            unreal.log_error("Could not load bank prop mesh: " + asset_path)
            continue

        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(location[0], location[1], location[2]),
            unreal.Rotator(0.0, float(yaw), 0.0),
        )
        if not actor:
            unreal.log_error("Could not spawn bank prop actor: " + asset_name)
            continue

        component = actor.static_mesh_component
        component.set_static_mesh(mesh)
        # Keep collision in the existing C++ blockout; these are visual replacements/details.
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
        actor_tags = [unreal.Name(TAG)]
        special_tag = {
            "Bank_VaultDoor": "BTA_VaultDoor",
            "Bank_StaffDoor": "BTA_StaffDoor",
            "Bank_CashPile": "BTA_CashPile",
        }.get(asset_name)
        if special_tag:
            actor_tags.append(unreal.Name(special_tag))
        actor.set_editor_property("tags", actor_tags)
        actor.set_actor_label("BTA_" + asset_name + "_" + str(spawned + 1))
        spawned += 1

    unreal.EditorLevelLibrary.save_current_level()
    unreal.log("Bank prop pass complete. Removed old actors: " + str(removed))
    unreal.log("Placed assembled bank prop actors: " + str(spawned))
    return spawned


import_assembled_props()
spawn_assembled_props()
