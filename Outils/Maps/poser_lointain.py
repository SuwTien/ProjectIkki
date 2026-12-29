"""Ajoute à /Game/Maps/Archipel les montagnes au-delà du bord : un décor sans collision, avec ses arbres (outil Feuillage).
Une seule fois : refuse si elles sont déjà là. Forme et arbres : decor/Lointain.glb et decor/lointain.json (archipel_lointain.mjs).

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/poser_lointain.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
"""
import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ikki_decor import DECOR, HERE, LEVEL, import_shape, place


def main():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    levels.load_level(LEVEL)
    if any(a.get_actor_label() == "Lointain" for a in actors.get_all_level_actors()):
        unreal.log_error("LOINTAIN : déjà posé, rien n'est touché.")
        return
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

    # Même matériau que le sol de la map : la couleur se raccorde toute seule.
    mesh = import_shape("Lointain", unreal.load_asset("/Game/Maps/M_ArchipelSol"), False)
    place(mesh, 0, 0, (1, 1, 1), 0, "Lointain", "Decor")
    far = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "Lointain")
    far.static_mesh_component.set_collision_profile_name("NoCollision")

    with open(os.path.join(HERE, "decor", "lointain.json")) as file:
        for name, spots in json.load(file).items():
            transforms = [unreal.Transform(unreal.Vector(x * 100, y * 100, z * 100), unreal.Rotator(yaw=yaw), unreal.Vector(scale, scale, scale))
                          for x, y, z, scale, yaw in spots]
            unreal.InstancedFoliageActor.add_instances(world, unreal.load_asset(DECOR + "/FT_" + name), transforms)
            unreal.log("LOINTAIN : {} {}".format(len(transforms), name))
    levels.save_current_level()
    unreal.log("LOINTAIN : posé")


main()
