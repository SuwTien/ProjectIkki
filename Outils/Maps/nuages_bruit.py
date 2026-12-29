"""Fabrique textures/T_Nuages.png, le bruit des nuages (se répète sans couture) : python nuages_bruit.py  (il faut : numpy, pillow)
Rouge = grandes formes bourgeonnantes, vert = petits bourgeons qui découpent les bords, bleu = bancs de nuages et trouées."""
import os

import numpy as np
from PIL import Image

SIZE = 1024


def perlin(rng, cells):
    """Bruit de Perlin qui se répète tous les `cells` carreaux, entre -1 et 1."""
    angle = rng.uniform(0, 2 * np.pi, (cells, cells))
    axis = np.arange(SIZE) * cells / SIZE
    x, y = np.meshgrid(axis, axis)
    i, j = x.astype(int), y.astype(int)
    u, v = x - i, y - j

    def corner(a, b):
        t = angle[(j + b) % cells, (i + a) % cells]
        return np.cos(t) * (u - a) + np.sin(t) * (v - b)

    su, sv = u ** 3 * (u * (u * 6 - 15) + 10), v ** 3 * (v * (v * 6 - 15) + 10)
    top = corner(0, 0) * (1 - su) + corner(1, 0) * su
    return 1.4 * (top * (1 - sv) + (corner(0, 1) * (1 - su) + corner(1, 1) * su) * sv)


def bubbles(rng, cells):
    """Bosses rondes (Worley inversé) : 1 au centre d'une bosse, 0 entre deux."""
    seeds = rng.uniform(0, 1, (cells, cells, 2))
    axis = np.arange(SIZE) * cells / SIZE
    x, y = np.meshgrid(axis, axis)
    i, j = x.astype(int), y.astype(int)
    best = np.full((SIZE, SIZE), 9.0)
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            seed = seeds[(j + b) % cells, (i + a) % cells]
            best = np.minimum(best, (i + a + seed[..., 0] - x) ** 2 + (j + b + seed[..., 1] - y) ** 2)
    return 1 - np.clip(np.sqrt(best), 0, 1)


def spread(image):
    low, high = np.percentile(image, (0.5, 99.5))
    return np.clip((image - low) / (high - low), 0, 1)


def main():
    rng = np.random.default_rng(7)
    shape = sum(perlin(rng, c) * w for c, w in ((7, 1.0), (13, 0.6), (29, 0.3)))
    shape = spread(shape) + 0.45 * (0.6 * bubbles(rng, 17) + 0.4 * bubbles(rng, 37))
    detail = 0.55 * bubbles(rng, 23) + 0.3 * bubbles(rng, 51) + 0.15 * bubbles(rng, 101)
    banks = perlin(rng, 3) + 0.5 * perlin(rng, 5)
    pixels = np.stack([spread(shape), spread(detail), spread(banks)], -1)
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "textures")
    Image.fromarray((pixels * 255 + 0.5).astype(np.uint8)).save(os.path.join(folder, "T_Nuages.png"), optimize=True)


if __name__ == "__main__":
    main()
