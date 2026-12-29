import os
import re
import shutil
import unreal

# Split the grouped OBJ source kit into separate centered OBJ files before import.
# This keeps every prop as its own editable Static Mesh in the Unreal Content Browser.
script_dir = os.path.dirname(os.path.abspath(__file__))
asset_dir = os.path.abspath(os.path.join(script_dir, "..", "..", "ArtSource"))
obj_source = os.path.join(asset_dir, "BankPropsPack.obj")
mtl_source = os.path.join(asset_dir, "BankPropsPack.mtl")
destination = "/Game/Environment/BankProps"

stage_dir = os.path.join(unreal.Paths.project_saved_dir(), "BankPropsImportSource")
if os.path.isdir(stage_dir):
    shutil.rmtree(stage_dir)
os.makedirs(stage_dir, exist_ok=True)


def safe_asset_name(value, fallback_index):
    value = re.sub(r"[^A-Za-z0-9_]+", "_", value.strip())
    value = value.strip("_")
    return value or ("BankProp_" + str(fallback_index))


def split_obj_objects(source_path, output_dir):
    with open(source_path, "r", encoding="utf-8") as source_file:
        lines = source_file.readlines()

    groups = []
    current = None
    global_vertex_index = 0

    for raw_line in lines:
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue

        if line.startswith("o "):
            if current is not None:
                groups.append(current)
            current = {
                "name": line[2:].strip(),
                "material": None,
                "start_index": global_vertex_index + 1,
                "vertices": [],
                "faces": []
            }
        elif line.startswith("usemtl "):
            if current is not None:
                current["material"] = line[7:].strip()
        elif line.startswith("v "):
            if current is None:
                raise RuntimeError("OBJ vertex found before an object declaration.")
            values = [float(value) for value in line[2:].split()[:3]]
            if len(values) != 3:
                raise RuntimeError("Invalid OBJ vertex: " + line)
            current["vertices"].append(values)
            global_vertex_index += 1
        elif line.startswith("f "):
            if current is None:
                raise RuntimeError("OBJ face found before an object declaration.")
            face_indices = []
            for token in line[2:].split():
                vertex_token = token.split("/")[0]
                face_indices.append(int(vertex_token))
            current["faces"].append(face_indices)

    if current is not None:
        groups.append(current)

    output_files = []
    for index, group in enumerate(groups, start=1):
        vertices = group["vertices"]
        if not vertices or not group["faces"]:
            unreal.log_warning("Skipping empty OBJ group: " + group["name"])
            continue

        start = group["start_index"]
        mins = [min(vertex[axis] for vertex in vertices) for axis in range(3)]
        maxs = [max(vertex[axis] for vertex in vertices) for axis in range(3)]
        center = [(mins[axis] + maxs[axis]) * 0.5 for axis in range(3)]

        asset_name = safe_asset_name(group["name"], index)
        output_path = os.path.join(output_dir, asset_name + ".obj")

        with open(output_path, "w", encoding="utf-8") as output_file:
            output_file.write("# Centered source mesh generated from BankPropsPack.obj\\n")
            output_file.write("mtllib BankPropsPack.mtl\\n")
            output_file.write("o " + asset_name + "\\n")
            output_file.write("usemtl " + (group["material"] or "wood") + "\\n")

            for vertex in vertices:
                local = [vertex[axis] - center[axis] for axis in range(3)]
                output_file.write("v {:.6f} {:.6f} {:.6f}\\n".format(*local))

            for face in group["faces"]:
                local_indices = [vertex_index - start + 1 for vertex_index in face]
                if any(vertex_index < 1 or vertex_index > len(vertices) for vertex_index in local_indices):
                    raise RuntimeError("OBJ face index outside object bounds: " + asset_name)
                output_file.write("f " + " ".join(str(value) for value in local_indices) + "\\n")

        output_files.append(output_path)

    return output_files


if not os.path.isfile(obj_source) or not os.path.isfile(mtl_source):
    unreal.log_error("Bank OBJ source kit or MTL file is missing from: " + asset_dir)
else:
    shutil.copyfile(mtl_source, os.path.join(stage_dir, "BankPropsPack.mtl"))
    split_files = split_obj_objects(obj_source, stage_dir)

    tasks = []
    for source_path in split_files:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source_path)
        task.set_editor_property("destination_path", destination)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        task.set_editor_property("replace_existing", True)
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    imported_count = sum(
        len(task.get_editor_property("imported_object_paths") or [])
        for task in tasks
    )
    unreal.log("Split " + str(len(split_files)) + " bank prop OBJ groups.")
    unreal.log("Imported " + str(imported_count) + " assets into " + destination)
    unreal.log("Temporary centered OBJ sources: " + stage_dir)
