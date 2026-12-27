"""Photographie chaque avion d'import/montes/ en icône : Data/Icones/avion_<nom>.png, en couleurs, fond transparent.

blender -b --factory-startup --python Outils/Avions/icones_avions.py -- import/montes Data/Icones [avion ...]

Sans nom d'avion à la fin, tous sont refaits. Avec --taille 512 et la sortie Data/Icones/grands : les grandes images
de l'onglet Mon avion.
"""
import glob
import os
import sys

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

ICON_SIZE = 128  # Comme les autres icônes : plus grand, l'image scintille dans les petites cases.
MARGIN = 1.04  # Un peu d'air autour de l'avion.
VIEW_FROM = Vector((1.0, -1.0, 1.35))  # De trois quarts avant, vu d'en haut (le nez est vers +X) : remplit bien une case carrée.
# Direction d'où vient la lumière, force, couleur : une principale, une turquoise en contre-jour, une douce de face.
LIGHTS = [
    ((0.3, -1.0, 1.2), 3.5, (1.0, 0.96, 0.9)),
    ((-1.0, 0.8, 0.6), 5.0, (0.45, 0.95, 1.0)),
    ((1.0, 0.6, 0.4), 2.0, (1.0, 1.0, 1.0)),
]
AMBIENT = 1.6

arguments = sys.argv[sys.argv.index("--") + 1:]
size = ICON_SIZE
if "--taille" in arguments:
    place = arguments.index("--taille")
    size = int(arguments[place + 1])
    del arguments[place:place + 2]
folder, output, *wanted = arguments
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 96
scene.cycles.use_denoising = True
scene.render.film_transparent = True
scene.render.resolution_x = scene.render.resolution_y = size
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGBA"
scene.view_settings.view_transform = "Standard"
scene.world = bpy.data.worlds.new("Icone")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.75, 0.85, 1.0, 1.0)
scene.world.node_tree.nodes["Background"].inputs[1].default_value = AMBIENT

for direction, strength, color in LIGHTS:
    light = bpy.data.objects.new("Lumiere", bpy.data.lights.new("Lumiere", "SUN"))
    light.data.energy = strength
    light.data.color = color
    light.rotation_euler = Vector(direction).to_track_quat("Z", "Y").to_euler()
    scene.collection.objects.link(light)

camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
camera.data.type = "ORTHO"
camera.rotation_euler = VIEW_FROM.to_track_quat("Z", "Y").to_euler()
scene.collection.objects.link(camera)
scene.camera = camera

for path in sorted(glob.glob(os.path.join(os.path.abspath(folder), "*.glb"))):
    name = os.path.splitext(os.path.basename(path))[0]
    if wanted and name not in wanted:
        continue
    before = set(scene.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    ship = [o for o in scene.objects if o not in before]

    # Cadre au plus juste sur les points réels de l'avion, vus par la caméra.
    camera.location = VIEW_FROM.normalized() * 50.0
    camera.data.ortho_scale = 1.0
    bpy.context.view_layer.update()
    seen = [world_to_camera_view(scene, camera, o.matrix_world @ v.co) for o in ship if o.type == "MESH" for v in o.data.vertices]
    low = [min(p[i] for p in seen) for i in (0, 1)]
    high = [max(p[i] for p in seen) for i in (0, 1)]
    middle = Vector(((low[0] + high[0]) / 2 - 0.5, (low[1] + high[1]) / 2 - 0.5, 0.0))
    camera.location += camera.matrix_world.to_3x3() @ middle
    camera.data.ortho_scale = max(high[0] - low[0], high[1] - low[1]) * MARGIN

    scene.render.filepath = os.path.join(os.path.abspath(output), "avion_" + name + ".png")
    bpy.ops.render.render(write_still=True)
    print("ICONE", scene.render.filepath)
    for part in ship:
        bpy.data.objects.remove(part)
