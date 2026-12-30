# Project Ikki : document de conception

*Version 0.25, 19 décembre 2026. Relance de l'ancien « Projet PFH » (PirateFromHell, 2009-2010).*

Ce document rassemble trois sources :
- le document d'origine `ProjetPFH/svn/dev/ProjetPFH.txt` ;
- ce que fait réellement l'ancien code (lu sans modification) ;
- les contrôles décrits à l'oral par Ced le 19/12/2026.

L'ancien dossier `J:\DEV\CLAUDE\ProjetPFH` reste une archive en lecture seule.

---

## 1. Vision

Un jeu d'avion en 3D, **arcade**, en ligne, orienté **course et PvP**. Le gameplay s'inspire d'**AirRivals** : pilotage à la souris, nerveux, où l'habileté du joueur compte plus que la simulation.

**Ce n'est pas une copie** : les noms, les avions et l'univers seront originaux. Les références à d'autres jeux restent entre nous et ne vont pas dans le jeu.

Principe hérité de PFH : réduire le travail artistique en misant sur des lieux réutilisables et sur le multijoueur, qui fournit lui-même le contenu (courses, duels, batailles).

## 2. Univers et vie en jeu (repris de ProjetPFH.txt)

- 2 ou 3 **nations** s'opposent dans un monde découpé en **maps**.
- Les joueurs jouent seuls, en équipe ou en **guilde**.
- Les guildes sont redistribuées chaque mois entre les nations selon leurs performances, pour garder l'équilibre.
- Chaque pilote fait progresser son personnage en cumulant de l'expérience sur **4 avions différents**, rangés dans un **garage**.
- **Missions** solo, équipe, guilde ou nation.
- **Championnat** avec plusieurs modes : courses, duels, PvP, points stratégiques, capture de drapeau.

### Stratégie multijoueur
- Les meilleurs objets ne se gagnent qu'en PvP ou en mission collaborative.
- Même les perdants sont récompensés.
- Les aptitudes des avions se complètent pour pousser à jouer ensemble. Exemple : un joueur se « concentre » sur le radar et le partage avec son équipe, qui peut alors se concentrer sur une autre aptitude, comme la furtivité.
- Les stats du joueur évoluent beaucoup selon son activité sociale en multijoueur.

### Problème de conception déjà identifié
On ne peut pas se battre à la vitesse d'une course. Le document d'origine s'arrête sur ce point (« Un avion… »), qui reste à trancher (voir questions ouvertes).

### Orientation (Ced, 19/12/2026)
- Principe de type **MMO**.
- Surtout du **PvE**. Le **PvP ne doit jamais être obligatoire**.
- Le PvP reste un pilier important : il faudra trouver comment donner envie d'y aller sans l'imposer.
- **Canaux par map** : chaque map existe en plusieurs canaux (channels). En **canal sûr**, on ne croise pas d'ennemis. En **canal ouvert**, tout le monde se croise et le PvP est possible. Le joueur choisit son canal.
- **Récompenses : tout est gratifiant.** En PvE, on peut tout gagner. En PvP, même le perdant gagne des récompenses (moins que le gagnant), et le gagnant en gagne beaucoup plus. Le PvP rapporte donc davantage, sans réserver les meilleurs objets à ceux qui le font.
- **Abondance** (Ced, 21/12) : beaucoup de crédits, d'objets et de diversité ; on drope en quantité, avec des dizaines de façons de farmer. Le joueur est toujours récompensé. L'équilibrage viendra plus tard.

## 3. Pilotage et contrôles

### Description de Ced (19/12/2026)
| Action | Contrôle |
|---|---|
| Diriger l'avion | **Souris**. L'avion **s'incline** dans les virages |
| Horizon automatique | Actif par défaut : l'avion revient à plat tout seul |
| Mode libre (sans horizon auto) | **X** bascule entre les deux modes |
| Strafe latéral | **Q** (gauche) / **D** (droite) |
| Tonneau d'esquive | **Double strafe** (deux appuis rapides du même côté) |
| Boost | **Espace**, réserve limitée : on donne de petits coups de boost (« phaser ») pour gagner de la vitesse |
| Canon (visée manuelle) | **Clic gauche** |
| Missiles autoguidés | **Clic droit** |
| Vitesse rapide | **Z** maintenu |
| Vitesse lente | **S** maintenu |
| Skills | Barre de raccourcis, touches **1 à 0** (10 cases) ; **K** ouvre la fenêtre des compétences |
| Vitesse normale | Aucune touche |
| Caméra arrière | **R** maintenu : vue arrière ; on revient à la vue avant en relâchant |
| Caméra libre | Pendant que **R** est maintenu, la souris dirige la caméra autour de l'avion, et **l'avion vole tout droit** (il ne tourne plus) ; tout le reste reste actif (vitesses, strafe, tonneaux, tirs), seule la direction à la souris est suspendue |
| Remise à l'horizon | En mode libre, **R maintenu** : l'avion revient tranquillement vers l'horizontale (225°/s, réglable) |

