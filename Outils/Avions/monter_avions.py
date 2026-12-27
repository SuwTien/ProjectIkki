"""Prépare les avions à partir des modèles téléchargés dans import/, et les écrit dans import/montes/.

blender -b --factory-startup --python Outils/Avions/monter_avions.py -- import import/montes [avion ...]

Sans nom d'avion à la fin, tous sont refaits. Un fichier par avion.
Le kit Star Sparrow est une animation qui assemble les pièces : un avion = les pièces visibles à une image donnée.
"""
import os
import sys

import bpy
from mathutils import Matrix, Vector

# Un avion de plus = une ligne ici, une dans Data/Avions.csv, et son nom dans la colonne Avion des vaisseaux.
# Nom du fichier = classe + niveau du vaisseau (chasseur_1, chasseur_10...) : repère seulement, le niveau lu par le jeu est celui de Vaisseaux.csv.
# Nom du fichier : (modèle d'origine, image de l'animation, pièces gardées ; None = pas d'animation, toutes les pièces visibles).
KIT = "star_sparrow_modular_spaceship.glb"
SHIPS = {
    "chasseur_1": (KIT, 220, None),
    "bombardier_1": (KIT, 85, None),
    "support_1": (KIT, 145, None),  # Même allure que « tank » (ancien avion du tank, gardé), mais son propre fichier.
    "tank": (KIT, 145, None),
    "tank_1": ("practica_-_texturizado_con_substance_painter.glb", None, None),  # Vaisseau tank (Ced, 27/12).
}
HIDDEN_SCALE = 0.05  # En dessous, la pièce est rangée (échelle presque nulle).
SHIP_LENGTH = 6.0  # Mètres, dans la plus grande dimension horizontale.

folder, output, *wanted = sys.argv[sys.argv.index("--") + 1:]
assert set(wanted) <= set(SHIPS), "Avion inconnu"
os.makedirs(output, exist_ok=True)
scene = bpy.context.scene
loaded = None

for name, (source, frame, kept) in SHIPS.items():
    if wanted and name not in wanted:
        continue
    if source != loaded:
        bpy.ops.object.select_all(action="SELECT")
        bpy.ops.object.delete()
        bpy.ops.import_scene.gltf(filepath=os.path.join(os.path.abspath(folder), source))
        parts = [o for o in scene.objects if o.type == "MESH"]
        loaded = source
    if frame is not None:
        scene.frame_set(frame)
    bpy.context.view_layer.update()
    copies = []
    for part in parts:
        label = part.parent.name.replace("StarSparrow_", "")
        if (frame is not None and part.matrix_world.to_scale()[0] < HIDDEN_SCALE) or (kept and not label.startswith(kept)):
            continue
        copy = bpy.data.objects.new(name, part.data.copy())
        copy.data.transform(part.matrix_world)
        scene.collection.objects.link(copy)
        copies.append(copy)
    bpy.ops.object.select_all(action="DESELECT")
    for copy in copies:
        copy.select_set(True)
    bpy.context.view_layer.objects.active = copies[0]
    bpy.ops.object.join()
    ship = bpy.context.view_layer.objects.active

    # Centré, à la bonne taille, et le nez (-Y dans les modèles d'origine) vers +X, l'avant dans Unreal.
    corners = [Vector(c) for c in ship.bound_box]
    low = Vector(min(c[i] for c in corners) for i in range(3))
    high = Vector(max(c[i] for c in corners) for i in range(3))
    scale = SHIP_LENGTH / max(high.x - low.x, high.y - low.y)
    ship.data.transform(Matrix.Rotation(1.5707963267948966, 4, "Z") @ Matrix.Scale(scale, 4) @ Matrix.Translation(-(low + high) / 2))
    bpy.ops.export_scene.gltf(filepath=os.path.join(os.path.abspath(output), name + ".glb"), use_selection=True, export_animations=False)
    print("AVION", name, len(copies), "pieces", [round(v, 2) for v in ship.dimensions])
    bpy.data.objects.remove(ship)
