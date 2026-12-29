"""Collision des arbres de /Game/Maps/Archipel : le tronc arrête les avions, le feuillage se traverse.
Se relance sans risque : ne déplace, n'ajoute et n'efface aucun arbre. Pour revenir aux arbres traversables : SOLID = False, puis relancer.

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/troncs.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
"""
import unreal

SOLID = True
# Axe du tronc (x, z en mètres, du pied au sommet) et rayon : mêmes mesures que dans decor_formes.mjs.
# Arbre rond et sapin : l'axe continue un peu dans le feuillage, sinon seul un vol à ras du sol toucherait le tronc.
TRUNKS = {
    "Arbre_Rond": (0.6, [(0, 0), (0, 8)]),
    "Sapin": (0.5, [(0, 0), (0, 12)]),
    "Palmier": (0.42, [(0, 0), (0.8, 5), (2.4, 10), (4.6, 14)]),
}


def main():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    levels.load_level("/Game/Maps/Archipel")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for name, (radius, axis) in TRUNKS.items():
        kind = unreal.load_asset("/Game/Maps/Decor/FT_" + name)
        points = [unreal.Vector(x * 100, 0, z * 100) for x, z in axis] if SOLID else []
        count = unreal.IkkiTreeCollision.set_trunk(world, kind, points, radius * 100)
        unreal.EditorAssetLibrary.save_loaded_asset(kind.get_editor_property("mesh"))
        unreal.EditorAssetLibrary.save_loaded_asset(kind)
        unreal.log("TRONCS : {} {}".format(count, name))
    levels.save_current_level()


main()
