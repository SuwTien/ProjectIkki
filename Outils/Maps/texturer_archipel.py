"""Donne à /Game/Maps/Archipel ses textures de sol et de roche, et ses nuages. Se relance sans risque : refait seulement les matériaux.
Ne touche ni au relief, ni au décor, ni aux arbres.

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/texturer_archipel.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
"""
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creer_archipel import FOLDER, make_sea
from ikki_ciel import add_clouds
from ikki_decor import DECOR, LEVEL
from ikki_sol import make_ground, make_rock


def main():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    levels.load_level(LEVEL)
    make_ground("M_ArchipelSol", FOLDER)
    make_ground("M_Lointain", DECOR, True)
    make_rock(DECOR)
    sun = next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a, unreal.DirectionalLight))
    make_sea(sun.get_actor_forward_vector() * -1.0)
    add_clouds()
    levels.save_current_level()
    unreal.log("TEXTURES : posées")


if __name__ == "__main__":
    main()
