"""Vaisseaux hybrides : assemblages de pièces du kit Star Sparrow, utilisés par monter_avions.py.

Une pièce = (nom, image de l'animation où la prendre, transformation en plus ou None).
Dans le kit, le nez est vers -Y ; « gauche » est du côté -X. Images : 220 chasseur, 85 bombardier, 145 support.
"""
from math import radians

from mathutils import Matrix, Vector


def at(image, *names):
    """Pièces laissées à leur place."""
    return [(name, image, None) for name in names]


def pair(image, left, right, x=0.0, y=0.0, z=0.0, scale=1.0, turn=0.0):
    """Deux pièces symétriques, déplacées (x écarte du fuselage), agrandies et tournées (degrés, vers l'extérieur) autour de leur centre."""
    def move(side):
        def matrix(place):
            center = place.translation
            return (Matrix.Translation(center + Vector((side * x, y, z))) @ Matrix.Rotation(radians(side * turn), 4, "Y")
                @ Matrix.Scale(scale, 4) @ Matrix.Translation(-center))
        return matrix
    return [(left, image, move(-1)), (right, image, move(1))]


WINGS = ("Wing.001", "Wing.002")
BLOCKS = ("Plasma.002", "Plasma.003")
ENGINES = ("Engine.002", "Engine.003")
NOZZLES = ("Thruster.005", "Thruster.007")
CANARDS = ("Tail.003", "Tail.004")
BIG_GUNS = ("Weapon.002", "Weapon.011")
SMALL_GUNS = ("Weapon.008", "Weapon.004")
UPPER_FINS = ("Fin.003", "Fin.001")
LOWER_FINS = ("Fin.004", "Fin.002")

BODY = at(220, "Core_New", "Thruster.006")
SUPPORT_BODY = at(145, "Core_New", "Plasma.002", "Thruster.002", "Thruster.003", "Thruster.006")  # Avec le gros bloc central.

HYBRIDS = {
    # Ailes et canards du chasseur ; dérives, réacteurs ventraux et gros canons du bombardier.
    "chasseur_bombardier_1": BODY + at(220, *WINGS, *BLOCKS, *CANARDS, *UPPER_FINS)
        + at(85, "Tail.001", "Tail.002", *ENGINES, *NOZZLES) + pair(85, *BIG_GUNS, x=-0.93, y=0.3, z=0.6, turn=20),
    # Ailes et canards du chasseur ; bloc central et réacteurs du support.
    "chasseur_support_1": SUPPORT_BODY + at(220, *WINGS, *CANARDS, *SMALL_GUNS)
        + pair(145, *ENGINES, x=-0.05, y=1.0, z=0.42) + pair(145, *NOZZLES, x=-0.05, y=1.0, z=0.42)
        + pair(220, *UPPER_FINS, x=0.15, y=0.1, scale=1.5),
    # Chasseur blindé : gros blocs collés au fuselage, un grand canon sous chacun.
    "chasseur_tank_1": BODY + at(220, *WINGS, *CANARDS) + pair(85, *BLOCKS, x=-0.55, y=0.2, z=0.12, scale=1.15)
        + pair(85, *BIG_GUNS, x=-1.46, y=-0.6, z=0.16, turn=20) + pair(220, *UPPER_FINS, x=-0.2, z=0.1, scale=2.0),
    # Ailes, dérives et canons du bombardier ; bloc central et réacteurs du support.
    "bombardier_support_1": SUPPORT_BODY + at(85, *WINGS, *LOWER_FINS, *BIG_GUNS, *SMALL_GUNS)
        + pair(145, *ENGINES, x=-0.1, y=0.75) + pair(145, *NOZZLES, x=-0.1, y=0.75),
    # Le plus massif : cinq réacteurs et tous les gros canons.
    "bombardier_tank_1": BODY + at(85, *WINGS, *BLOCKS, *ENGINES, *NOZZLES, "Tail.001", "Tail.002", *SMALL_GUNS)
        + pair(85, *ENGINES, y=0.2, z=0.95) + pair(85, *NOZZLES, y=0.2, z=0.95)
        + pair(85, *BIG_GUNS, x=-0.91, y=-0.3, z=0.06, scale=1.1, turn=20),
    # Bloc central et dérives basses du support ; blocs blindés en bout d'aile.
    "support_tank_1": SUPPORT_BODY + at(145, *WINGS, *LOWER_FINS, *CANARDS) + pair(85, *BLOCKS, x=0.15, y=-0.4, z=-0.05, scale=1.1)
        + at(85, *ENGINES, *NOZZLES) + pair(85, *SMALL_GUNS, x=0.64, y=-0.7, z=-0.27, scale=1.1),
}
