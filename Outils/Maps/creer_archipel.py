"""Crée la PREMIÈRE version du niveau /Game/Maps/Archipel (relief, matériaux, mer, lumière). Refuse si le niveau existe déjà :
après, on le modifie dans l'éditeur. Les portails et le pad viennent de Data/Portails.csv et Data/Pads.csv.

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/creer_archipel.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen

Repères : 1 unité = 1 cm, X = est, Y = sud, mer à Z = 0.
"""
import os

import unreal

FOLDER = "/Game/Maps"
LEVEL = FOLDER + "/Archipel"
COUNT, SIDE, SCALE_Z = 1009, 1000000.0, 500.0

mel = unreal.MaterialEditingLibrary

# Bruit partagé par les deux matériaux (une structure, car un nœud Custom ne contient qu'un corps de fonction).
NOISE = """
struct FIkkiNoise {
 float Hash(float2 p) { p = frac(p * float2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
 float Value(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
  return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + float2(1, 1)), f.x), f.y); }
 float Fbm(float2 p) { return 0.5 * Value(p) + 0.3 * Value(p * 2.03 + 7.1) + 0.2 * Value(p * 4.12 + 3.7); }
 float3 Rgb(float r, float g, float b) { return pow(float3(r, g, b) / 255.0, 2.2); }
} T;
"""

# Sol : la couleur suit la hauteur et la pente, donc elle s'adapte toute seule quand on sculpte.
GROUND = NOISE + """
float3 p = LWCToFloat(P) / 100.0;
float h = p.z, slope = sqrt(saturate(1 - N.z * N.z)) / max(N.z, 0.05);
float n = T.Fbm(p.xy / 160.0) - 0.5, d = T.Fbm(p.xy / 14.0) - 0.5;
d += (T.Fbm(p.xy / 3.5) - 0.5) * 1.3 * saturate(1 - PixelD / 40000.0); // Grain fin, de près seulement : de loin il scintillerait.
float3 c = lerp(T.Rgb(125, 187, 82), T.Rgb(84, 150, 64), smoothstep(-0.2, 0.2, n));
c = lerp(c, T.Rgb(169, 189, 92), smoothstep(150, 420, h) * 0.7) * (1 + d * 0.35);
float strata = 0.6 * T.Value(float2(h / 13.0 + n * 3, 1.5)) + 0.4 * T.Value(float2(h / 4.5 + n * 3, 8.5)); // Couches d'épaisseur inégale.
float3 rock = lerp(T.Rgb(217, 199, 166), T.Rgb(150, 125, 100), strata * 0.8) * (1 + d * 0.3);
float cliff = smoothstep(0.55, 0.95, slope + d * 0.3);
float center = length(p.xy - float2(900, -3050)), volcano = 1 - smoothstep(1450, 1650, center);
float3 lava = T.Rgb(76, 65, 70) * (1 + d * 0.5);
c = lerp(c, lava, volcano * max(smoothstep(300, 620, h + n * 320), 1 - smoothstep(950, 1150, center + n * 150))); // Le cratère et sa brèche restent en lave.
c = lerp(c, lerp(rock, T.Rgb(110, 88, 80), volcano), cliff);
c = lerp(c, T.Rgb(224, 219, 208), (1 - volcano) * (1 - step(-2500, p.x)) * smoothstep(560, 720, h + n * 240) * 0.8);
c = lerp(T.Rgb(241, 220, 164) * (1 + d * 0.12), c, smoothstep(9, 15, h + n * 10));
c *= lerp(0.8, 1.0, smoothstep(0.0, 2.5, h));
return c;
"""

