"""Code des nuages, partagé par le ciel (M_Nuages) et par leur ombre sur la map (M_OmbreNuages). Bruit : textures/T_Nuages.png."""

# Couche entre BASE et TOP mètres, plus haute que le plafond de vol (4500 m) : on ne la traverse jamais.
# Noise = T_Nuages ; p en mètres ; Time en secondes ; Cover de 0 (ciel vide) à 1 (couvert).
COVER = 0.42  # Quantité de nuages : la changer ici, puis relancer texturer_archipel.py (ciel, ombres et mer restent d'accord).
CLOUDS = """
struct FIkkiClouds {
 float Base() { return 5200.0; }
 float Top() { return 6500.0; }
 // Épaisseur de nuage au point p : 0 = ciel bleu. Le bas est plat, le haut bourgeonne.
 float Density(Texture2D Noise, SamplerState NoiseSampler, float3 p, float Time, float Cover, float Lod) {
  float2 q = p.xy + float2(14.0, 5.0) * Time;
  float h = saturate((p.z - 5200.0) / 1300.0);
  float bank = Texture2DSampleLevel(Noise, NoiseSampler, q / 61000.0, 0).b;
  float shape = Texture2DSampleLevel(Noise, NoiseSampler, q / 21000.0, Lod).r;
  float d = shape - (1.0 - Cover * (0.55 + 0.9 * bank)) - 0.55 * h * h - 0.25 * (1.0 - smoothstep(0.0, 0.08, h));
  if (d < -0.02) { return 0.0; }
  // Détail différent tous les 220 m de hauteur, fondu de l'un à l'autre : des boules, et pas des traînées verticales.
  float level = p.z / 220.0, k = floor(level);
  float2 uv = q / 4300.0;
  float fine = lerp(Texture2DSampleLevel(Noise, NoiseSampler, uv + frac(k * float2(0.37, 0.61)), Lod).g,
   Texture2DSampleLevel(Noise, NoiseSampler, uv + frac((k + 1.0) * float2(0.37, 0.61)), Lod).g, smoothstep(0.0, 1.0, level - k));
  return saturate((d - 0.17 * (1.0 - fine)) * 5.0);
 }
 // Lumière qui reste au point p sous les nuages (1 = plein soleil) ; l = vers le soleil. Une seule hauteur de la couche suffit.
 float Shade(Texture2D Noise, SamplerState NoiseSampler, float3 p, float3 l, float Time, float Cover) {
  p += l * (Base() + 250.0 - p.z) / max(l.z, 0.15);
  return 1.0 - 0.55 * Density(Noise, NoiseSampler, p, Time, Cover, 2.0); }
} Clouds;
"""

# Ciel : quelques pas dans la couche, de bas en haut, avec la lumière du soleil. Renvoie couleur et opacité.
CLOUD_SKY = CLOUDS + """
float3 cam = LWCToFloat(C) / 100.0, v = normalize(LWCToFloat(P) / 100.0 - cam), l = normalize(Sun);
if (v.z < 0.012) { return float4(0, 0, 0, 0); }
// La couche s'arrondit vers l'horizon, comme la Terre : sinon elle s'y écrase en une ligne.
float slope = v.z + 0.035;
float first = (Clouds.Base() - cam.z) / slope, last = (Clouds.Top() - cam.z) / slope;
float lod = clamp(log2(first / 14000.0), 0.0, 4.0);
const int Steps = 32;
float len = min(last - first, 6000.0) / Steps;
// Pas décalés d'un pixel et d'une image à l'autre : l'anticrénelage du jeu fait la moyenne, on ne voit ni tranches ni grain.
float jitter = frac(52.9829189 * frac(dot(Pixel + 5.588238 * Frame, float2(0.06711056, 0.00583715))));
float through = 1.0;
float3 sum = float3(0, 0, 0);
float glow = pow(saturate(dot(v, l)), 12.0);
[loop] for (int i = 0; i < Steps; ++i) {
 float t = first + (i + jitter) * len;
 float3 p = float3(cam.xy + v.xy * t, cam.z + slope * t);
 float d = Clouds.Density(Noise, NoiseSampler, p, Time, Cover, lod);
 if (d > 0.0) {
  float toSun = Clouds.Density(Noise, NoiseSampler, p + l * 260.0, Time, Cover, lod) + 0.6 * Clouds.Density(Noise, NoiseSampler, p + l * 620.0, Time, Cover, lod + 1.0);
  float light = exp(-1.5 * toSun) * (0.55 + 0.45 * (1.0 - exp(-4.0 * d)));
  float h = saturate((p.z - Clouds.Base()) / 1300.0);
  float3 c = lerp(float3(0.27, 0.36, 0.49), float3(0.55, 0.65, 0.79), h) + float3(1.0, 0.90, 0.74) * light * (0.8 + 0.9 * glow);
  float a = 1.0 - exp(-d * len * 0.006);
  sum += c * a * through;
  through *= 1.0 - a;
  if (through < 0.03) { break; }
 }
}
float alpha = 1.0 - through;
float haze = smoothstep(0.012, 0.16, v.z); // Au ras de l'horizon, les nuages se fondent dans le ciel.
float3 c = sum / max(alpha, 0.001);
return float4(lerp(float3(0.62, 0.78, 0.94), c, haze) * Light, alpha * smoothstep(0.012, 0.10, v.z));
"""

# Ombre des nuages, posée sur la lumière du soleil : sol, arbres, rochers et avions. La mer, sans éclairage, l'ajoute elle-même.
CLOUD_SHADOW = CLOUDS + """
return Clouds.Shade(Noise, NoiseSampler, LWCToFloat(P) / 100.0, normalize(Sun), Time, Cover);
"""