**Vitesses (précisé par Ced le 19/12/2026)** : quatre vitesses. S maintenu, vitesse lente ; aucune touche, vitesse normale ; Z maintenu, vitesse rapide ; Espace, boost, dans la limite de la réserve. **Inertie** (Ced, 30/12/2026) : Z ou boost relâché, l'avion ralentit doucement ; avec S, il freine vraiment. **Marche arrière** : ce n'est pas une vitesse de tous les avions, mais un **skill** de certains vaisseaux. Quand ce skill est activé (touche 1 à 4, il s'active et se désactive), appuyer sur S fait reculer au lieu de ralentir.

Clavier **AZERTY, touches ZQSD** (pas les flèches). Confirmé par Ced : Q/D = strafe, R = caméra arrière, X = horizon automatique on/off. **Pas de roulis manuel** : l'inclinaison vient des virages à la souris, et le tonneau d'esquive (double Q ou D) suffit.

### Rase-mottes et sensation de vitesse (Ced, 19/12/2026)
- La **vitesse maximale possible** est la plus haute **au ras du sol**, et elle baisse à mesure qu'on prend de l'altitude.
- But : pas un rase-mottes permanent, mais de **courtes plongées près du sol** (« petits bonds ») pour reprendre de la vitesse, comme une sorte de boost naturel. Le boost (Espace) reste en plus.
- À équilibrer : durée utile, perte de vitesse en altitude, risque de collision.
- **Rendu de vitesse** surtout près du sol : tremblement de caméra, traînées, champ de vision qui s'élargit.

### Ce que l'ancien code contient déjà
- Touches configurables dans `commande.cfg` : VueArriere=R, Boost=ESPACE, Frein=S, RollLeft=Q, RollRight=E, AutoBalance=X, StrafeLeft=A, StrafeRight=D, MenuMap=F7, MenuPerso=C, Aide=F1, Pause=B, Son=F8.
- Pilotage souris avec tangage, lacet et roulis (`PersoTypeAvion.h`, environ 28 Ko).
- Modèle de vol arcade : vitesse normale à 60 % de la vitesse max, accélération et décélération vers une vitesse cible, traînée, portance, gravité, maniabilité qui varie avec la vitesse (plus vite, on tourne moins en tangage mais plus en lacet).
- Boost avec une réserve de temps (10 s) et un état « overboost ».
- Caméra dont la distance dépend de la vitesse, et vue arrière.

## 4. Combat (description de Ced, 19/12/2026)

- **Missiles** (**clic droit**) : un grand cercle au centre de l'écran sert de zone de verrouillage. Tout ennemi qui s'y trouve est ciblé automatiquement, et les missiles partent autoguidés vers lui.
- **Canon** (**clic gauche**) : visée manuelle avec un petit réticule qu'il faut amener sur l'avion ennemi.
- Rien de tout cela n'existe dans l'ancien code.
- **Zone de visée (précisé par Ced le 20/12/2026)** : un cercle au centre de l'écran marque la zone de visée. Un ennemi à portée dans cette zone est touché par le canon ; un missile tiré quand il y est le verrouille et le suit. **Chaque arme a son propre angle de visée** (chaque canon, chaque missile), donc sa propre taille de cercle. Les missiles multi-cibles sont un cas à part, à définir.
- **Grand cercle (Ced, 20/12/2026)** : c'est la zone où se déplace le curseur de la souris, grande (de la moitié aux trois quarts de la hauteur de l'écran). Visible au début, à terme plutôt invisible. Un ennemi dans ce cercle (champ de vision) porte un **carré**. Hors du cercle, une **petite flèche** au bord indique sa direction ; s'il nous cible, la flèche est **grosse**.
- **Visée très arcade (Ced, 20/12/2026)** : le cercle de visée reste **au centre de l'écran** ; l'avion doit donner l'impression de viser le centre. Si un ennemi est dans ce cercle et à portée, le cercle passe **au rouge** et le canon **touche à coup sûr** : aucun calcul de trajectoire des balles.
- **Ciblage (Ced, 20/12/2026)** : pour être touchée, une cible doit d'abord être **ciblée**. Quand elle est dans le cercle de visée, **Maj (Shift)** la cible. Sans ciblage, le canon ne la touche pas et les missiles ne la suivent pas. On ne touche donc pas tout le monde. Une cible ciblée **reste ciblée** quand elle sort du cercle, jusqu'à sortir de portée ; Maj sur une autre cible dans le cercle **change de cible** ; Maj quand le cercle est vide **annule** le ciblage.
- **Portée du canon et du radar (Ced, 29/12/2026)** : le radar a deux portées, une pour le canon et une pour les missiles ; on verrouille jusqu'à la plus grande. On peut canonner jusqu'à la portée canon du radar, avec n'importe quel canon. Jusqu'à la portée du canon, la précision est entière ; au-delà, elle baisse avec la distance et les balles manquent la cible. Un joueur qui met beaucoup de précision sur son canon touche donc plus loin que sa portée.
- **Cible ciblée** : affichée avec un **gros triangle** rouge (et sa vie), pour toujours savoir où elle est.
- **Bombardier** (classe B) : son canon et ses armes marchent comme ceux des autres (ciblage obligatoire), mais ils sont **faibles**, au niveau d'un vaisseau de support. Sa force, ce sont ses **skills de bombardement**, beaucoup plus puissants, qui se passent de ciblage : le tir part **tout droit** (bombardement aérien) ou **vers le sol** (bombardement terrestre) et peut toucher plusieurs ennemis. Il peut quand même cibler pour repérer un ennemi.
- **Skills armés (Ced, 20/12/2026)** : un skill s'arme avec sa touche (1 à 4) ; il se désarme une fois utilisé, ou si on rappuie sur sa touche. Exemple du bombardier : bombardement terrestre armé, le prochain tir est un tir spécial vers le sol qui touche tout ce qu'il croise ; bombardement aérien, le tir part tout droit et touche aussi tout ce qu'il croise.
- **Jauges** : vie, skill, bouclier, boost en jauges plus tard ; pour l'instant le texte suffit.