# Mer : couleur selon la profondeur, petites vagues, reflet du ciel et du soleil, écume au bord. Une seule passe, sans éclairage.
SEA = NOISE + """
float3 p = LWCToFloat(P), cam = LWCToFloat(C);
float bottom = cam.z + (p.z - cam.z) * SceneD / max(PixelD, 1.0);
float depth = max((p.z - bottom) / 100.0, 0.0), dist = length(cam - p) / 100.0;
float2 q = p.xy / 100.0;
float3 c = lerp(T.Rgb(120, 222, 205), T.Rgb(28, 160, 184), smoothstep(0, 16, depth));
c = lerp(c, T.Rgb(10, 94, 153), smoothstep(12, 55, depth)) * (0.9 + 0.2 * T.Fbm(q / 420.0));
float calm = 1.0 / (1.0 + dist / 700.0);
float2 a = q / 16.0 + float2(Time * 0.10, Time * 0.06), b = q / 6.0 - float2(Time * 0.13, -Time * 0.09);
float e = 0.12;
float2 g = float2(T.Value(a + float2(e, 0)) - T.Value(a - float2(e, 0)), T.Value(a + float2(0, e)) - T.Value(a - float2(0, e))) * 1.1
 + float2(T.Value(b + float2(e, 0)) - T.Value(b - float2(e, 0)), T.Value(b + float2(0, e)) - T.Value(b - float2(0, e))) * 0.7;
float3 n = normalize(float3(-g * calm, 1)), v = normalize(cam - p), l = normalize(Sun);
float fresnel = 0.02 + 0.4 * pow(1 - saturate(dot(n, v)), 5);
float3 r = reflect(-v, n);
float3 sky = lerp(float3(0.26, 0.52, 0.74), float3(0.04, 0.21, 0.63), pow(saturate(r.z), 0.55));
c = lerp(c, sky, fresnel) + float3(1, 0.85, 0.55) * pow(saturate(dot(r, l)), 180) * 1.2;
float swash = 1.2 * sin(Time * 0.7 + 6.0 * T.Value(q / 60.0));
float foam = 1 - smoothstep(0.0, 2.6, depth + swash * 0.5 + 2.4 * (T.Fbm(q / 9.0) - 0.5));
foam += 0.22 * smoothstep(0.55, 0.85, sin(depth * 1.3 - Time * 0.6 + 5 * T.Fbm(q / 60.0))) * (1 - smoothstep(3, 9, depth));
foam *= 1 - smoothstep(3500, 7000, dist);
c = lerp(c, float3(0.9, 0.97, 0.95), saturate(foam) * 0.85);
return float4(c * Light, saturate(max(0.55 + depth / 9.0, foam)));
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


def new_material(name):
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())


def finish(material):
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def make_ground():
    m = new_material("M_ArchipelSol")
    color = custom(m, GROUND, {
        "P": node(m, unreal.MaterialExpressionWorldPosition, -800, 0),
        "N": node(m, unreal.MaterialExpressionPixelNormalWS, -800, 150),
        "PixelD": node(m, unreal.MaterialExpressionPixelDepth, -800, 300),
    }, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 200, r=0.95), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 260, r=0.1), "", unreal.MaterialProperty.MP_SPECULAR)
    return finish(m)


def make_sea(sun_direction):
    m = new_material("M_ArchipelMer")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("compute_fog_per_pixel", True)  # Un seul très grand plan : la brume par sommet serait fausse.
    sun = node(m, unreal.MaterialExpressionVectorParameter, -800, 450, parameter_name="DirectionSoleil",
               default_value=unreal.LinearColor(sun_direction.x, sun_direction.y, sun_direction.z, 0))
    water = custom(m, SEA, {
        "P": node(m, unreal.MaterialExpressionWorldPosition, -800, 0),
        "C": node(m, unreal.MaterialExpressionCameraPositionWS, -800, 90),
        "SceneD": node(m, unreal.MaterialExpressionSceneDepth, -800, 180),
        "PixelD": node(m, unreal.MaterialExpressionPixelDepth, -800, 270),
        "Time": node(m, unreal.MaterialExpressionTime, -800, 360),
        "Sun": sun,
        "Light": node(m, unreal.MaterialExpressionScalarParameter, -800, 600, parameter_name="Luminosite", default_value=2.4),
    }, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    rgb = node(m, unreal.MaterialExpressionComponentMask, -150, 0, r=True, g=True, b=True, a=False)
    alpha = node(m, unreal.MaterialExpressionComponentMask, -150, 120, r=False, g=False, b=False, a=True)
    mel.connect_material_expressions(water, "", rgb, "")
    mel.connect_material_expressions(water, "", alpha, "")
    mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    return finish(m)


def spawn(cls, location=(0, 0, 0), rotation=(0, 0, 0), label=""):
    """rotation = (tangage, lacet, roulis)."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actors.spawn_actor_from_class(cls, unreal.Vector(*location), unreal.Rotator(pitch=rotation[0], yaw=rotation[1], roll=rotation[2]))
    actor.set_actor_label(label)
    return actor


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
        unreal.log_error("ARCHIPEL : le niveau existe déjà, rien n'est touché.")
        return
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    levels.new_level(LEVEL, False)

    sun_rotation = unreal.Rotator(pitch=-33, yaw=-39, roll=0)
    to_sun = sun_rotation.get_forward_vector() * -1.0
    ground, water = make_ground(), make_sea(to_sun)

    relief = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Outils", "Maps", "archipel.r16")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    landscape = unreal.IkkiMapBuilder.create_landscape(world, relief, COUNT, SIDE, SCALE_Z, ground)
    landscape.set_actor_label("Relief")

    sea = spawn(unreal.IkkiSea, label="Mer")
    sea.get_component_by_class(unreal.StaticMeshComponent).set_material(0, water)

    sun = spawn(unreal.DirectionalLight, (0, 0, 200000), (-33, -39, 0), "Soleil").get_component_by_class(unreal.DirectionalLightComponent)
    sun.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun.set_editor_property("intensity", 10.0)
    sun.set_editor_property("light_color", unreal.Color(r=255, g=240, b=214, a=255))
    sun.set_editor_property("atmosphere_sun_light", True)
    sun.set_editor_property("dynamic_shadow_distance_movable_light", 300000.0)
    air = spawn(unreal.SkyAtmosphere, label="Ciel").get_component_by_class(unreal.SkyAtmosphereComponent)
    air.set_editor_property("sky_luminance_factor", unreal.LinearColor(1.7, 2.0, 2.4, 1.0))  # Ciel plus clair et plus bleu.
    sky = spawn(unreal.SkyLight, (0, 0, 50000), label="Lumiere du ciel").get_component_by_class(unreal.SkyLightComponent)
    sky.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.set_editor_property("real_time_capture", True)
    fog = spawn(unreal.ExponentialHeightFog, label="Brume").get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog.set_editor_property("fog_density", 0.0035)
    fog.set_editor_property("fog_height_falloff", 0.05)
    fog.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.45, 0.68, 0.95, 1.0))  # Noire par défaut : bande sombre à l'horizon.

    # Départ quand on lance Play directement dans ce niveau : derrière la plage, face à la mer.
    spawn(unreal.PlayerStart, (-360000, 30000, 12000), label="Depart")

    levels.save_current_level()
    unreal.log("ARCHIPEL : niveau créé")


main()
