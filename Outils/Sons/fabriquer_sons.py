"""Fabrique les sons du réacteur et du boost (Data/Sons/*.wav, 16 bits mono), du bruit filtré : aucun auteur à créditer.

Lancer : python Outils/Sons/fabriquer_sons.py [dossier de sortie]   (il faut numpy)
Le résultat est toujours le même. Le volume se règle dans Data/Sons.csv, pas ici.
"""
import sys
import wave
from pathlib import Path

import numpy as np

SR = 44100
BOUCLE = SR * 8
COUP = int(SR * 0.8)
DEBUT_COUP = 0.18  # secondes sautées au début du souffle
MONTEE_COUP = 0.12  # secondes pour atteindre le plein volume
hasard = np.random.default_rng(7)


def bande(centre, largeur):
    """Filtre autour d'une fréquence (Hz), largeur en octaves."""
    return lambda f: np.exp(-0.5 * (np.log2(np.maximum(f, 1) / centre) / largeur) ** 2) / np.sqrt(np.maximum(f, 20) / centre)


def bruit(n, filtre):
    """Bruit filtré qui boucle sans couture."""
    y = np.fft.irfft(np.fft.rfft(hasard.standard_normal(n)) * filtre(np.fft.rfftfreq(n, 1 / SR)), n)
    return y / np.sqrt((y ** 2).mean())


def au_niveau(y, niveau):
    return y * niveau / np.sqrt((y ** 2).mean())


def prolonger(extrait, secondes, tirage, grain=0.4):
    """Prolonge un court extrait en boucle, par petits morceaux pris au hasard et fondus entre eux."""
    g = int(SR * grain)
    h = g // 2
    n = int(SR * secondes)
    n -= n % h
    y = np.zeros(n)
    fondu = np.sin(np.pi * (np.arange(g) + 0.5) / g)
    for i in range(0, n, h):
        debut = tirage.integers(0, len(extrait) - g + 1)
        y[(i + np.arange(g)) % n] += extrait[debut:debut + g] * fondu
    return y


def en_16_bits(y):
    assert abs(y).max() < 1
    return (y * 32767).astype("<i2")


def ecrire(chemin, y):
    with wave.open(str(chemin), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes(en_16_bits(y).tobytes())


def main():
    sortie = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "Data" / "Sons"
    sortie.mkdir(parents=True, exist_ok=True)

    # Essai A choisi par Ced. Les tirages sautés étaient ceux des essais B et C : ils gardent le même son, au bit près.
    t = np.arange(BOUCLE) / SR
    moteur = bruit(BOUCLE, bande(130, 0.9)) * (1 + 0.12 * np.sin(2 * np.pi * 2 * t / 8))
    moteur += 0.35 * bruit(BOUCLE, bande(700, 0.7)) * (1 + 0.2 * np.sin(2 * np.pi * 3 * t / 8))
    hasard.standard_normal(3 * BOUCLE)

    u = np.arange(COUP) / SR
    aigu, grave = bruit(COUP, bande(3200, 0.55)), bruit(COUP, bande(900, 0.7))
    passage = np.exp(-u / 0.12)
    coup = (aigu * passage + grave * (1 - passage) * 0.8) * np.minimum(u / 0.012, 1) * np.exp(-u / (0.8 * 0.24))
    coup *= np.minimum((COUP - np.arange(COUP)) / 2000, 1)
    coup *= 0.45 / abs(coup).max()
    hasard.standard_normal(2 * int(SR * 0.7) + 2 * COUP)
    tenu = au_niveau(bruit(BOUCLE, bande(900, 0.8)), 0.06)

    moteur, coup, tenu = (en_16_bits(y) / 32767 for y in (au_niveau(moteur, 0.09), coup, tenu))

    # Les deux moments gardés : la première seconde (réacteur) et le souffle de 20 à 21 s (boost).
    tirage = np.random.default_rng(3)
    reacteur = au_niveau(prolonger(moteur[:int(1.1 * SR)], 8, tirage), 0.055)
    u = np.arange(SR) / SR
    souffle = tenu[(20 * SR + np.arange(SR)) % BOUCLE] * (1 - np.exp(-u / 0.12)) * 0.8
    souffle[:COUP] += coup
    # Ced : pas de « tchouc » au départ. Le coup commence après l'attaque, et monte en douceur.
    souffle = souffle[int(DEBUT_COUP * SR):]
    v = np.arange(len(souffle)) / SR
    souffle = souffle * np.sin(np.pi / 2 * np.minimum(v / MONTEE_COUP, 1)) ** 2 * np.minimum(1, (v[-1] - v) / 0.5)

    ecrire(sortie / "reacteur.wav", reacteur)
    ecrire(sortie / "boost_coup.wav", souffle)
    ecrire(sortie / "boost_tenu.wav", au_niveau(tenu, 0.085))


if __name__ == "__main__":
    main()
