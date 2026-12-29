"""Fabrique /Game/Effets/M_Flamme, la flamme des réacteurs (UIkkiEngineFlameComponent) : lumineuse, additive, plus forte à la sortie.

J:\\UNREAL\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Avions/materiau_flamme.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
"""
import os
import sys

import unreal

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Maps"))
from ikki_materiaux import custom, mel, node, open_material

# P = place dans le cône, de -50 (sortie du réacteur) à +50 (pointe). Cœur plus clair près de la sortie, léger vacillement.
# Bords fondus (N, V : normale et direction de la caméra) ; le disque de la sortie, vu de derrière, est atténué pour ne pas éblouir.
FLAME = """
float along = saturate((P.z + 50) / 100);
float fade = pow(1 - along, 1.6);
float flicker = 0.92 + 0.08 * sin(Time * 47 + along * 9);
float soft = P.z < -49.5 ? 0.45 : pow(abs(dot(normalize(N), normalize(V))), 1.5);
return (Color.rgb * 3 + 0.5 * pow(1 - along, 6)) * fade * soft * flicker;
"""

material = open_material("M_Flamme", "/Game/Effets")
material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
material.set_editor_property("two_sided", True)
material.set_editor_property("used_with_instanced_static_meshes", True)
color = node(material, unreal.MaterialExpressionVectorParameter, -800, 0, parameter_name="Color", default_value=unreal.LinearColor(0.15, 0.45, 1.0, 1.0))
place = node(material, unreal.MaterialExpressionLocalPosition, -800, 200)
time = node(material, unreal.MaterialExpressionTime, -800, 400)
normal = node(material, unreal.MaterialExpressionVertexNormalWS, -800, 600)
view = node(material, unreal.MaterialExpressionCameraVectorWS, -800, 800)
glow = custom(material, FLAME, {"Color": color, "P": place, "Time": time, "N": normal, "V": view}, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(material)
unreal.EditorAssetLibrary.save_loaded_asset(material)
unreal.log("FLAMME " + material.get_path_name())
