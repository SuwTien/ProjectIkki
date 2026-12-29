"""Place des réacteurs des avions, écrite dans Data/Reacteurs.csv par monter_avions.py : d'où partent les flammes.

Un réacteur = (droite, arrière, haut, demi-largeur, demi-hauteur) dans le modèle d'origine, nez vers -Y.
Un avion sans pièce « Thruster » (modèle d'un seul morceau) : écrire ses lignes à la main dans le tableau, elles sont gardées.
"""
import os

from mathutils import Vector

TABLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Data", "Reacteurs.csv")
HEADER = "Avion;X;Y;Z;Largeur;Hauteur;Couleur"
KIT_COLOR = "6CB4FF"
FILL = 0.75  # Part de la tuyère occupée par la flamme.
INSIDE = 0.15  # La flamme part un peu à l'intérieur de la tuyère (part de sa longueur).


def find_kit_nozzles(pieces):
    """Tuyères d'un avion du kit Star Sparrow : ses pièces « Thruster »."""
    nozzles = []
    for part, place in pieces:
        if "Thruster" not in (part.parent.name if part.parent else part.name):
            continue
        corners = [place @ Vector(c) for c in part.bound_box]
        low, high = (Vector(f(c[i] for c in corners) for i in range(3)) for f in (min, max))
        center, half = (low + high) / 2, (high - low) / 2
        nozzles.append((center.x, high.y - INSIDE * 2 * half.y, center.z, half.x * FILL, half.z * FILL))
    return nozzles, KIT_COLOR


def write_nozzles(name, nozzles, color, to_game, scale):
    """Remplace les lignes de cet avion (en cm, dans le repère d'Unreal). Sans réacteur trouvé, garde celles écrites à la main."""
    if not nozzles:
        return
    rows = []
    for x, y, z, half_width, half_height in nozzles:
        spot = to_game @ Vector((x, y, z)) * 100
        numbers = (spot.x, -spot.y, spot.z, half_width * scale * 200, half_height * scale * 200)
        rows.append(";".join([name, *(f"{n:.1f}".replace(".", ",") for n in numbers), color]))
    kept = []
    if os.path.exists(TABLE):
        with open(TABLE, encoding="utf-8-sig") as table:
            kept = [line for line in table.read().splitlines()[1:] if line and line.split(";")[0] != name]
    with open(TABLE, "w", encoding="utf-8-sig", newline="\n") as table:
        table.write("\n".join([HEADER, *kept, *rows]) + "\n")
