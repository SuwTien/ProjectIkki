# Fabriquer une map pour Project Ikki

Méthode suivie pour l'Archipel du Levant (`/Game/Maps/Archipel`), à reprendre pour les maps suivantes. Elle s'adresse à un Claude qui découvre le projet. « Ced » est l'auteur du jeu.

**À lire avant** : `CLAUDE.md` (règles de code et de travail), puis dans `ARCHITECTURE.md` la section « Niveaux Unreal ». Le détail de ce qui a été fait et mesuré est à la fin de `JOURNAL.md`, étapes 44a à 44c.

**Deux façons d'avoir une map**
- Une zone fabriquée par le code (Vallée verte, Canyon rouge) : une ligne de réglages dans `Data/Zones.csv`, rien à modeler.
- Un vrai niveau Unreal, comme l'archipel : c'est ce que décrit ce guide. Ced peut ensuite l'ouvrir et le retoucher à la main.

## 1. Avant de commencer

1. **Demander à Ced de quelle branche partir.** Ne pas supposer que `main` est à jour : le travail récent est souvent sur une autre branche. Si `Outils/Maps/texturer_archipel.py` n'y est pas, la branche est trop ancienne.
2. **Réserver un nom et un numéro de zone.** Un `.umap` est binaire : deux personnes ne peuvent pas modifier la même map en même temps, git ne sait pas les fusionner. Chacun sa map, dans son dossier.
3. **Ne pas modifier ce que l'archipel utilise** : `Archipel.umap`, `M_Archipel*`, `Content/Maps/Decor/`, et les fichiers `Data/*.csv` en dehors des lignes de la nouvelle map. On peut réutiliser les textures, les arbres et les rochers tels quels.
4. Savoir ce qui tourne où : le relief, les formes et l'aperçu se calculent n'importe où (Node, Python). Les scripts `.py` qui importent `unreal`, la compilation et les essais demandent Unreal 5.9 sur le PC Windows.

## 2. Règles d'une map

- **Toujours du relief au-delà de la limite de vol.** Le mur invisible est à 20 m du bord du terrain. Si la terre va jusqu'au bord, on voit la tranche puis le vide : Ced a trouvé ça « très, très moche ». Soit la mer entoure tout, soit un décor lointain prolonge le relief et se perd dans la brume (étape F).
- **Fluidité d'abord** : c'est un jeu en ligne. Mesurer la carte graphique avant et après chaque étape. L'archipel complet est entre 3,5 et 4,6 ms par image en 1920 x 1080 sur une RTX 2080 Ti, hors écran. Rester sous 6 ms.
- **Léger** : mer = un grand plan avec un matériau animé, pas le plugin Water. Nuages = un matériau, pas les nuages volumétriques. Arbres = instances de l'outil Feuillage.
- **Rien sur le réseau** : le niveau est le même fichier chez tous, les nuages et la mer sont calculés par chaque machine.
- **Des coins différents** : l'archipel en a six (plage du départ, lagon, aiguilles, île du canyon, volcan, épave), chacun avec une façon de voler. Un repère se voit de loin (le volcan). Garder un départ plat et dégagé.
- **Noms et univers originaux.** Tout modèle, image ou son d'un autre auteur va dans `CREDITS.md` et sur la ligne de crédits de l'accueil (`SIkkiHomePage.cpp`), même en domaine public. Un fichier qu'on n'a pas le droit de redistribuer reste hors du dépôt, qui est public.
- **Une étape à la fois.** Ced donne son accord, l'étape est faite, il essaie, puis on passe à la suivante. Un commit par étape, une entrée dans `JOURNAL.md` avec ce qui a été vérifié et ce qui ne l'a pas été.

## 3. Repères et unités

| Où | Unité | Axes |
|---|---|---|
| Unreal | cm | X = est, **Y = sud**, Z = haut, mer à Z = 0 |
| Relief en code (`*_relief.mjs`) | m | x = est, **y = nord** |
| `Data/*.csv` et `decor/*.json` | m | X = est, **Y = sud**, depuis le centre |
| Formes `.glb` | m | X = est, Y = haut, Z = sud |

L'erreur la plus facile est d'oublier de changer le signe entre nord et sud.

Taille de l'archipel : 10 km de côté, relief de 1009 x 1009 points (le nombre doit valoir 126 x N + 1), hauteurs sur 16 bits avec `SCALE_Z = 500`, soit de -1280 à +1280 m. Plafond de vol : 4500 m. Pour une autre taille, changer ces valeurs partout où elles sont répétées (tableau de la section 5).

## 4. Les étapes

### A. Le plan, avec Ced
Dessiner la map vue de dessus et quelques vues en vol : coins à visiter, niveau des mobs par coin, pad, portails, chemin vers les autres maps. Attendre son accord avant de coder. Le relief en code peut déjà servir à ces images.

