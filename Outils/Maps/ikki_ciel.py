"""Pose les nuages de l'archipel : une grande sphère autour de la map (M_Nuages) et leur ombre sur le soleil (M_OmbreNuages)."""
import unreal

from ikki_decor import DECOR
from ikki_materiaux import custom, finish, mel, node, open_material, texture_input
from ikki_nuages import CLOUD_SHADOW, CLOUD_SKY, COVER

RADIUS = 9000000.0  # 90 km : plus loin que tout, moins loin que le bord de la mer (100 km).


def _inputs(m, to_sun):
    return {
        "P": node(m, unreal.MaterialExpressionWorldPosition, -800, 0),
        "Time": node(m, unreal.MaterialExpressionTime, -800, 100),
        "Cover": node(m, unreal.MaterialExpressionConstant, -800, 200, r=COVER),
        "Sun": node(m, unreal.MaterialExpressionConstant3Vector, -800, 300, constant=unreal.LinearColor(to_sun.x, to_sun.y, to_sun.z, 0)),
        "Noise": texture_input(m, "T_Nuages", -800, 450),
    }


def make_sky(to_sun):
    m = open_material("M_Nuages", DECOR)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("use_translucency_vertex_fog", False)  # À 90 km, la brume du jeu les effacerait ; le code les fond lui-même à l'horizon.
    inputs = _inputs(m, to_sun)
    inputs["C"] = node(m, unreal.MaterialExpressionCameraPositionWS, -800, 650)
    inputs["Light"] = node(m, unreal.MaterialExpressionScalarParameter, -800, 750, parameter_name="Luminosite", default_value=2.4)
    clouds = custom(m, "float2 Pixel = Parameters.SvPosition.xy; float Frame = View.StateFrameIndexMod8;" + CLOUD_SKY, inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    rgb = node(m, unreal.MaterialExpressionComponentMask, -150, 0, r=True, g=True, b=True, a=False)
    alpha = node(m, unreal.MaterialExpressionComponentMask, -150, 120, r=False, g=False, b=False, a=True)
    mel.connect_material_expressions(clouds, "", rgb, "")
    mel.connect_material_expressions(clouds, "", alpha, "")
    mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    return finish(m)


def make_shadow(to_sun):
    m = open_material("M_OmbreNuages", DECOR)
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    light = custom(m, CLOUD_SHADOW, _inputs(m, to_sun), unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    mel.connect_material_property(light, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(m)


def add_clouds():
    """Se relance sans risque : la sphère n'est créée qu'une fois, la direction vient du soleil du niveau."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    everything = actors.get_all_level_actors()
    sun = next(a for a in everything if isinstance(a, unreal.DirectionalLight))
    to_sun = sun.get_actor_forward_vector() * -1.0

    light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    light.set_editor_property("light_function_material", make_shadow(to_sun))
    light.set_editor_property("light_function_fade_distance", 3000000.0)

    sky = next((a for a in everything if a.get_actor_label() == "Nuages"), None)
    if not sky:
        sky = actors.spawn_actor_from_object(unreal.load_asset("/Engine/BasicShapes/Sphere"), unreal.Vector(0, 0, 0))
        sky.set_actor_label("Nuages")
    sky.set_actor_scale3d(unreal.Vector(1, 1, 1) * (RADIUS / 50.0))  # La sphère d'Unreal a un rayon de 50 cm.
    dome = sky.static_mesh_component
    dome.set_material(0, make_sky(to_sun))
    dome.set_collision_profile_name("NoCollision")
    dome.set_editor_property("cast_shadow", False)
    dome.set_editor_property("affect_distance_field_lighting", False)
    dome.set_editor_property("affect_dynamic_indirect_lighting", False)
    dome.set_editor_property("translucency_sort_priority", -100)  # Dessinés avant la mer et les effets.
