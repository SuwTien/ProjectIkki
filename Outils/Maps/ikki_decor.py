"""Aides partagées par les scripts d'Outils/Maps qui posent du décor (import des formes, acteurs)."""
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
LEVEL = "/Game/Maps/Archipel"
DECOR = "/Game/Maps/Decor"


def import_shape(name, material, solid):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(HERE, "decor", name + ".glb")
    task.destination_path = DECOR
    task.automated, task.replace_existing, task.save = True, True, True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    found = [a for a in unreal.EditorAssetLibrary.list_assets(DECOR, True) if a.split(".")[-1] == name]
    mesh = next(m for m in map(unreal.load_asset, found) if isinstance(m, unreal.StaticMesh))
    mesh.set_material(0, material)
    body = mesh.get_editor_property("body_setup")
    # Rochers et épave : on se cogne à leur vraie forme. Arbres : on passe à travers.
    body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if solid else unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    return mesh


def place(mesh, x, y, scale, yaw, label, folder, z=0.0, pitch=0.0, roll=0.0):
    """x, y en mètres ; scale = (x, y, z)."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actors.spawn_actor_from_object(mesh, unreal.Vector(x * 100, y * 100, z * 100), unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll))
    actor.set_actor_scale3d(unreal.Vector(*scale))
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    actor.static_mesh_component.set_collision_profile_name("BlockAll")
