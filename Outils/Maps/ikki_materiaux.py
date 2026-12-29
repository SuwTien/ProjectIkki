"""Aides partagées par les scripts d'Outils/Maps pour fabriquer des matériaux (nœuds, code HLSL, bruit)."""
import unreal

mel = unreal.MaterialEditingLibrary

# Bruit partagé par les matériaux (une structure, car un nœud Custom ne contient qu'un corps de fonction).
NOISE = """
struct FIkkiNoise {
 float Hash(float2 p) { p = frac(p * float2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
 float Value(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
  return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + float2(1, 1)), f.x), f.y); }
 float Fbm(float2 p) { return 0.5 * Value(p) + 0.3 * Value(p * 2.03 + 7.1) + 0.2 * Value(p * 4.12 + 3.7); }
 float3 Rgb(float r, float g, float b) { return pow(float3(r, g, b) / 255.0, 2.2); }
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


def custom(material, code, inputs, output):
    """Nœud Custom : inputs = {nom: expression}."""
    expression = node(material, unreal.MaterialExpressionCustom, -400, 0, code=code, output_type=output)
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


def finish(material):
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material
