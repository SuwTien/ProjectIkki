"""Vaisseaux des mobs, du pack « Ultimate Spaceships » de Quaternius (CC0, voir CREDITS.md) : lus par monter_avions.py.

Le pack se décompresse dans import/mobs/quaternius/. Ces vaisseaux n'ont pas d'animation : la flamme des réacteurs
est ajoutée ici, comme un cône lumineux dans le modèle, sans rien coûter au code du jeu.
"""
import os

import bpy
from mathutils import Matrix

PACK = "mobs/quaternius/Ultimate Spaceships - May 2021"
FLAME_LENGTH = 3.5  # En rayons du réacteur.
ORANGE = (1.0, 0.35, 0.06)
BLUE = (0.15, 0.45, 1.0)
RED = (1.0, 0.08, 0.04)

# Nom du fichier : (vaisseau du pack, texture, couleur des flammes, réacteurs).
# Un réacteur = place de sa sortie dans le modèle d'origine (droite, arrière, haut), puis demi-largeur et demi-hauteur.
# Un réacteur à droite est recopié à gauche.
QUATERNIUS = {
    "mob_bob": ("Bob", "Bob_Orange", ORANGE, [(0.92, 1.33, 0.0, 0.4, 0.4)]),
    "mob_spitfire": ("Spitfire", "Spitfire_Red", BLUE, [(4.5, 1.96, 0.14, 0.33, 0.33), (4.5, 1.96, -1.27, 0.33, 0.33), (0.0, 2.63, -0.17, 0.45, 0.35)]),
    "mob_imperial": ("Imperial", "Imperial_Red", RED, [(0.0, 5.76, -0.05, 1.0, 0.8), (3.13, 6.27, -0.08, 0.36, 0.7)]),
}


def add_flame(material, place):
    x, y, z, half_width, half_height = place
    length = FLAME_LENGTH * (half_width + half_height) / 2
    # Pointe vers l'arrière (+Y), base dans le réacteur.
    bpy.ops.mesh.primitive_cone_add(vertices=12, radius1=1.0, radius2=0.0, depth=1.0)
    flame = bpy.context.view_layer.objects.active
    flame.data.transform(Matrix.Translation((x, y + length / 2, z)) @ Matrix.Diagonal((half_width, length, half_height, 1.0)) @ Matrix.Rotation(-1.5707963267948966, 4, "X"))
    flame.data.materials.append(material)
    return flame


def make_material(name):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    return material, material.node_tree.nodes["Principled BSDF"]


def load_ship(folder, name):
    """Importe le vaisseau, lui met sa texture et ses flammes ; rend ses pièces."""
    ship, texture, color, engines = QUATERNIUS[name]
    base = os.path.join(os.path.abspath(folder), PACK, ship)
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(base, "FBX", ship + ".fbx"))
    parts = [o for o in bpy.context.scene.objects if o not in before and o.type == "MESH"]

    paint, shader = make_material(name)
    image = paint.node_tree.nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(os.path.join(base, "Textures", texture + ".png"))
    paint.node_tree.links.new(image.outputs["Color"], shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = 0.6
    for part in parts:
        part.data.materials.clear()
        part.data.materials.append(paint)

    fire, shader = make_material(name + "_flamme")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Emission Color"].default_value = (*color, 1.0)
    shader.inputs["Emission Strength"].default_value = 8.0
    for x, *rest in engines:
        for side in ((x, -x) if x else (x,)):
            parts.append(add_flame(fire, (side, *rest)))
    return parts
