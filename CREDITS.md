# Crédits

## Auteur
SueTien.

## Développeur
Claude (Anthropic).

## Testeur
Bodydream.

## Icônes

Les images de `Data/Icones/` viennent de [game-icons.net](https://game-icons.net), sous licence
[Creative Commons Attribution 3.0 (CC BY 3.0)](https://creativecommons.org/licenses/by/3.0/).
Converties en PNG blanc sur fond transparent (fond noir retiré), 128 x 128.

| Fichier | Auteur |
|---|---|
| broadsword, checked-shield, wingfoot, rally-the-troops, missile-swarm, overdrive, energy-shield, heart-bottle, breastplate, cannon, radar-sweep, rocket, metal-bar, processor, crystal-growth, return-arrow, bullets, striking-arrows, land-mine, sentry-gun, shield-echoes, shouting, auto-repair, shield-reflect, crossed-swords, feathered-wing | Lorc (https://lorcblog.blogspot.com) |
| turbine, fast-backward-button, clockwise-rotation, anticlockwise-rotation, falling-bomb, healing | Delapouite (https://delapouite.com) |
| shield | Sbed (http://opengameart.org/content/95-game-icons) |
| battery-plus | PriorBlue |

Les images `avion_<nom>` sont des photos des avions 3D du jeu, faites par `Outils/Avions/icones_avions.py` : `avion_chasseur_1`, `avion_bombardier_1`, `avion_support_1` et les six hybrides (`avion_chasseur_bombardier_1`, `avion_chasseur_support_1`, `avion_chasseur_tank_1`, `avion_bombardier_support_1`, `avion_bombardier_tank_1`, `avion_support_tank_1`) montrent Star Sparrow Modular Spaceship d'Ebal Studios, `avion_tank_1` montre Practica de MatiasMyma (CC BY 4.0). Auteurs, liens et licences : section « Avions ».

Pour ajouter une icône : prendre l'image sur game-icons.net, la mettre dans `Data/Icones/<nom>.png`,
écrire `<nom>` dans la colonne Icone du tableau, et ajouter son auteur ici.

## Manny et Quinn (personnages de la ville)
Modèle et animations d'Epic Games, livrés avec Unreal Engine et soumis à sa licence. **Ces fichiers ne sont pas dans ce dépôt public.** Pour les installer, copier depuis `<UE_5.9>/Templates/TemplateResources/High/Characters/Content/Mannequins` vers `Content/Characters/Mannequins` : `Meshes`, `Materials`, `Textures`, `Rigs`, et `Anims/Unarmed` (sans `Attack`). Sans eux, le jeu marche avec une silhouette en formes simples.

## Police de l'interface
Chakra Petch (`Data/Interface/ChakraPetch-*.ttf`), The Chakra Petch Project Authors, SIL Open Font License 1.1 : texte complet dans `Data/Interface/ChakraPetch-OFL.txt`.

## Avions
Star Sparrow Modular Spaceship, Ebal Studios : https://sketchfab.com/3d-models/star-sparrow-modular-spaceship-28806b168f8043bbb5c1c922f98452c9, licence Sketchfab Standard (utilisable dans un jeu, mais les fichiers du modèle ne se redistribuent pas seuls). **Ces fichiers ne sont pas dans ce dépôt public.** Pour les installer : télécharger le kit en GLB dans `import/star_sparrow_modular_spaceship.glb`, puis lancer `Outils/Avions/monter_avions.py` (Blender, sur tous les modèles d'`import/`, ou avec les noms des avions voulus) et `Outils/Avions/importer_avions.py` (Unreal) ; la commande est en tête de chaque script. Sans eux, le jeu marche avec une silhouette en blocs.

### Practica - Texturizado con Substance Painter
[« Practica - Texturizado con Substance Painter »](https://sketchfab.com/3d-models/practica-texturizado-con-substance-painter-8046a0c79e2a4bd5b82b57ae1e09645c) par [MatiasMyma](https://sketchfab.com/MatiasMyma), sous licence [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/). Lien court : https://skfb.ly/6SyAT.
Avion du vaisseau Tank. Modifications : tourné, centré, mis à l'échelle et converti pour Unreal ; la forme et les textures sont celles de l'auteur. Fichier d'origine : `import/practica_-_texturizado_con_substance_painter.glb`, hors de ce dépôt, à installer comme le kit ci-dessus.

## Vaisseaux des mobs
« [LowPoly Spaceships Pack](https://opengameart.org/content/lowpoly-spaceships-pack) » (Ultimate Spaceships, mai 2021), par [Quaternius](https://quaternius.com), licence [CC0 1.0 (domaine public)](https://creativecommons.org/publicdomain/zero/1.0/).
Utilisés : Bob (Luciole), Dispatcher (Libellule), Spitfire (Vautour), Omen (Harpon), Challenger (Rapace), Pancake (Méduse), Executioner (Bourreau), Striker (Comète), Zenith (Salamandre), Insurgent (Forteresse), Imperial (Galion, Brasier). Modifications (`Outils/Avions/quaternius.py`) : tournés, centrés, mis à l'échelle. Les fichiers ne sont pas dans ce dépôt, comme les avions : décompresser le pack dans `import/mobs/quaternius/`, puis `monter_avions.py` et `importer_avions.py` avec `mob_bob mob_spitfire mob_imperial`.

## Textures du sol de l'archipel
« [Terrain textures pack (from Stunt Rally 2.3)](https://opengameart.org/content/terrain-textures-pack-from-stunt-rally-23) », adapté par CryHam pour Stunt Rally et publié par BrightSoul, à partir des textures de [Nobiax / yughues](https://opengameart.org/users/yughues) (« Free tiling textures pack »). Licence [CC0 1.0 (domaine public)](https://creativecommons.org/publicdomain/zero/1.0/).
Utilisées : `grass_ground`, `island_sand` et `desert_sand`, `mntn_brown`, `ground_cracks2`. Modifications (`Outils/Maps/textures_sol.py`) : réduites à 1024 x 1024, éclairage et couleur neutralisés (la teinte vient du jeu), relief de l'herbe et de la roche retourné.
