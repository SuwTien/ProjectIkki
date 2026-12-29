"""Aides partagées par les scripts d'Outils/Maps pour fabriquer des matériaux (nœuds, code HLSL, bruit)."""
import os

import unreal

TEXTURES = "/Game/Maps/Textures"
mel = unreal.MaterialEditingLibrary

# Bruit partagé par les matériaux (une structure, car un nœud Custom ne contient qu'un corps de fonction).
NOISE = """
struct FIkkiNoise {
 float Hash(float2 p) { p = frac(p * float2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
 float Value(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
  return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + float2(1, 1)), f.x), f.y); }
 float Fbm(float2 p) { return 0.5 * Value(p) + 0.3 * Value(p * 2.03 + 7.1) + 0.2 * Value(p * 4.12 + 3.7); }
 float3 Rgb(float r, float g, float b) { return pow(float3(r, g, b) / 255.0, float3(2.2, 2.2, 2.2)); }
} T;
"""

# Brume derrière la limite ouest de l'archipel, la même pour la montagne lointaine et la mer (à ajouter après NOISE).
# De 0 (rien) à 1 (tout est caché) ; p en mètres. Les sommets en sortent plus tard que les vallées.
MIST = """
struct FIkkiMist {
 float At(float3 p) {
  float away = length(max(abs(p.xy) - 5000, 0)) + 1100 * (T.Fbm(p.xy / 1300.0) - 0.5) * smoothstep(0, 900, length(max(abs(p.xy) - 5000, 0)));
  return smoothstep(250, 3300, away - 1.3 * max(p.z, 0)) * (1 - smoothstep(-2600, 600, p.x)); }
 float3 Color() { return float3(0.42, 0.60, 0.78) * 1.0; }
} Mist;
"""


def node(material, cls, x, y, **props):
    expression = mel.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def custom(material, code, inputs, output, extra=()):
    """Nœud Custom : inputs = {nom: expression} ; extra = noms de sorties float3 en plus, à remplir dans le code."""
    expression = node(material, unreal.MaterialExpressionCustom, -400, 0, code=code, output_type=output)
    outputs = []
    for name in extra:
        out = unreal.CustomOutput()
        out.set_editor_property("output_name", name)
        out.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        outputs.append(out)
    expression.set_editor_property("additional_outputs", outputs)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    expression.set_editor_property("inputs", pins)
    for name, source in inputs.items():
        mel.connect_material_expressions(source, "", expression, name)
    return expression


def new_material(name, folder):
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())


def open_material(name, folder):
    """Le matériau vidé s'il existe (tout ce qui l'utilise le garde), sinon un nouveau."""
    path = folder + "/" + name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        return new_material(name, folder)
    material = unreal.load_asset(path)
    mel.delete_all_material_expressions(material)
    return material


def texture(name):
    """Texture du décor, importée depuis textures/ la première fois. _C = couleur, _N = relief, sinon des données."""
    path = TEXTURES + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "textures")
    task = unreal.AssetImportTask()
    task.filename = next(os.path.join(folder, f) for f in os.listdir(folder) if os.path.splitext(f)[0] == name)
    task.destination_path = TEXTURES
    task.automated, task.replace_existing = True, True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    image = unreal.load_asset(path)
    image.set_editor_property("srgb", name.endswith("_C"))
    image.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT if name.endswith("_C")
                              else unreal.TextureCompressionSettings.TC_NORMALMAP if name.endswith("_N") else unreal.TextureCompressionSettings.TC_BC7)
    unreal.EditorAssetLibrary.save_loaded_asset(image)
    return image


def texture_input(material, name, x, y):
    """Nœud qui donne une texture à un nœud Custom (dans le code : Nom et NomSampler)."""
    kinds = {"C": unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, "N": unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL}
    return node(material, unreal.MaterialExpressionTextureObject, x, y, texture=texture(name),
                sampler_type=kinds.get(name.split("_")[-1], unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))


def finish(material):
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material