### Classes d'avions (point de départ, 19/12/2026)

Quatre classes comme esprit de départ : **chasseur**, **bombardier**, **support** et **tank**. Lettres provisoires : **C** chasseur, **B** bombardier, **S** support, **T** tank (pas prioritaire).

**L'armure (la coque) donne la classe** (Ced, 21/12) : armure de tank = avion tank, avec les skills de tank ; armure de bombardier = skills de bombardier, etc. Le moteur et l'électronique doivent être de la même classe. Canon standard pour chasseur, bombardier et support, canon à part pour le tank ; missiles guidés pour chasseur et support, missiles non guidés à part pour le bombardier et pour le tank (Ced, 28/12). On ne change de coque qu'en ville, avec la touche I ou au hangar ; les pièces, en ville ou posé sur un pad (pas en vol ; Ced, 27/12 et 29/12), et une armure est toujours montée (accord de Ced, 21/12). **Depuis le 27/12, les armures sont devenues des vaisseaux** qu'on achète et qu'on garde au hangar (étape 31).

**Classes non figées** : on n'est pas enfermé dans le type choisi au départ. En **changeant de coque**, le joueur peut changer le type de son avion et **redistribuer ses points** dans ce nouveau type.

**Obtenir une coque** : les trois façons à la fois. On la **trouve**, on l'**achète** ou on la **débloque en progressant**. Par exemple, tous les 10 niveaux, on débloque une nouvelle coque, une amélioration de sa coque ou un nouveau type de coque. L'équilibrage et le système de stats seront les nôtres, à discuter plus tard.

| Classe | Canon | Missiles | Particularités |
|---|---|---|---|
| Chasseur, support | Standard | Autoguidés (verrouillage dans le cercle) | |
| **Bombardier** | Standard | **Tir droit**, explosent à proximité | |
| **Tank** | À part : plus de portée, un peu plus de dégâts | **Tir droit**, explosent à proximité | Reste un avion, mais ses compétences deviennent beaucoup plus fortes quand il est **posé au sol** |

**Tank posé au sol** : il peut toujours se déplacer, mais certaines compétences le rendent **immobile**, comme une **tourelle**, soit d'attaque, soit de défense. Exemple : déployer un **bouclier**.

Le **chasseur** peut enchaîner les tonneaux d'esquive presque sans temps de recharge (voir section 7).

### Deux façons d'éviter un tir (Ced, 19/12/2026)
1. **Le tonneau** (double Q ou D) : une esquive d'habileté. Un missile esquivé à temps est toujours évité. Le tonneau n'esquive que les missiles, pas le canon (Ced, 28/12/2026).
2. **La stat d'évasion** du vaisseau : une chance d'esquiver un tir qui touche, comme une stat de jeu de rôle. **Simple chance au hasard, sans règle contre les séries** (décision de Ced : on ne complique pas). Un plafond reste possible à l'équilibrage.

## 5. Progression du pilote et de l'avion (dans l'ancien code)

- **Personnage** : niveau, expérience, points de stats à répartir entre accélération, vitesse, maniabilité (turning) et boost.
- **Avion** : niveau, enchantement, stats calculées depuis celles du pilote.
- **Équipement** par avion, en 4 emplacements : moteur, fuselage, ailerons, boost. Chacun existe en variantes *lente*, *maniable*, *rapide* et *course*.
- Types d'avion prévus : chasseur et bombardier.
- Sauvegarde locale dans `persoSave.cfg`.

### Progression voulue (Ced, 21/12/2026)

