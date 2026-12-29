"""Importe import/montes/*.glb dans Content/Avions (un seul mesh par avion : /Game/Avions/<nom>/StaticMeshes/<nom>).

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe <projet>/ProjectIkki.uproject -run=pythonscript -script=<projet>/Outils/Avions/importer_avions.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities

Pour n'importer que certains avions : -script="<projet>/Outils/Avions/importer_avions.py support"
"""
import glob
import os
import sys

import unreal


def light_flame(flame):
    """Le matériau glTF d'Unreal ignore EmissiveStrength : l'intensité passe dans la couleur émise, sinon la flamme ne brille pas."""
    library = unreal.MaterialEditingLibrary
    strength = library.get_material_instance_scalar_parameter_value(flame, "EmissiveStrength")
    color = library.get_material_instance_vector_parameter_value(flame, "EmissiveFactor")
    library.set_material_instance_vector_parameter_value(flame, "EmissiveFactor", unreal.LinearColor(color.r * strength, color.g * strength, color.b * strength, 1.0))
    library.set_material_instance_scalar_parameter_value(flame, "EmissiveStrength", 1.0)
    unreal.log("FLAMME {} {}".format(flame.get_name(), library.get_material_instance_vector_parameter_value(flame, "EmissiveFactor")))


folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "import", "montes")
for path in sorted(glob.glob(os.path.join(folder, "*.glb"))):
    name = os.path.splitext(os.path.basename(path))[0]
    if sys.argv[1:] and name not in sys.argv[1:]:
        continue
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = "/Game/Avions"
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    flame = "/Game/Avions/{0}/Materials/{0}_flamme".format(name)  # Vaisseaux des mobs (quaternius.py).
    if unreal.EditorAssetLibrary.does_asset_exist(flame):
        light_flame(unreal.load_asset(flame))
    unreal.EditorAssetLibrary.save_directory("/Game/Avions/" + name, False, True)
    for asset in unreal.EditorAssetLibrary.list_assets("/Game/Avions/" + name):
        loaded = unreal.load_asset(asset)
        bounds = loaded.get_bounds().box_extent if isinstance(loaded, unreal.StaticMesh) else ""
        unreal.log("AVION {} {} {}".format(asset, type(loaded).__name__, bounds))
