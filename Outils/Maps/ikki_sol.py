"""Sol et rochers de l'archipel : la zone (plage, herbe, roche, lave) suit la hauteur et la pente, les textures donnent la matière.
Partagé par la map (M_ArchipelSol), les montagnes lointaines (M_Lointain) et les rochers (M_Roche)."""

import unreal

from ikki_materiaux import MIST, NOISE, custom, finish, mel, node, open_material, texture_input

# Lecture des textures T_<matière>_C (couleur, moyenne ramenée à 0,5) et T_<matière>_N (relief).
# Deux tailles : fine de près, large plus loin ; au-delà la texture s'efface, donc on ne voit pas le motif se répéter.
READ = """
struct FIkkiGroundTextures {
 float Near, Mid; // Force de la petite et de la grande taille.
 float3 Tint, Push; // Teinte à multiplier, et poussée de la normale (repère monde).
 float2 Bump;
 void Start(float Distance) {
  Near = 0.9 * saturate(1 - Distance / 45000.0); Mid = 0.75 * saturate(1 - Distance / 300000.0);
  Tint = float3(0, 0, 0); Push = float3(0, 0, 0); Bump = float2(0, 0); }
 void Read(Texture2D C, SamplerState CS, Texture2D N, SamplerState NS, float2 uv, float2 dx, float2 dy, float Size, float w) {
  Bump = float2(0, 0);
  [branch] if (w > 0.01) {
   float2 a = uv / Size, b = uv / (Size * 7.3) + 0.37;
   float3 fine = Texture2DSampleGrad(C, CS, a, dx / Size, dy / Size).rgb * 2.0;
   float3 wide = Texture2DSampleGrad(C, CS, b, dx / (Size * 7.3), dy / (Size * 7.3)).rgb * 2.0;
   Tint += w * lerp(float3(1, 1, 1), fine, Near) * lerp(float3(1, 1, 1), wide, Mid);
   float2 n = Texture2DSampleGrad(N, NS, a, dx / Size, dy / Size).rg * 2.0 - 1.0;
   float2 m = Texture2DSampleGrad(N, NS, b, dx / (Size * 7.3), dy / (Size * 7.3)).rg * 2.0 - 1.0;
   Bump = w * (n * Near + m * Mid * 0.8);
  }
 }
 // Vue de dessus.
 void Top(Texture2D C, SamplerState CS, Texture2D N, SamplerState NS, float3 p, float3 dx, float3 dy, float Size, float w) {
  Read(C, CS, N, NS, p.xy, dx.xy, dy.xy, Size, w); Push += float3(Bump.x, Bump.y, 0.0); }
 // Roche : vue de côté sur les parois (selon l'axe le plus proche), de dessus sur les sommets.
 void Rock(Texture2D C, SamplerState CS, Texture2D N, SamplerState NS, float3 p, float3 dx, float3 dy, float3 Normal, float Size, float w) {
  float3 an = abs(Normal); float side = smoothstep(-0.1, 0.1, an.x - an.y), up = smoothstep(0.62, 0.8, an.z);
  Read(C, CS, N, NS, p.yz, dx.yz, dy.yz, Size, w * (1 - up) * side); Push += float3(0.0, Bump.x, Bump.y);
  Read(C, CS, N, NS, p.xz, dx.xz, dy.xz, Size, w * (1 - up) * (1 - side)); Push += float3(Bump.x, 0.0, Bump.y);
  Top(C, CS, N, NS, p, dx, dy, Size, w * up); }
};
"""