- **Barre de skills** sur les touches 1, 2, 3, 4, 5… : personnalisable, défilable, mémorisée pour chaque classe.
- **Deux sortes de points** : chaque niveau gagné donne des **points de compte** (utilisables avec toutes les classes) et des **points de la classe jouée**. Exemple : 10 niveaux en support puis 10 en tank = 20 points de compte + 10 points support + 10 points tank.
- **Liberté totale** pour répartir les points (moteur, armure, bouclier, skills...), avec un minimum garanti par l'objet monté.
- **Redistribuer** ses points : contre des crédits du jeu, ou grâce à des missions.
- **Jeu gratuit** : on ne paie que le cosmétique et le confort (rangements d'inventaire), jamais ce qui rend plus fort.

### Pilote et avions (Ced, 27/12/2026, étape 31b)

Ces règles remplacent celles de l'étape 23 plus bas quand elles se contredisent.
- **Un seul niveau : celui du pilote**, quel que soit l'avion. Il ouvre les vaisseaux et les compétences. **1 point par niveau** (100 au maximum), une seule répartition pour tous ses avions.
- **Huit stats** : attaque, précision, réact (écrite -50 % en vert : divise par 2 le temps entre deux tirs, 50 au plus), évasion, défense, vie, bouclier, Flux. `Data/Stats.csv` dit ce que donne un point.
- **Forces et faiblesses** (Ced, 27/12, 22h59) : tout cela est porté par l'avion lui-même.
  - Chasseur : beaucoup d'évasion, pas mal d'attaque, peu de défense.
  - Bombardier : pas mal d'attaque, un peu de défense, un petit peu d'évasion.
  - Support : beaucoup de défense, évasion moyenne, peu d'attaque.
  - Tank : beaucoup de vie, de bouclier et de défense, très peu d'évasion.
- **Hybrides** : pièces et compétences des deux classes, stats entre les deux avec un total un peu plus bas.
- **Chaque avion a sa fiche** (`Data/Fiches.csv`) : ce qu'il vaut sans aucun point, son vol, et combien il fait rapporter chaque point (coefficient). Exemple : 20 points d'évasion donnent +6 % dans le Chasseur et +4 % dans le Support.
- **Les bonus s'additionnent, ils ne se multiplient jamais entre eux.** Le but du joueur : chercher des petits pourcents partout pour arriver à une grosse évasion, une grosse attaque ou une grosse défense.
- **Quand on débloque les vaisseaux** (Ced, 27/12 22h56) : purs et hybrides alternent, du nouveau tous les 5 niveaux. Les 4 types aux niveaux 1, 10, 20, 30… ; les 6 hybrides (tous les mélanges de deux types) aux niveaux 5, 15, 25, 35… Cinq évolutions par vaisseau, c'était trop pauvre. Les derniers purs arrivent au niveau 90 et les derniers hybrides au niveau 95 (Ced, 23h17), rien au niveau 100 : 10 générations de purs (40) et 10 d'hybrides (60), soit 100 vaisseaux. Il faut toujours les crédits en plus ; le Chasseur de niveau 1 est offert. **Un seul modèle 3D par type** (Ced, 22h56), soit 10 en tout (4 purs, 6 hybrides) : une nouvelle génération garde la forme et change éventuellement de skin. Plus tard, éventuellement (Ced, 22h57) : 3 modèles par type (jusqu'au niveau 30, de 30 à 60, puis au-dessus).
- Les chiffres sont des exemples à régler ; ce qui compte est que la mécanique soit là.
- Maîtrises (étape 45, `Data/Maitrises.csv`) : 100 niveaux gagnés à l'usage, vite au début puis très long, gardés avec le pilote dans tous ses avions. Environ 10 % au niveau 100, en addition. Le joueur voit son niveau et sa barre, et ce que ça rapporte au survol. Équilibrage plus tard dans Excel.
- Suite prévue : combat (précision, plafonds), pièces complètes (préfixe, suffixe, enchantements dont on choisit la stat ; raté = l'objet ne perd rien), avions de plus haut niveau et hybrides.

### Règles des niveaux (Ced, 22/12/2026, étape 23)

- Chaque avion (classe) monte de niveau séparément, jusqu'au niveau 100. **Pas de niveau de joueur** (Ced, 22/12 19h30). Chaque niveau donne **5 points** à placer : **500 points** au maximum (`Data/Niveaux.csv`, colonne Points).
- Les points vont dans les stats : **attaque, défense, évasion, vie** (et **Flux** quand la jauge existera). `Data/Stats.csv` donne, **pour chaque classe**, la valeur de chaque stat à 0 point et à 500 ; le jeu calcule entre les deux.
- Profils (Ced) : chasseur beaucoup d'attaque et d'évasion, très peu de défense ; bombardier moyen partout ; tank fort en attaque et défense, peu d'évasion, beaucoup de vie ; support beaucoup de défense, très peu d'attaque et d'évasion, beaucoup de Flux ; Flux moyen pour les autres.
- **Plafonds** (Ced, 28/12, 11h03) : la défense du vaisseau, celle des points du pilote, celle des compétences et plus tard celle des enchantements s'additionnent, et le total ne dépasse jamais **80 %**. Même plafond pour l'évasion (choix de Claude). Colonne Maximum de `Data/Stats.csv` ; vide = pas de plafond.
- **Préfixes, suffixes, enchantements** (Ced, 27 et 28/12, étape 37) : toute pièce, vaisseau compris, peut en avoir. Préfixe et suffixe viennent de cartes trouvées en butin (une carte de chaque sorte), au résultat surprise (Ced, 29/12) ; l'enchantement se fait niveau par niveau sur la stat qu'on choisit. Tout s'additionne. Un raté ne fait rien perdre à la pièce pour l'instant. Valeurs à équilibrer plus tard dans les tableaux.
- La répartition est **gardée pour chaque vaisseau**.
- **Reprendre un point** (bouton « − », au hangar) : **gratuit pour l'instant** (Ced, 27/12, 23h00 : une ligne à 0 dans `Data/Reprise.csv`). Prévu plus tard : que cela coûte quelque chose, pour faire réfléchir même un joueur riche : `Data/Reprise.csv` donne le prix par palier de points déjà repris avec le vaisseau (crédits ou n'importe quel objet, et la quantité). Idée de Ced : une ressource à farmer, celle des mobs de base pour les 20 premiers points, celle de mobs plus forts ensuite. Prix essayés avant : 50 crédits, puis 150 après 20 points, 400 après 50. Placer un point (« + ») reste gratuit.
- Les **compétences s'achètent** (Ced, 22/12 20h30 et 28/12 10h59) à la boutique de compétences : un niveau de compétence tous les 10 niveaux du pilote (1, 10, 20, 30, 40), en crédits. La boutique ne propose que le prochain niveau à acheter, jamais ceux qu'on a. Un achat sert dans tous les avions qui peuvent lancer la compétence. Un groupe (Renfort) lance chaque buff au niveau acheté, et saute ceux qui ne le sont pas.
- Choix provisoires (faciles à changer) : l'XP d'un mob va à la classe pilotée par celui qui l'abat (colonne XP de `Mobs.csv`), on ne perd rien en mourant ; on reprend ses points au hangar seulement, contre un prix (voir plus bas ; partout dans l'éditeur pour tester).
- **Flux** (étape 24, nom gardé par Ced) : jauge que chaque compétence consomme (colonne Flux de `Competences.csv`), rechargée seule en vol (`Data/Flux.csv`, par classe), agrandie par les points (stat FLUX : 100 au départ, 200 à 500 points, 300 pour le support). Support : jauge plus grande et recharge plus rapide.

## 6. Contenu technique existant (prototype 2010)

- **Scènes** : écran de départ, ville (hub), vol libre et vol en course.
- **Course** : points de passage (le prochain s'affiche en vert), compteur de tours (`CourseManager.h`).
- **Interface** : HUD de vol, menus du personnage, de la carte, d'aide et des contrôles (CEGUI).
- **Rendu** : terrain, skybox, eau Hydrax, particules.
- **Son** : OpenAL, sons liés à la map.
- **Collisions** : boîtes englobantes et terrain seulement, sans collision avec les modèles 3D (choix assumé dans le document d'origine).

### Pas encore fait
- Réseau et multijoueur : rien.
- Combat aérien : rien (voir la section 4 pour le design prévu). Les classes `Monstre`, `Tech` et `Heros` viennent d'un ancien jeu de rôle et ne servent pas.
- Nations, guildes, missions, championnat, garage de 4 avions : seul un avion est géré.
- Physique Bullet : prévue, puis désactivée.

### Pile technique d'origine
C++, Ogre3D 1.6 environ, OIS, CEGUI (thème TaharezLook), Hydrax, OpenAL/ALUT. Compilation avec Visual Studio (projet « wipeout ») et autotools sous Linux. Presque tout le code est dans des fichiers `.h`, avec un seul `CFH_main.cpp`.

## 7. Décisions

- **Moteur : Unreal Engine 5.9** (choix de Ced, 19/12/2026 au soir, à la place de Godot choisi plus tôt le même jour). Code en **C++**, avec des Blueprints seulement pour les réglages et l'assemblage dans l'éditeur. L'ancien code Ogre sert de référence, notamment le modèle de vol de `PersoTypeAvion.h`. Unreal gère nativement le réseau (réplication, serveur dédié), ce qui servira pour le multijoueur.
- **Tonneau d'esquive** (précisions de Ced, 19/12/2026) :
  - Délai entre les deux appuis de Q ou D : une plage réglable, d'un délai très court à un délai raisonnable. Les valeurs exactes se régleront en testant.
  - Temps de recharge avant de pouvoir refaire un tonneau : oui, en général.
  - Exception : la classe **chasseur** a un temps de recharge beaucoup plus court, voire nul, pour **enchaîner les tonneaux**.
- On avance par petites étapes, chacune testée par Ced avant de passer à la suivante.

## 8. Plan par étapes (Unreal)

Chaque étape est petite. Ced la teste sur son PC avant de passer à la suivante.

0. **Projet vide** : projet Unreal C++ « ProjectIkki » (modèle Blank), qui compile et s'ouvre dans l'éditeur.
1. **Vol de base** : un avion en forme simple au-dessus d'un sol ; souris pour diriger, inclinaison dans les virages ; Z / S / rien pour les trois vitesses (Enhanced Input).
2. **Horizon et boucles** : on doit pouvoir faire une **boucle complète** (aujourd'hui le nez est bloqué à 80°), même avec l'horizon automatique, qui ne remet l'avion à plat qu'une fois la manœuvre finie. X pour le mode libre, R maintenu pour remettre à plat en mode libre.
3. **Esquives et vitesse** (strafe Q/D fait le 19/12 ; le reste codé le 20/12) : tonneau au double appui avec temps de recharge réglable, boost sur Espace avec réserve, bonus de vitesse en rase-mottes.
4. **Caméra** (codée le 20/12) : R maintenu = vue arrière très rapide (caméra devant l'avion), la souris tourne la caméra sur 360°, l'avion va tout droit, et se remet à plat en mode libre. R relâché = retour en vue normale.
5. **HUD** : grand cercle de la souris, cercle de visée central (rouge si un ennemi est visé), carré et flèches sur les ennemis, jauge de boost. **Deux cercles** (demande de Ced) : un grand cercle où se déplace le curseur de la souris, et un cercle central de visée dont la taille dépend de l'arme (voir section 4).
6. **Canon** au clic gauche, avec quelques cibles.
7. **Missiles** au clic droit, avec le verrouillage.
8. **Course** à points de passage, comme dans l'ancien jeu.

9. **Réseau à deux** (priorité n°1, lancé le 20/12 avec l'accord de Ced), en petites étapes :
   - 9a. **Se voir voler** : chaque joueur pilote son avion sans attendre le serveur ; les autres avions glissent en douceur. Même terrain partout.
   - 9b. **Combat en ligne** : les autres avions deviennent des cibles ; tirs et missiles vus par tous ; le serveur décide des dégâts, en tenant compte de ce que le tireur voyait, et le tonneau fait à temps sur l'écran de celui qui esquive compte.
   - 9c. **Deux PC** : héberger ou rejoindre une partie depuis le jeu empaqueté, puis une release à donner.
   - 9d. **Contrôles du serveur** : refuser les vitesses et téléportations impossibles (anti-triche de base).

10. **Menu d'accueil et Steam** (demande de Ced, 20/12) : Héberger, Rejoindre (liste d'amis Steam, on rejoint un ami), Jouer seul, Réglages (sensibilité de la souris), Quitter. Interface en C++ avec une charte graphique réutilisable (`UI/Kit`), base de tous les futurs écrans.
11. **Hangar** (fait le 20/12) : page de menu avec le vaisseau au centre, équipement et boutiques. Ced (20/12, après test) : on ne peaufine pas cette interface, car le vrai hub sera une **ville simple où l'on marche** avec des boutiques (MMO très simple, sans systèmes compliqués). Ce qui compte côté interface : un **inventaire en fenêtre à cases**, avec des icônes qu'on déplace (l'équipement de gauche du hangar deviendra cette fenêtre).
12. **Portails (warp)** (Ced, 20/12) : un grand cercle ; on passe dedans et on arrive, après un petit chargement, dans une autre zone ou en ville. Effets spéciaux plus tard. Deux zones pour commencer (Vallée verte, Canyon rouge), un portail violet vers l'autre zone et un portail doré vers la ville (pour l'instant le menu). En ligne, le groupe voyage ensemble (un seul hôte).
13. **Inventaire et objets** (Ced, 20/12) : fenêtre à cases ouverte par **I**, icônes à glisser-déposer (copier-coller plus tard), une case d'équipement par type. Objets rangés **une liste par type** (Canons, Missiles, Moteurs, Blindages, Électronique), fichiers Excel dans `Data/Objets/` : colonnes Id, Nom, Classe (C, B, S, T, ou * pour tous), Niveau, Valeur, Prix, Couleur, Description. Pour commencer, un objet par classe dans chaque liste (plusieurs niveaux ensuite). Missiles : un missile commun à tous sauf le tank, qui a son canon et ses missiles à lui. Chaque boutique du hub vend une liste (boutique Moteurs = les moteurs...).

14. **Objets utiles** (Ced, 21/12) : blindage, moteur et électronique = un par classe ; canon et missile = un seul modèle pour tous, le tank se distinguera par ses skills. Colonne Classe : une ou plusieurs lettres (« CBS ») ou *.
   - 14a. **Classe et effets** : l'armure montée donne la classe (changée au hangar) ; objets d'une autre classe grisés et refusés ; la Valeur change l'avion (dégâts, vitesse, vie, portée).
   - 14b. **Crédits, drops et achat** : 1 000 crédits de départ ; un mob ou une cible abattu lâche une caisse (crédits, parfois un objet), ramassée en passant dedans ; butin réglé dans `Data/Butin.csv` (plus tard, chaque fiche de mob nommera sa table) ; achat en boutique. Revente plus tard. Craft : plus tard, une chose à la fois (Ced).

15. **Bords et mobs** (Ced, 21/12, avant la 14b) :
   - 15a. **Bords de la map** : murs invisibles et plafond ; l'avion rebondit dessus. Les mobs ne sortent pas et ne traversent pas le sol.
   - 15b. **Mob volant** : une vingtaine par zone (réglable), balade au-dessus du relief, ciblable, abattu puis réapparition. Ne tire pas encore.
   - 15c. **Mob au sol** (qui roule ou marche), sur la même base.

16. **Craft** (Ced, 21/12) : matériaux (`Data/Objets/Materiaux.csv`, non montables, empilés jusqu'à 99 dans le sac), lâchés par les mobs et les cibles (`Butin.csv`) ; recettes dans `Data/Recettes.csv` (résultat, crédits, ingrédients) ; page Atelier au hangar. Tout s'enrichit dans Excel, sans toucher au code.

17. **Fiches de mobs** (Ced, 21/12, fait) : `Data/Mobs.csv` + `Data/Peuplement.csv`. Reste à venir dans la fiche : **une base de mobs à décliner**. Une fiche par type de mob (comme les listes d'objets) : nom, silhouette, volant ou au sol, vitesse, virage maximal, vie, dégâts, skills, butin ; chaque zone liste ses mobs. On pourra les équiper comme les avions.

25. **Deux zones vraiment différentes** (Ced, 22/12) :
   - 25a. Zones et portails sortis du code : `Data/Zones.csv` (relief, plateaux et falaises, couleurs du sol par hauteur, soleil, brume, accès depuis la ville) et `Data/Portails.csv` (place et destination de chaque portail). On passe d'une zone à l'autre par les portails, et on arrive devant le portail du retour : les zones se raccordent logiquement. Vallée verte en plein jour, Canyon rouge en plateaux en fin de journée.
   - 25b. Décor propre à chaque zone (arbres et rochers dans la Vallée, pitons et arches dans le Canyon) à la place des piliers gris.
   (25a validée le 22/12 ; 25b mise de côté : c'est surtout du visuel, les graphismes viendront plus tard.)
26. **Ville** (Ced, 22/12) : type MMO, tous les joueurs dans la ville avec un **petit personnage** simple (on marche, pas de saut). Ville à plat (escaliers et hauteurs éventuellement plus tard), boutiques alignées dans des murs autour d'une **place bien dégagée** où les joueurs se retrouvent. Découpage :
   - 26a. La ville et le personnage : place centrale, rues bordées de murs (futures boutiques), personnage en formes simples (ZQSD, souris = caméra derrière lui), joueurs visibles entre eux ; portail doré des zones -> ville, portail en ville -> Vallée ; « Jouer » mène en ville ; le menu d'accueil reste pour héberger, rejoindre, jouer seul.
   - 26b. Boutiques encastrées dans les murs, un marchand derrière chaque comptoir : canons, missiles, armures, moteurs, bric-à-brac (tout le reste), compétences ; aussi rachat, atelier et hangar. Un grand plan invisible devant : on clique dessus, même d'un peu loin (ou E). **Coffre commun** à tous les personnages du joueur au milieu de la place (Ced, 23/12) ; le reste de la progression est propre à chaque personnage. Tout est dans `Data/Boutiques.csv`.
   - 26c. **Warp shop** (Ced, 25/12) : un marchand avec la liste des maps, on clique et on y va (colonne Ville de Zones.csv). Les maps se débloquent petit à petit, pour chaque personnage (colonne Ouverte = accessible dès le départ) ; les deux premières sont ouvertes ; plus tard, marchand de téléportation payant vers les autres villes et zones déjà débloquées.
   Ensuite : une interface rangée.
27. **Accueil et personnages** (Ced, 22/12) : on lance le jeu, on choisit son personnage (le dernier choisi est mémorisé), puis Solo, Héberger ou Rejoindre, et on arrive en ville. Page d'accueil : noms à gauche, personnage qui tourne au milieu, les trois boutons à droite, Nouveau / Réinitialiser / Effacer en bas. « Nouveau » ouvre une pop-up avec la liste des personnages (Manny et Quinn pour commencer) ; le choix est définitif. Peu de personnalisation du personnage : ce sont les avions qu'on personnalisera. Plus tard, le personnage viendra du serveur.
28. **Formations** (Ced, 25/12) : un chef et jusqu'à 5 autres joueurs.
   - 28a. Fenêtre sur la touche F : créer une formation (avec ou sans mot de passe), inviter un joueur (il accepte ou refuse), chercher une formation et y entrer, quitter ; le chef peut exclure ou nommer un autre chef. Membres et vie à l'écran. La formation reste en place au changement de map.
   - 28b. Vol en formation, très arcade : une touche fixe l'avion sur le chef, qui que ce soit, et il reproduit ses mouvements ; on peut toujours viser, dans un angle limité.
   - 28c. Compétences lancées sur un autre joueur : on choisit la compétence, puis on clique sur le nom d'un membre dans la liste à gauche, ou sur n'importe quel joueur à l'écran ; la touche à gauche du 1 = sur soi (secrète : le jeu n'en parle nulle part). On ne voit pas son propre nom dans la liste. Modulaire : colonne « Cible » de `Data/Competences.csv` (SOI, MEMBRE, JOUEUR). On commence par le soin (Ced).
   - Plus tard : buffs sur les autres, retrait d'un mauvais buff (quand il y aura des debuffs), XP partagée.

30. **Ravitaillement** (Ced, 26/12) : racheter sa vie, son bouclier, son Flux et ses munitions, vraiment pas cher au début.
   - 30a. L'état de l'avion est gardé d'une map à l'autre, les armes ont des munitions, chaque avion a son bouclier ; au retour en ville, une fenêtre propose le rachat s'il manque quelque chose. Prix et quantités dans `Data/Ravitaillement.csv`.
   - 30b. **Se poser** (Ced, 29/12, étape 41) : touche C. Le Tank se pose partout et roule au sol ; les autres seulement sur des pads, de gros blocs rectangulaires qu'il faut survoler, et ils roulent dessus sans pouvoir les quitter. Un pad près des warps de chaque map (`Data/Pads.csv`) : même fenêtre de rachat qu'à l'arrivée en ville, et on y change ses pièces, mais pas son vaisseau (en ville seulement).

31. **Vaisseaux à acheter** (Ced, 27/12) : à la place des armures, on achète des vaisseaux, chacun avec ses stats ; il faut l'argent **et** le niveau.
   - 31a. Boutique et hangar : les 4 armures deviennent 4 vaisseaux, livrés avec leurs pièces de base ; chaque vaisseau garde les siennes. Les armures déjà possédées sont converties.
   - 31b. Un seul niveau de pilote, 1 point par niveau dans huit stats, et une fiche par avion avec ses coefficients (section 5).
   - 31b bis. Les 6 hybrides du niveau 5 et les 4 avions purs du niveau 10 (accord de Ced, 27/12, 22h57), une couleur par génération.
   - 31c. Armes, pièces et énergie : six cases (canon, missile, moteur, bouclier, radar, blindage).
   - 31d. Améliorations des pièces (peuvent rater, sans être trop punitif), puis les vaisseaux de plus haut niveau.

Ensuite (ordre proposé, à confirmer avec Ced) : 14b, deux zones bien différentes (relief, couleurs, décor), ville où l'on marche avec les boutiques. Pas d'objectifs ni de missions pour l'instant : on construit et on teste. Puis vrais modèles 3D.

## 9. Organisation du code

Consigne de Ced (19/12/2026) : **très modulaire**, et **jamais deux fois la même fonction**. Le code est écrit pour être repris par Claude d'une séance à l'autre, pas par d'autres humains.

### Règles
- **Une classe = une responsabilité**, fichiers courts (environ 300 lignes au maximum) et bien nommés, préfixe `Ikki`.
- **Composants plutôt qu'un gros avion** : chaque comportement est un composant Unreal (`UActorComponent`) indépendant : vol, horizon, tonneau, boost, caméra, canon, missiles, verrouillage. Le Pawn de l'avion ne fait qu'assembler ces composants.
- **Une seule source pour chaque calcul** : les fonctions communes (maths de vol, conversions, ciblage) vont dans une bibliothèque partagée (`IkkiMathLibrary`, `IkkiTargetingLibrary`). Avant d'écrire une fonction, on vérifie qu'elle n'existe pas déjà.
- **Réglages hors du code** : vitesses, délais, temps de recharge et stats des classes (C, B, S, T) sont dans des Data Assets. On équilibre sans recompiler, et une classe d'avion n'est qu'un jeu de données différent.
- **Prêt pour le réseau dès le départ** : le mouvement et les tirs sont pensés pour un serveur qui fait autorité (réplication Unreal). Ça évite de tout réécrire au moment du multijoueur.
- **Priorité n°1 : un jeu en ligne fluide** (Ced). Un réseau fluide passe avant de beaux graphismes, sans accepter de ralentissements pour autant. Concrètement : peu de données envoyées (états compacts, fréquence adaptée à la distance), simulation légère côté serveur, effets visuels réglables à la baisse.
- **Réseau juste pour l'esquive** (demande de Ced) : un joueur qui esquive un missile **sur son écran** ne doit pas être touché à cause de la latence. Pistes :
  - chaque joueur voit son propre avion bouger tout de suite (prédiction locale), le serveur corrige en douceur ;
  - le serveur garde un court historique des positions pour juger un tir tel que le tireur l'a vu (compensation de latence) ;
  - pour les esquives (tonneau, strafe), on penche en faveur de celui qui esquive : un tonneau commencé à temps sur son écran annule le coup, dans une marge de tolérance.
- **C++ d'abord** : Blueprints seulement pour brancher les assets et régler des valeurs dans l'éditeur.

### Dossiers prévus (`Source/ProjectIkki/`)
| Dossier | Contenu |
|---|---|
| `Core/` | Game Mode, Player Controller, bibliothèques partagées |
| `Flight/` | Pawn de l'avion, composants vol, horizon, tonneau, boost |
| `Camera/` | Composant caméra (vue arrière, rotation 360°) |
| `Weapons/` | Canon, missiles, verrouillage, projectiles |
| `Data/` | Définitions des Data Assets (stats d'avion, classes, coques) |
| `UI/` | HUD et widgets (UMG) |

### Documents tenus à jour
- `CLAUDE.md` à la racine : règles du projet, commande de compilation, pièges connus. Claude le relit à chaque séance.
- `ARCHITECTURE.md` : carte des classes et de qui appelle qui, mise à jour à chaque étape.
- `JOURNAL.md` : ce qui a été fait à chaque étape, ce que Ced a testé, ce qui reste.
- Ce document (`CONCEPTION.md`) reste la référence du *jeu*, les deux autres celle du *code*.

### Outils
- **Git** dans le dossier ProjectIkki, en ignorant `Binaries/`, `Intermediate/`, `Saved/` et `DerivedDataCache/`. Chaque étape validée par Ced devient un commit, ce qui permet de revenir en arrière. Plus tard, Git LFS pour les modèles et les textures, et éventuellement un dépôt GitHub privé.
- **Compilation en ligne de commande** (`Build.bat ProjectIkkiEditor Win64 Development`), pour que Claude puisse compiler et lire les erreurs sur le PC de Ced sans ouvrir l'éditeur.

## 10. Idées pour plus tard

Idées notées en passant, **non décidées**, à reprendre seulement si besoin.

- **Missions** (Ced, 25/12) :
  - **Principales** : elles demandent par exemple de crafter des objets, avec des drops pris sur les mobs de la map ; arrivé à un certain stade, une mission envoie dans la map suivante et la débloque (`UIkkiZoneUnlocks::Unlock`).
  - **Secondaires** : surtout du farm, par exemple rapporter des drops à un PNJ.
- **Options** : réglage de la sensibilité de la souris dans le jeu (Ced la trouve un peu lente).
- Évasion : la chance d'esquive de l'armure pourrait augmenter un peu après chaque coup reçu.
- Hub : une page avec son vaisseau au centre, ses équipements, et des boutons vers les boutiques (sous-pages).
- Caméra pilotée par la tête : TrackIR, ou OpenTrack (gratuit, avec une webcam).
- **Skins rares** (Ced, 27/12) : quelques modèles insolites à trouver, ou des skins à acheter ; seulement pour l'apparence.

## 11. Questions ouvertes

1. **Plateforme** : PC seulement, ou aussi mobile ou navigateur ?
2. **Ambition multijoueur** : commence-t-on par un prototype solo jouable (course contre la montre, IA), puis le réseau ? Quelle taille de partie vise-t-on ?
3. **Course et combat** : comment concilier les deux vitesses ? Modes séparés, classes d'avion différentes, ou un seul mode avec des phases ?
4. **Combat** : combien de missiles, quel temps de verrouillage, peut-on les esquiver (leurres, tonneau) ? D'autres armes sont-elles prévues (mines, bombes pour le bombardier) ?
5. **Assets** : réutilise-t-on les modèles, terrains et sons de `ProjetPFH/media` ? Leurs droits sont-ils clairs (par exemple le modèle EF-111 Raven) ?
6. **Nom et univers** : « Ikki » fait référence au chevalier Phénix. Est-ce juste un nom de code, ou un thème (phénix, renaissance) pour l'univers et les avions ?
7. **Hébergement** : faut-il un serveur dédié ? Prévoit-on un dépôt Git pour ce projet, séparé de FPR ?
8. **Touche R** : décidé le 20/12, une seule touche (vue arrière + remise à plat), comme dans le jeu de référence.