### B. Le relief
1. Écrire une fonction `height(x, y)` dans `<map>_relief.mjs`, sur le modèle d'`archipel_relief.mjs` : chaque île ou montagne est une formule, on garde la plus haute.
2. L'exporter : `node <map>_relief_exporter.mjs <map>.r16`.
3. La regarder avant Unreal, avec l'aperçu :
   `node apercu/apercu.cjs archipel.r16 apercu/vues_archipel.json images/ decor/Lointain.glb` (le dernier fichier est facultatif). Il montre le relief, les matières et les nuages, avec une lumière approximative et sans arbres ni rochers. Il est prévu pour 10 km et 1009 points.

### C. Le niveau
1. Fermer Unreal, compiler l'éditeur : les scripts utilisent le module `IkkiEditor`.
2. Lancer la copie de `creer_archipel.py` pour la nouvelle map. Elle crée le paysage, la mer, le soleil, le ciel, la brume, les nuages et le départ de Play. **Elle refuse de tourner si le niveau existe**, pour ne jamais effacer le travail de Ced.
3. Brancher la map dans le jeu (section 6).

Commande, la même pour tous les scripts Unreal :
```
J:\UNREAL\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe <projet>/ProjectIkki.uproject -ExecutePythonScript=<projet>/Outils/Maps/<script>.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -RenderOffscreen
```

### D. Le décor
1. Formes : `decor_formes.mjs` les fabrique par le code et écrit des `.glb`. Places : `decor_places.mjs` les tire au hasard, avec des règles (altitude, pente, distance au pad, au portail et au départ).
2. `poser_decor.py` pose les rochers comme des acteurs, à déplacer à la souris, et plante les arbres avec l'outil Feuillage, à la hauteur mesurée du sol. Règles d'arbres de l'archipel : palmiers sous 13 m, arbres ronds sous 130 m, sapins jusqu'à 420 m, rien si la pente dépasse 0,5, forêts regroupées par un bruit.
3. Rochers et épaves : collision sur leur vraie forme. Vérifier que le passage des arches est libre.

### E. Les troncs
`troncs.py` rend les troncs solides et laisse le feuillage traversable (choix validé par Ced). Les capsules suivent le tronc : reprendre les mesures de `decor_formes.mjs`.

### F. Au-delà du bord
Si de la terre touche le bord : `archipel_lointain.mjs` calcule un seul maillage qui prolonge `height` sur 8 km puis redescend dans la mer, et `poser_lointain.py` le pose, sans collision, avec des arbres de plus en plus rares. Les points du bord reprennent exactement les hauteurs du `.r16`. La brume qui le cache est `MIST` (`ikki_materiaux.py`), utilisée aussi par la mer.
Pour une map entourée d'eau, cette étape est inutile : le fond (-60 m) est caché par la mer.

### G. Matières et ciel
- `ikki_sol.py` : le sol choisit sa matière selon la hauteur et la pente, donc il s'adapte quand on sculpte. Les textures n'apportent que le grain et le relief, la teinte vient du code. Pour une autre ambiance (neige, désert), changer les couleurs et les seuils dans une matière propre à la map.
- `textures_sol.py` prépare les textures (moyenne ramenée au gris, grandes taches effacées, vert du relief retourné si besoin). Le pack CC0 utilisé contient aussi neige, sable et roches de canyon : lien dans `CREDITS.md`.
- `ikki_nuages.py` et `ikki_ciel.py` : nuages à 5200 m et leur ombre. Quantité : `COVER`.
- `texturer_archipel.py` refait les matières d'un niveau existant sans toucher au reste.

### H. Les mobs et la course
Pas encore faits sur l'archipel. `Data/Peuplement.csv` ne dit pas où placer les mobs : ils sont répartis au hasard sur toute la zone. Les mobs par coin demandent d'abord du code. Voir avec Ced où en est ce travail avant de s'y mettre.

## 5. Ce qui est commun, ce qui est propre à l'archipel

Les scripts ont été écrits pour une seule map. **Ne pas les copier en entier** : la règle du projet interdit d'écrire deux fois la même fonction. Au début de la deuxième map, sortir les valeurs de l'archipel des scripts communs et les passer en paramètres (nom du niveau, dossier, fichier de relief, taille), puis vérifier que les scripts marchent toujours pour l'archipel.