# Entrées : P, N (normale du relief), PixelD, et une paire C/N par matière. Sortie : couleur ; Bumped = normale en repère monde.
GROUND = """
float3 p = LWCToFloat(P) / 100.0, dx = ddx(p), dy = ddy(p);
float h = p.z, slope = sqrt(saturate(1 - N.z * N.z)) / max(N.z, 0.05);
float n = T.Fbm(p.xy / 160.0) - 0.5, d = T.Fbm(p.xy / 14.0) - 0.5;
float3 grass = lerp(T.Rgb(125, 187, 82), T.Rgb(84, 150, 64), smoothstep(-0.2, 0.2, n));
grass = lerp(grass, T.Rgb(169, 189, 92), smoothstep(150, 420, h) * 0.7) * (1 + d * 0.3);
float strata = 0.6 * T.Value(float2(h / 13.0 + n * 3, 1.5)) + 0.4 * T.Value(float2(h / 4.5 + n * 3, 8.5)); // Couches d'épaisseur inégale.
float3 rock = lerp(T.Rgb(217, 199, 166), T.Rgb(150, 125, 100), strata * 0.8) * (1 + d * 0.2);
float center = length(p.xy - float2(900, -3050)), volcano = 1 - smoothstep(1450, 1650, center);
float3 lava = T.Rgb(76, 65, 70) * (1 + d * 0.3);
// Part de chaque matière.
float burnt = volcano * max(smoothstep(300, 620, h + n * 320), 1 - smoothstep(950, 1150, center + n * 150)); // Le cratère et sa brèche restent en lave.
float cliff = smoothstep(0.55, 0.95, slope + d * 0.35);
float high = (1 - volcano) * (1 - step(-2500, p.x)) * smoothstep(560, 720, h + n * 240) * 0.8;
float shore = 1 - smoothstep(9, 15, h + n * 10);
float wRock = max(cliff, high) * (1 - shore), wLava = burnt * (1 - wRock) * (1 - shore), wGrass = saturate(1 - wRock - wLava - shore);
FIkkiGroundTextures G;
G.Start(PixelD);
G.Top(GrassC, GrassCSampler, GrassN, GrassNSampler, p, dx, dy, 9.0, wGrass);
G.Top(SandC, SandCSampler, SandN, SandNSampler, p, dx, dy, 8.0, shore);
G.Top(LavaC, LavaCSampler, LavaN, LavaNSampler, p, dx, dy, 16.0, wLava);
G.Rock(RockC, RockCSampler, RockN, RockNSampler, p, dx, dy, N, 14.0, wRock);
Bumped = normalize(N + G.Push * 0.7);
float3 c = grass * wGrass + T.Rgb(241, 220, 164) * shore + lava * wLava + lerp(lerp(rock, T.Rgb(110, 88, 80), volcano), T.Rgb(224, 219, 208), high * (1 - cliff)) * wRock;
c *= G.Tint * lerp(0.8, 1.0, smoothstep(0.0, 2.5, h));
return c;
"""

# Aiguilles et arches : couches, herbe sur le dessus, pied sombre et mouillé.
ROCK = """
float3 p = LWCToFloat(P) / 100.0, dx = ddx(p), dy = ddy(p);
float n = T.Fbm(p.xy / 60.0) - 0.5, d = T.Fbm((p.xy + p.z * 0.7) / 7.0) - 0.5;
float strata = 0.6 * T.Value(float2(p.z / 11.0 + n * 2, 1.5)) + 0.4 * T.Value(float2(p.z / 3.7 + n * 2, 8.5));
float3 rock = lerp(T.Rgb(222, 202, 166), T.Rgb(148, 120, 94), strata * 0.85) * (1 + d * 0.3);
float3 grass = lerp(T.Rgb(125, 187, 82), T.Rgb(84, 150, 64), saturate(n * 2 + 0.5)) * (1 + d * 0.3);
float w = smoothstep(0.62, 0.8, N.z + d * 0.3) * smoothstep(14, 26, p.z);
FIkkiGroundTextures G;
G.Start(PixelD);
G.Top(GrassC, GrassCSampler, GrassN, GrassNSampler, p, dx, dy, 9.0, w);
G.Rock(RockC, RockCSampler, RockN, RockNSampler, p, dx, dy, N, 14.0, 1 - w);
Bumped = normalize(N + G.Push * 0.7);
return lerp(rock, grass, w) * G.Tint * lerp(0.45, 1.0, smoothstep(1.0, 6.0, p.z + d * 5));
"""

FLOAT3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


def _textured(name, folder, code, matters, mist):
    """Matériau éclairé dont le code rend la couleur et la normale. matters = {préfixe dans le code: matière}."""
    m = open_material(name, folder)
    m.set_editor_property("tangent_space_normal", False)
    inputs = {
        "P": node(m, unreal.MaterialExpressionWorldPosition, -900, 0),
        # Pas PixelNormalWS : elle dépend de la normale que ce matériau calcule.
        "N": node(m, unreal.MaterialExpressionVertexNormalWS, -900, 100),
        "PixelD": node(m, unreal.MaterialExpressionPixelDepth, -900, 200),
    }
    for i, (prefix, matter) in enumerate(matters.items()):
        for j, kind in enumerate("CN"):
            inputs[prefix + kind] = texture_input(m, "T_{}_{}".format(matter, kind), -900 - 300 * j, 350 + 250 * i)
    if mist:
        code = MIST + code.replace("return c;", "return c * (1 - Mist.At(p));")
        glow = custom(m, NOISE + MIST + "return Mist.Color() * Mist.At(LWCToFloat(P) / 100.0);", {"P": inputs["P"]}, FLOAT3)
        mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    color = custom(m, NOISE + READ + code, inputs, FLOAT3, ["Bumped"])
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(color, "Bumped", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 200, r=1.0 if mist else 0.95), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 260, r=0.0 if mist else 0.1), "", unreal.MaterialProperty.MP_SPECULAR)
    return finish(m)


def make_ground(name, folder, mist=False):
    """Sol de la map ; mist = pour les montagnes lointaines, qui se perdent dans la brume."""
    return _textured(name, folder, GROUND, {"Grass": "Herbe", "Sand": "Sable", "Rock": "Roche", "Lava": "Lave"}, mist)


def make_rock(folder):
    return _textured("M_Roche", folder, ROCK, {"Grass": "Herbe", "Rock": "Roche"}, False)
