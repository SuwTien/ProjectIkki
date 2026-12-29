"""Ajoute le décor à /Game/Maps/Archipel : aiguilles, arches, épave (acteurs à déplacer) et arbres (outil Feuillage de l'éditeur).
Une seule fois : refuse si le décor est déjà posé. Ne touche à rien d'autre dans le niveau. Formes : decor/*.glb, places : decor/places.json.

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/poser_decor.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
"""
import json
import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from ikki_materiaux import NOISE, custom, finish, mel, new_material, node

LEVEL = "/Game/Maps/Archipel"
DECOR = "/Game/Maps/Decor"
# Au-delà, un arbre n'est plus dessiné (cm) : il ferait moins de deux pixels.
TREE_DISTANCE = 450000

# Roche : couches, herbe sur le dessus, pied sombre et mouillé.
ROCK = NOISE + """
float3 p = LWCToFloat(P) / 100.0;
float n = T.Fbm(p.xy / 60.0) - 0.5, d = T.Fbm((p.xy + p.z * 0.7) / 7.0) - 0.5;
float strata = 0.6 * T.Value(float2(p.z / 11.0 + n * 2, 1.5)) + 0.4 * T.Value(float2(p.z / 3.7 + n * 2, 8.5));
float3 c = lerp(T.Rgb(222, 202, 166), T.Rgb(148, 120, 94), strata * 0.85) * (1 + d * 0.45);
float3 grass = lerp(T.Rgb(125, 187, 82), T.Rgb(84, 150, 64), saturate(n * 2 + 0.5)) * (1 + d * 0.4);
c = lerp(c, grass, smoothstep(0.62, 0.8, N.z + d * 0.3) * smoothstep(14, 26, p.z));
return c * lerp(0.45, 1.0, smoothstep(1.0, 6.0, p.z + d * 5));
"""

# Tôle rouillée, algues au ras de l'eau.
RUST = NOISE + """
float3 p = LWCToFloat(P) / 100.0;
float n = T.Fbm((p.xy + p.z * 0.6) / 22.0), d = T.Fbm(float2(p.x + p.y, p.z * 0.35) / 4.0);
float3 c = lerp(T.Rgb(96, 100, 104), T.Rgb(150, 84, 48), smoothstep(0.35, 0.6, n));
c = lerp(c, T.Rgb(84, 48, 34), smoothstep(0.45, 0.75, d) * 0.7);
return lerp(T.Rgb(52, 74, 48), c, smoothstep(2, 9, p.z + n * 6));
"""

# Feuillage : couleur de la forme, un peu différente pour chaque arbre et par grandes zones.
LEAVES = NOISE + """
float3 p = LWCToFloat(P) / 100.0;
return Tint.rgb * (0.95 + 0.6 * Id) * (0.8 + 0.4 * T.Fbm(p.xy / 180.0)) * lerp(float3(1, 1, 1), float3(1.35, 1.05, 0.8), Id * Id);
"""


def surface(name, code, extra=None):
    m = new_material(name, DECOR)
    inputs = {"P": node(m, unreal.MaterialExpressionWorldPosition, -800, 0)}
    inputs.update(extra(m) if extra else {"N": node(m, unreal.MaterialExpressionVertexNormalWS, -800, 150)})
    color = custom(m, code, inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 200, r=0.92), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 260, r=0.1), "", unreal.MaterialProperty.MP_SPECULAR)
    if name == "M_Feuillage":
        mel.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    return finish(m)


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


def plant(world, relief, mesh, spots):
    """Plante une espèce avec l'outil Feuillage, à la hauteur réelle du sol."""
    name = "FT_" + mesh.get_name()
    kind = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DECOR, unreal.FoliageType_InstancedStaticMesh, unreal.FoliageType_InstancedStaticMeshFactory())
    kind.set_editor_property("mesh", mesh)
    kind.set_editor_property("cull_distance", unreal.Int32Interval(min=int(TREE_DISTANCE * 0.8), max=TREE_DISTANCE))
    body = kind.get_editor_property("body_instance")
    body.set_editor_property("collision_profile_name", "NoCollision")
    kind.set_editor_property("body_instance", body)
    unreal.EditorAssetLibrary.save_loaded_asset(kind)
    transforms = []
    for x, y, scale, yaw in spots:
        hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x * 100, y * 100, 300000), unreal.Vector(x * 100, y * 100, -1000),
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
        info = hit.to_tuple() if hit else None
        actor = info[9] if info else None
        if actor == relief and info[4].z > 300:  # Sur le sol seulement : ni mer, ni rocher, ni pad.
            transforms.append(unreal.Transform(info[4], unreal.Rotator(yaw=yaw), unreal.Vector(scale, scale, scale)))
    unreal.InstancedFoliageActor.add_instances(world, kind, transforms)
    unreal.log("DECOR : {} {} sur {}".format(len(transforms), mesh.get_name(), len(spots)))


def main():
    if unreal.EditorAssetLibrary.does_directory_exist(DECOR):
        unreal.log_error("DECOR : déjà posé, rien n'est touché.")
        return
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    levels.load_level(LEVEL)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    relief = next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a, unreal.Landscape))
    with open(os.path.join(HERE, "decor", "places.json")) as file:
        places = json.load(file)

    rock, rust = surface("M_Roche", ROCK), surface("M_Epave", RUST)
    leaves = surface("M_Feuillage", LEAVES, lambda m: {
        "Tint": node(m, unreal.MaterialExpressionVertexColor, -800, 150),
        "Id": node(m, unreal.MaterialExpressionPerInstanceRandom, -800, 300),
    })

    # Les arbres d'abord : les rochers ne gênent pas la mesure du sol.
    for name, spots in places["arbres"].items():
        plant(world, relief, import_shape(name, leaves, False), spots)
    needles = [import_shape("Aiguille_%d" % i, rock, True) for i in range(1, 5)]
    for i, (x, y, width, tall, yaw, form) in enumerate(places["aiguilles"], 1):
        place(needles[form - 1], x, y, (width, width, tall), yaw, "Aiguille_%02d" % i, "Decor/Aiguilles")
    arches = [import_shape("Arche_%d" % i, rock, True) for i in (1, 2)]
    for i, (x, y, size, yaw, form) in enumerate(places["arches"], 1):
        place(arches[form - 1], x, y, (size, size, size), yaw, "Arche_%d" % i, "Decor/Arches")
    x, y, yaw = places["epave"]
    place(import_shape("Epave", rust, True), x, y, (1, 1, 1), yaw, "Epave", "Decor", z=-4, pitch=2.5, roll=7)

    levels.save_current_level()
    unreal.log("DECOR : posé")


main()
