"""Traduit le code HLSL des matériaux (ikki_sol.py, ikki_nuages.py) en GLSL, pour l'aperçu dans un navigateur : python materiaux_en_glsl.py sortie.json
Conversion par remplacements : garder dans ces fichiers une écriture simple (float3(0, 0, 0) plutôt que 0, pas de demi-types)."""
import json
import os
import re
import sys
from unittest.mock import MagicMock

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.dont_write_bytecode = True
sys.modules["unreal"] = MagicMock()  # Hors d'Unreal : on ne lit que les textes.
import ikki_nuages
import ikki_sol
from ikki_materiaux import NOISE


def conv(code):
    """Renvoie (fonctions, corps) : GLSL n'a pas de méthodes, donc les structures deviennent des fonctions libres."""
    code=re.sub(r'//.*', '',code)
    structs=re.findall(r'struct \w+ \{(.*?)\n\} ?\w*;',code, re.S); body=re.sub(r'struct \w+ \{(.*?)\n\} ?\w*;', '',code,flags=re.S)
    body=body.replace('FIkkiGroundTextures G;', '')
    out=[]
    for s in ('\n'.join(structs),body):
        s=re.sub(r'\b(T|Clouds|G)\.(?=[A-Z])', '',s)
        s=re.sub(r'Texture2D (\w+), SamplerState \w+', r'sampler2D \1',s)
        s=re.sub(r'Texture2DSampleGrad\((\w+), \w+, ', r'textureGrad(\1, ',s)
        s=re.sub(r'Texture2DSampleLevel\((\w+), \w+, ', r'textureLod(\1, ',s)
        s=re.sub(r'(Read|Top|Rock|Shade|Density)\((\w+), \w*Sampler, ', r'\1(\2, ',s)
        s=re.sub(r'(Read|Top|Rock)\((\w+), (\w+), \w+Sampler, ', r'\1(\2, \3, ',s)
        s=re.sub(r'(Read|Top|Rock)\((\w+), CS, (\w+), NS, ', r'\1(\2, \3, ',s)
        s=re.sub(r'Density\(Noise, NoiseSampler, ', r'Density(Noise, ',s)
        s=re.sub(r'\[(branch|loop)\]', '',s); s=s.replace('LWCToFloat', '')
        s=re.sub(r'float([234])', r'vec\1',s)
        for a,b in (('lerp', 'mix'),('frac', 'fract'),('ddx', 'dFdx'),('ddy', 'dFdy')): s=re.sub(r'\b%s\b'%a,b,s)
        s=re.sub(r'(?<![\w.])(\d+)(?![\w.])', r'\1.0',s)
        s=re.sub(r'int (\w+) = (\d+)\.0', r'int \1 = \2',s).replace('/ Steps', '/ float(Steps)').replace('(i + jitter)', '(float(i) + jitter)')
        out.append(s)
    f,b=out
    return f,b

gf, gb = conv(NOISE + ikki_sol.READ + ikki_sol.GROUND.replace("return c;", ""))
sf, sb = conv(ikki_nuages.CLOUD_SKY)
_, hb = conv(ikki_nuages.CLOUD_SHADOW)
with open(sys.argv[1], "w") as file:
    json.dump({"gf": gf, "gb": gb, "sf": sf, "sb": sb, "hb": hb}, file)
