"""Vaisseaux des mobs, du pack « Ultimate Spaceships » de Quaternius (CC0, voir CREDITS.md) : lus par monter_avions.py.

Le pack se décompresse dans import/mobs/quaternius/. La place des réacteurs est donnée ici ;
monter_avions.py l'écrit dans Data/Reacteurs.csv, où le jeu lit d'où partent les flammes.
"""
import os

import bpy

PACK = "mobs/quaternius/Ultimate Spaceships - May 2021"
ORANGE, BLUE, RED, PURPLE, GREEN = "FF9A3C", "6CB4FF", "FF4A34", "B478FF", "7CFF8A"

# Nom du fichier : (vaisseau du pack, texture, couleur des flammes, réacteurs).
# Un réacteur = place de sa sortie dans le modèle d'origine (droite, arrière, haut), puis demi-largeur et demi-hauteur.
# Un réacteur à droite est recopié à gauche.
QUATERNIUS = {
    "mob_bob": ("Bob", "Bob_Orange", ORANGE, [(0.92, 1.33, 0.0, 0.4, 0.4)]),
    "mob_spitfire": ("Spitfire", "Spitfire_Red", BLUE, [(4.5, 1.96, 0.14, 0.33, 0.33), (4.5, 1.96, -1.27, 0.33, 0.33), (0.0, 2.63, -0.17, 0.45, 0.35)]),
    "mob_imperial": ("Imperial", "Imperial_Red", RED, [(0.0, 5.76, -0.05, 1.0, 0.8), (3.13, 6.27, -0.08, 0.36, 0.7)]),
    "mob_imperial_orange": ("Imperial", "Imperial_Orange", ORANGE, [(0.0, 5.76, -0.05, 1.0, 0.8), (3.13, 6.27, -0.08, 0.36, 0.7)]),
    "mob_dispatcher": ("Dispatcher", "Dispatcher_Purple", PURPLE, [(0.0, 2.6, 0.38, 0.27, 0.22)]),
    "mob_omen": ("Omen", "Omen_Orange", ORANGE, [(0.0, 3.3, -0.35, 0.3, 0.4)]),
    "mob_challenger": ("Challenger", "Challenger_Green", GREEN, [(1.35, 2.4, 0.3, 0.4, 0.3)]),
    "mob_pancake": ("Pancake", "Pancake_Orange", BLUE, [(0.0, 3.0, 0.1, 0.3, 0.45)]),
    "mob_executioner": ("Executioner", "Executioner_Blue", BLUE, [(0.97, 2.85, -0.15, 0.35, 0.35), (4.43, 3.0, 0.15, 0.4, 0.4)]),
    "mob_striker": ("Striker", "Striker_Blue", BLUE, [(1.15, 2.3, -0.25, 0.2, 0.3), (0.0, 3.5, 0.25, 0.2, 0.15)]),
    "mob_zenith": ("Zenith", "Zenith_Red", RED, [(1.15, 3.0, -0.8, 0.95, 0.12)]),
    "mob_insurgent": ("Insurgent", "Insurgent_Red", RED, [(0.77, 3.1, 0.25, 0.6, 0.42), (2.42, 2.5, -0.2, 0.28, 0.5)]),
}


def list_nozzles(name):
    """Réacteurs du vaisseau, des deux côtés, puis leur couleur."""
    _, _, color, engines = QUATERNIUS[name]
    return [(side, *rest) for x, *rest in engines for side in ((x, -x) if x else (x,))], color


def load_ship(folder, name):
    """Importe le vaisseau et lui met sa texture ; rend ses pièces."""
    ship, texture, _, _ = QUATERNIUS[name]
    base = os.path.join(os.path.abspath(folder), PACK, ship)
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(base, "FBX", ship + ".fbx"))
    parts = [o for o in bpy.context.scene.objects if o not in before and o.type == "MESH"]

    paint = bpy.data.materials.new(name)
    paint.use_nodes = True
    shader = paint.node_tree.nodes["Principled BSDF"]
    image = paint.node_tree.nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(os.path.join(base, "Textures", texture + ".png"))
    paint.node_tree.links.new(image.outputs["Color"], shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = 0.6
    for part in parts:
        part.data.materials.clear()
        part.data.materials.append(paint)
    return parts
