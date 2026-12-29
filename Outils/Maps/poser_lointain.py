"""Ajoute à /Game/Maps/Archipel les montagnes au-delà du bord : un décor sans collision, avec ses arbres (outil Feuillage).
Une seule fois : si elles sont déjà là, refait seulement leur matière (sol et brume). Forme et arbres : decor/Lointain.glb et decor/lointain.json (archipel_lointain.mjs).

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/poser_lointain.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
"""
import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creer_archipel import GROUND
from ikki_decor import DECOR, HERE, LEVEL, import_shape, place
from ikki_materiaux import MIST, NOISE, custom, finish, mel, new_material, node

MATERIAL = "M_Lointain"


def far_ground():
    """Le sol de la map, qui se perd dans la brume avec la distance."""
    if unreal.EditorAssetLibrary.does_asset_exist(DECOR + "/" + MATERIAL):
        m = unreal.load_asset(DECOR + "/" + MATERIAL)
        mel.delete_all_material_expressions(m)
    else:
        m = new_material(MATERIAL, DECOR)
    inputs = {
        "P": node(m, unreal.MaterialExpressionWorldPosition, -800, 0),
        "N": node(m, unreal.MaterialExpressionPixelNormalWS, -800, 150),
        "PixelD": node(m, unreal.MaterialExpressionPixelDepth, -800, 300),
    }
    color = custom(m, GROUND.replace("return c;", "return c * (1 - Mist.At(p));").replace(NOISE, NOISE + MIST), inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    glow = custom(m, NOISE + MIST + "return Mist.Color() * Mist.At(LWCToFloat(P) / 100.0);", {"P": inputs["P"]}, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 200, r=1.0), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 260, r=0.0), "", unreal.MaterialProperty.MP_SPECULAR)
    return finish(m)


def import_far(ground):
    """Tous les triangles, sans Nanite : sa version allégée ne garderait pas le bord, d'où des fentes au raccord."""
    mesh = import_shape("Lointain", ground, False)
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).set_nanite_settings(mesh, nanite, True)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    return mesh


def main():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    levels.load_level(LEVEL)
    ground = far_ground()
    if any(a.get_actor_label() == "Lointain" for a in actors.get_all_level_actors()):
        unreal.log("LOINTAIN : déjà posé, matière refaite")
        return
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

    mesh = import_far(ground)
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


if __name__ == "__main__":
    main()
