"""Prépare les textures du sol à partir du pack « Terrain textures pack (from Stunt Rally 2.3) » (CC0, voir CREDITS.md) :
python textures_sol.py <dossier terrain du pack>   (il faut : numpy, pillow)
T_<matière>_C : couleur dont la moyenne est ramenée au gris moyen, car la teinte vient de la map (ikki_sol.py). T_<matière>_N : relief."""
import os
import sys

import numpy as np
from PIL import Image

SIZE = 1024
# matière : (couleur, relief, part de la couleur d'origine gardée, contraste, vert du relief à retourner)
SOURCES = {
    "Herbe": ("grass_ground_d", "grass_ground_n", 0.5, 0.5, True),
    "Sable": ("island_sand_d", "desert_sand_n", 0.5, 1.3, False),
    "Roche": ("mntn_brown_d", "mntn_brown_n", 0.35, 0.45, True),
    "Lave": ("ground_cracks2v_d", "ground_cracks2_n", 0.25, 0.45, False),
}


def blur(image, radius):
    """Flou qui respecte la répétition de la texture (calcul par fréquences)."""
    f = np.fft.fftfreq(SIZE)
    keep = np.exp(-2 * (np.pi * radius) ** 2 * (f[:, None] ** 2 + f[None, :] ** 2))
    return np.stack([np.fft.ifft2(np.fft.fft2(image[..., k]) * keep).real for k in range(image.shape[2])], -1)


def main():
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "textures")
    for name, (color, bump, chroma, contrast, flip) in SOURCES.items():
        def read(file):
            return Image.open(os.path.join(sys.argv[1], file + ".jpg")).convert("RGB").resize((SIZE, SIZE), Image.LANCZOS)
        c = (np.asarray(read(color)) / 255.0) ** 2.2
        c = c / np.maximum(blur(c, SIZE / 7) ** 0.8, 0.004)  # Efface les grandes taches : ce sont elles qui trahissent la répétition.
        c /= c.mean((0, 1))
        grey = c.mean(2, keepdims=True)
        c = np.maximum(grey + (c - grey) * chroma, 0.0) ** contrast
        c = np.clip(c / c.mean((0, 1)) * 0.5, 0, 1)
        Image.fromarray((c ** (1 / 2.2) * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, f"T_{name}_C.jpg"), quality=90)
        relief = np.asarray(read(bump)).copy()
        if flip:
            relief[..., 1] = 255 - relief[..., 1]
        Image.fromarray(relief).save(os.path.join(out, f"T_{name}_N.jpg"), quality=92)
        print(name, c.mean((0, 1)).round(3), c.std().round(3))


if __name__ == "__main__":
    main()