| Fichier | Commun | Propre à l'archipel, à rendre réglable |
|---|---|---|
| `archipel_relief.mjs` | `noise`, `fbm`, `ss` | `height`, `VOLCAN`, les îles |
| `archipel_relief_exporter.mjs` | l'écriture du `.r16` | taille, adoucissement du volcan |
| `creer_archipel.py` | mer, lumière, brume | `LEVEL`, `COUNT`, `SIDE`, `SCALE_Z`, soleil, départ |
| `decor_formes.mjs` | toutes les formes | rien |
| `decor_places.mjs` | les règles d'arbres | places des arches, aiguilles, pad, portail, départ, volcan |
| `ikki_decor.py`, `poser_decor.py`, `troncs.py` | les fonctions | `LEVEL`, `DECOR` ; `poser_decor.py` refuse si le dossier `Decor` existe déjà |
| `archipel_lointain.mjs`, `poser_lointain.py` | la méthode | côtés prolongés (ouest, nord, sud), `HALF`, `COUNT` |
| `ikki_materiaux.py` | tout sauf `MIST` | `MIST` : limite à 5000 m, côté ouest seulement |
| `ikki_sol.py` | lecture des textures, roche | dans `GROUND` : position du volcan, sommets clairs à l'ouest de -2500 m |
| `ikki_nuages.py`, `ikki_ciel.py` | tout | la direction du soleil est écrite dans les matériaux : un autre soleil demande d'autres matériaux |

Attention : `open_material` vide puis refait le matériau du même nom. Avec un nom déjà pris par l'archipel, c'est l'archipel qui change.

## 6. Brancher la map dans le jeu

- `Data/Zones.csv` : ajouter la ligne **à la fin**. Le numéro d'une zone est sa position dans le fichier, et les sauvegardes le gardent : ne jamais insérer, trier ni supprimer une ligne. `Niveau` = `/Game/Maps/<Map>`, `Taille` = côté en mètres, `Ordre` = place dans le warp shop. Avec un niveau, les colonnes de relief, de couleurs et de lumière ne servent pas.
- `Data/Portails.csv` : `Zone;Vers;X;Y`. Toujours l'aller **et** le retour : on arrive devant le portail qui ramène d'où l'on vient. `VILLE` désigne la ville. Un portail se tourne tout seul vers le centre.
- `Data/Pads.csv` : `Zone;X;Y;Cap`. Un pad mesure 120 x 80 m ; choisir un endroit plat, à environ 200 m d'un portail ou plus. La hauteur des pads et des portails est calculée.
- `Config/DefaultGame.ini` : ajouter `+MapsToCook=(FilePath="/Game/Maps/<Map>")`, sinon la map manque dans la release.
- Ces CSV se modifient aussi dans Excel par Ced : vérifier `git status` avant, garder le BOM, les points-virgules et la virgule décimale.

## 7. Pièges déjà rencontrés

- **Unreal doit être fermé** avant de compiler ou de lancer un script sur le niveau. S'il est ouvert, demander à Ced ; ne jamais le fermer de force.
- **Ced peut avoir retouché la map** : le niveau fait foi, pas les scripts. Regarder `git status` avant d'écrire dessus. S'il a sculpté tout au bord, le raccord du décor lointain est à refaire.
- **Nanite** s'active à l'import d'un `.glb`, et le jeu affiche une version allégée (96 000 triangles devenus 6 000). Le couper pour un maillage qui doit coller à un autre, comme `import_far`.
- **Mesure de collision juste après le chargement** : elle ne trouve pas les rochers, encore en préparation. Attendre quelques secondes.
- **Images** : en jeu, avec la commande `shot`. `HighResShot` montre un relief en escalier.
- **Brume d'Unreal** : sa couleur est noire par défaut, d'où une bande sombre à l'horizon.
- **Normale dans un matériau** : utiliser `VertexNormalWS`. `PixelNormalWS` dépend de la normale que le matériau calcule.
- **Turquoise de la mer** : la limiter aux fonds presque plats, sinon chaque rocher a une auréole.
- **Arêtes vives dans le relief** (brèche du volcan) : elles font des dents de scie à 10 m par point. Les adoucir avant l'export.
- **Nuages** : trop peu de pas donne des bords hachurés ; un détail qui ne change pas avec la hauteur fait des traînées. Ced voit encore de petits pics sur le dessus : à reprendre un jour, pas urgent.
- **Sauvegardes** : copier `Saved/SaveGames` avant de lancer le jeu pour un essai, et les remettre ensuite.

## 8. Vérifier avant de dire que c'est prêt

1. L'éditeur et le jeu en Shipping compilent.
2. Un vol de 60 s sans erreur dans le journal, temps par image avant et après.
3. Images en jeu : départ, au ras du sol, chaque coin, les quatre bords, vue du plafond de vol. Les regarder vraiment et corriger ce qui est laid.
4. Pads et portails au-dessus du sol, aller et retour essayés. Aucun arbre dans la mer, sur le pad ou devant le portail.
5. Les autres maps s'ouvrent toujours, l'archipel n'a pas changé.
6. Dire à Ced ce qui n'a pas été essayé. Sur l'archipel, il reste le jeu à deux et une release.
