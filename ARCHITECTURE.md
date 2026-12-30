# Architecture du code

À mettre à jour à chaque étape.

## Module `ProjectIkki` (Source/ProjectIkki)
| Fichier | Rôle |
|---|---|
| `ProjectIkki.Build.cs` | Dépendances : Core, CoreUObject, Engine, InputCore, EnhancedInput. Le dossier du module est dans le chemin d'inclusion (`#include "Core/..."`). |
| `ProjectIkki.cpp/.h` | Déclaration du module principal. |

### Core/
| Classe | Rôle |
|---|---|
| `AIkkiGameMode` | Lit `?zone=N` et la passe à l'arène (répliquée). Mode menu (`IsMenuMode`) : partie seule lancée sans `?solo` ni `?listen` = pas d'avion, le menu d'accueil s'affiche. Désigne l'avion, le contrôleur et le HUD. Ajoute `AIkkiTestArena` au démarrage si le niveau n'en a pas (serveur seulement ; l'arène est répliquée). Place chaque nouveau joueur à 30 m du précédent. |
| `AIkkiPlayerController` | Reçoit les touches et les transmet aux composants de l'avion possédé (`GetPawnComponent<T>()`). Aucune logique de jeu. `IkkiPlayerControllerWindows.cpp` : fenêtres ouvertes en jeu (une à la fois), boutique visée (clic ou E), Échap (ferme la fenêtre, sinon ouvre `SIkkiPauseMenu`), place du joueur notée toutes les 10 s, en quittant et en revenant à l'accueil. |
| `UIkkiInputSetup` | **Seul endroit** où les actions Enhanced Input et leurs touches sont créées (une seule table : action, touche, libellé). `GetKeyHelp` sert l'onglet Touches. |
| `IkkiKeyboard` | Touche trouvée par sa place sur le clavier (à gauche du 1), quelle que soit la langue. |
| `IkkiFlightMath` | Partagé : `GetRollToLevel` (roulis pour remettre à plat), `RollAroundNose`. |
| `IkkiNet` (`IkkiNetLibrary`) | Partagé : `IsPlausibleShotOrigin` (le serveur accepte le départ d'un tir) et `IsLocallySimulated(Actor)`, vrai si cette machine pilote cet avion. Le vol et la réapparition ne tournent que là. |
| `IkkiCsv` | Partagé : lecture des listes Excel de `Data/` (CSV UTF-8, « ; » ou « , »), `GetDataPath`, `ReadRows`, `ParseFloat`. Objets et butin. |
| `IkkiLevelText` | Partagé : `Make`, la seule écriture d'un niveau à l'écran (« Lv1 » : avion, objets, compétences, noms des mobs). |
| `UIkkiUserSettings` | Réglages du joueur gardés sur son PC (SaveGame `IkkiSettings`) : sensibilité de la souris (x0,25 à x10), appliquée par le contrôleur. |
| `UIkkiVisualLibrary` | Partagé : formes de base du moteur (`GetBasicShape`), couleur unie (`ApplyColor`), bloc de silhouette provisoire (`CreateBlock`), silhouette de l'avion (`CreatePlaceholderShip`). |

### Flight/
| Classe | Rôle |
|---|---|
| `AIkkiAircraftPawn` | Assemble : sphère de collision (racine), `VisualRoot` (blocs, reçoit l'inclinaison), bras + caméra, `UIkkiFlightComponent`. |
| `UIkkiFlightComponent` | Vitesse (3 régimes), curseur virtuel de pilotage, orientation libre en quaternion (tangage/lacet autour des axes de l'avion, boucles possibles) + correction de l'horizon, inclinaison sur le visuel, déplacement avec glissement sur obstacle, **seul composant qui déplace l'avion** (avant + glissade du strafe), rebond au sol (nez relevé) et sur les murs/colonnes (cap réfléchi), perte de vitesse selon l'angle du choc, `ResetState` pour replacer l'avion. |
| `UIkkiStrafeComponent` | Strafe Q/D : vitesse latérale et inclinaison (qui l'emporte sur celle du virage), lues par le vol. Ne déplace rien lui-même. |
| `UIkkiRollComponent` | Tonneau d'esquive : double appui Q/D, un tour avec écart sur le côté, temps de recharge. `IsRolling()` fait perdre les missiles tout proches ; rien contre les balles et les boules. |
| `UIkkiManeuverComponent` | Manœuvres lancées par une compétence : volte-face (demi-tour en une image) et saut arrière (recule de Puissance mètres pendant Durée, puis repart). Lues par le vol, chez le pilote seulement ; lancées sans attendre le serveur (`UIkkiSkillComponent::UseSkill`), qui compte Flux et recharge. Réglages : `FIkkiManeuverSettings`. |
| `UIkkiBoostComponent` | Boost (Espace maintenu) avec réserve qui se recharge après un délai. |
| `UIkkiEngineSoundComponent` | Sons de son propre avion : réacteur permanent (bouge un peu avec la vitesse) et souffle du boost (coup doux au départ, souffle tenu ensuite). Lit le vol, ne le change pas. Réglages : `FIkkiEngineSoundSettings`. |
| `UIkkiGroundSkimComponent` | Rase-mottes : mesure la hauteur sous l'avion et donne un bonus de vitesse près du sol. |
| `UIkkiCameraComponent` (`Camera/`) | R maintenu : vue arrière (bras de caméra tourné de 180°, passage rapide), la souris tourne la caméra sur 360°. Le contrôleur suspend en même temps la direction de l'avion et lance la remise à plat. En vol libre, la vue tourne un peu vers le côté où l'avion tourne (`SetTurnLook`, donné par le vol) et se rapproche selon la vitesse réelle, moteur et vaisseau compris (`SetFlightSpeed`). |
| `UIkkiHullComponent` | Coque visible de l'avion : modèle 3D nommé par le vaisseau piloté (colonne Avion de `Vaisseaux.csv`), posé par `UIkkiLoadoutComponent` sur chaque machine ; sans modèle, silhouette en blocs. Colonne Teinte : couleur posée sur les matériaux du modèle (paramètre glTF `BaseColorFactor`). Visuel seulement. |
| `UIkkiEngineFlameComponent` | Flammes des réacteurs, attachées à la coque : les mêmes pour les avions et les mobs volants. Places, tailles et couleurs dans `Data/Reacteurs.csv` (écrit par `Outils/Avions/monter_avions.py`). Avion : la longueur suit la vitesse parcourue, boost compris, aussi chez les autres joueurs (rien sur le réseau). Mob : longueur fixe, aucun calcul par image. Matériau `/Game/Effets/M_Flamme` (`Outils/Avions/materiau_flamme.py`). |
| `UIkkiHullCatalog` | Sous-système : lit `Data/Avions.csv` (Id;Modele;Longueur en cm) et `Data/Reacteurs.csv`. Un avion = un fichier 3D ; plusieurs vaisseaux peuvent nommer le même. |
| `UIkkiLandingComponent` | Se poser et décoller (C) : sur un pad survolé (`AIkkiLandingPad`), ou partout pour un Tank (hybrides compris). Posés, tous roulent (`FIkkiGroundDrive` ; commandes dans `IkkiLandingComponentGround.cpp`). Tank : où il veut, à la vitesse normale de son moteur, Q et D glissent, la souris le tourne. Les autres : sans quitter leur pad, doucement, Q et D tournent, la souris bouge la vue à 360°, qui ne suit pas l'avion quand il tourne. Posés, ils ne tirent pas (`AreWeaponsOff`), le Tank si. Donne la place à chaque image, le vol y va ; chez le pilote seulement. Boost, tonneau, manœuvres et formation coupés pendant ce temps. Réglages : `FIkkiLandingSettings`. |
| `IkkiGroundQuery` | Partagé : sol sous un point, obstacle sur un chemin, pente praticable, place et orientation d'un avion posé. |
| `UIkkiHorizonComponent` | Horizon : mode automatique (remet à plat tout le temps, au plus 115°/s, plus doux quand le nez est loin de l'horizontale) ou libre (X) avec redressement progressif tant que R est maintenu. Calcule seulement la correction de roulis ; le vol l'applique. |
| `UIkkiCrashDamageComponent` (`Combat/`) | Heurter le décor (sol, colonnes, et tout obstacle ajouté plus tard) coûte une part de la vie (un sixième). Écoute `UIkkiFlightComponent::OnImpact` chez le pilote et l'annonce au serveur, qui retire les points. Rase-mottes et limites invisibles de la zone : rien. Réglages : `FIkkiCrashSettings`. |
| `UIkkiRecoveryComponent` | Altitude de départ ; réapparition au départ si l'avion sort de la zone (sol de l'arène, plafond, sous le sol) ou reste bloqué 1,5 s. |
| `EIkkiThrottle` | Slow / Normal / Fast. |

### Audio/
| Classe | Rôle |
|---|---|
| `UIkkiSoundCatalog` | Sous-système : sons lus dans `Data/Sons.csv` (Id;Fichier;Volume en %), fichiers .wav 16 bits mono dans `Data/Sons/`. `Create` prépare un son (`FIkkiSound` : volume, hauteur, `Restart`). Tout nouveau son passe par lui. |
| `UIkkiSampleWave` | Joue un fichier .wav en boucle sans couture, ou en un coup, sans passer par l'import d'Unreal. |

### Town/ (étape 26 : la ville)
| Classe | Rôle |
|---|---|
| `AIkkiTown` | La ville à plat, créée par le Game Mode à la place de l'arène (`IsTownMode` : `?zone=-1` ou pas de zone demandée) : place, quatre rues bordées de murs, emplacements de boutiques numérotés (voir `IkkiTown.h`), portails (lignes VILLE de `Portails.csv`). Répliquée, puis construite pareil sur chaque machine. Plan : `FIkkiTownSettings`. `GetSpawnTransform(Index)` = place d'arrivée. |
| `AIkkiTownCharacter` | Petit personnage (`ACharacter`, réseau et prédiction d'Unreal) : modèle 3D choisi (`UIkkiLookComponent`, fichiers hors du dépôt, voir `CREDITS.md`), sinon silhouette en formes simples ; tout est accroché au mesh (lissé chez les autres joueurs), caméra derrière lui. Les joueurs se traversent. |
| `UIkkiWalkComponent` | Marche, course (Shift, la touche Cibler) selon la caméra et vue à la souris, sans saut. Marcher = commande réduite, prédite par Unreal. Réglages : `FIkkiWalkSettings`. |
| `UIkkiWalkCycleComponent` | Balance bras et jambes de la silhouette en formes simples (arrêté avec un modèle 3D). |
| `IkkiShops` (`IkkiShopCatalog`) | Boutiques lues dans `Data/Boutiques.csv` (`FIkkiTownShop`) : Place;Nom;Genre;Types;Couleur;Personnage;Phrase. Genre = OBJETS, COMPETENCES, COFFRE, VENDRE, ATELIER, HANGAR, WARP, RAVITAILLEMENT ou ENCHANTEMENT ; Types = types d'objets vendus, séparés par « + ». Une ligne de plus = une boutique de plus. Place 0 = milieu de la place. |
| `AIkkiShopStand` | Une boutique : renfoncement dans le mur, comptoir, auvent et marchand (ou le coffre, à la place 0), et le plan invisible qui reçoit le clic (il ne répond qu'au canal Visibility). Décor commun teinté par la couleur de la boutique : néons, étagères, caisses. `ShopView` : vue sur le marchand quand la boutique est ouverte. Créée par `AIkkiTown` sur chaque machine, sans réseau. |
| `AIkkiMerchant` | Le marchand : `AIkkiTownCharacter` immobile et non répliqué, apparence de la colonne Personnage. |
| `UIkkiInteractComponent` | Sur le personnage : boutique visée à moins de 20 m, selon le cap de la caméra seulement (`GetAimedShop`). |
| `SIkkiShopWindow`, `SIkkiChestPage` (`UI/Town/`) | Fenêtre d'une boutique de la ville : choisit la page selon le genre, en réutilisant la fenêtre de l'avion pour le hangar ; page du coffre (coffre et sac côte à côte). |
| `SIkkiWarpPage` (`UI/Town/`) | Page du warp shop : un bouton par map (colonne Ville de `Zones.csv`), éteinte si le personnage ne l'a pas débloquée. Le clic ferme la fenêtre et appelle `UIkkiWarpComponent::RequestWarp`, comme un portail. |
| `AIkkiHUD::DrawTown` (`UI/IkkiHUDTown.cpp`) | HUD de la ville : touches, nom des portails et des boutiques. |

### Data/
| Type | Rôle |
|---|---|
| `FIkkiFlightSettings` | Réglages du vol (quatre maniabilités, vitesses, souris, chocs). Vitesses et maniabilités viennent du moteur monté. |
| `FIkkiCrashSettings` | Choc contre le décor : part de vie perdue, angle minimal, délai entre deux chocs. |
| `FIkkiHorizonSettings` | Force et vitesse de remise à plat, angle par pression sur R. |
| `FIkkiStrafeSettings` | Réglages du strafe (vitesse, accélération, inclinaison). |
| `FIkkiRollSettings` | Tonneau : délai du double appui, durée, écart, recharge. |
| `FIkkiBoostSettings` | Boost : vitesse, accélération, réserve, recharge. |
| `FIkkiGroundSkimSettings` | Rase-mottes : bonus maximal, hauteurs du bonus complet et nul. |
| `FIkkiMissileSettings` | Missiles : recharge, vitesse, virage, dégâts, rayon d'impact, distance d'esquive, durée de vie. |
| `FIkkiCannonSettings` | Canon : cadence, dégâts, portée, angle, chance de toucher, durée des traînées. Remplacé par l'arme montée. |
| `FIkkiEngineStats` | Les stats d'un moteur telles qu'écrites dans `Moteurs.csv` (km/h, degrés par seconde, s). |
| `FIkkiWeaponStats` | Les stats d'une arme telles qu'écrites dans `Canons.csv` et `Missiles.csv` (m, km/h, s, degrés). |
| `FIkkiAimSettings` | Visée d'une arme : demi-angle du cercle central, portée. |
| `FIkkiNetSettings` | Réseau : envois par seconde, retard d'affichage des autres, prolongation max, distance de téléportation. |
| `FIkkiMobSettings` | Fiche d'un type de mob volant (Id, nom, vie, vitesse, balade, hauteurs, réapparition, couleur, taille, butin, modèle 3D, défense, évasion), lue dans `Data/Mobs.csv`. Colonne Modele = Id d'une ligne de `Data/Avions.csv`, vide = silhouette en blocs. |
| `UIkkiMobCatalog` (`Mobs/`) | Sous-système : fiches `Data/Mobs.csv` et peuplement `Data/Peuplement.csv` (Zone;Mob;Groupes;TailleMin;TailleMax;Rayon;X;Y;Etendue). L'arène fait apparaître des groupes autour de points au hasard, dans le coin de la map donné par X;Y;Etendue (vide = toute la zone). |
| `FIkkiTerrainSettings` | Relief : taille, finesse de la grille, hauteur max, tailles des collines, part de plaines, zone plate du départ, graine. |
| `FIkkiCameraSettings` | Caméra : rapidité du passage, sensibilité de rotation, angle haut/bas maximal, retard en vue normale, petite rotation dans les virages (`TurnLook...`). |

### UI/
| Classe | Rôle |
|---|---|
| `AIkkiHUD` | HUD sur Canvas : grand cercle de la souris, cercle de visée central (rouge si une cible est visée), carré ou flèche sur les cibles. Panneaux Hologramme : cadran de l'avion en haut à gauche (vie, bouclier, Flux, coups reçus : `IkkiHUDVitals.cpp`, `FIkkiHitFeedback`), boost au milieu en bas, lieu et crédits en haut à droite, vitesse, altitude, gaz et recharges en bas à droite. Un fichier par sujet : `IkkiHUD.cpp`, `IkkiHUDStatus.cpp` (panneaux), `IkkiHUDMessages.cpp`, `IkkiHUDRace.cpp`, `IkkiHUDShapes.cpp`... ; couleurs de jeu dans `IkkiHUDColors.h`. |
| `FIkkiHudPaint` (`UI/Hud/`) | Pinceau commun de tout le HUD : texte (police des menus), panneau de verre, petit cadre, étiquette, jauge graduée, image. Positions données pour 1080 lignes, mises à l'échelle de l'écran. Tout nouvel affichage du HUD passe par lui. |
| `UIkkiNameTagComponent` (`NameTags/`) | À poser sur tout ce qui a un nom au-dessus de lui (personnage de la ville, avion, mob) : dit le nom et le niveau. `AIkkiHUD::DrawNameTags` (`IkkiHUDNames.cpp`) dessine toutes les étiquettes ; joueurs en blanc, mobs selon l'écart de niveau. |
| `UIkkiNameTagRules` (`NameTags/`) | Sous-système : tailles et distances des noms (`Data/Etiquettes.csv`, une ligne par genre : VILLE, VOL, MOB) et couleur selon l'écart de niveau mob - joueur (`Data/CouleursNiveau.csv`). |
| `UIkkiAimComponent` (`Combat/`) | Visée arcade et ciblage (Maj) : cible du cône central de la vue et à portée ; garde la cible ciblée jusqu'à la portée. Indépendant de l'écran (refaisable par le serveur). |
| `UIkkiCannonComponent` (`Combat/`) | Canon (clic gauche maintenu) : rafale ; cible ciblée dans le cercle = un tirage par balle (`IkkiHitRoll`), précision entière à portée du canon, réduite plus loin (`RangeLoss`) jusqu'à la portée canon du radar. Garde les traînées pour le HUD. En ligne : le tireur décide de la touche, `ServerFire` (fiable) fait vérifier la portée du radar (marge x1,5) et appliquer les dégâts par le serveur, `MulticastShot` montre la balle aux autres. |
| `UIkkiHealthComponent` (`Combat/`) | Points de vie (répliqués), `OnDeath`. Seule la machine qui fait autorité sur l'acteur les change (le serveur). `ApplyDamage` : défense moins pénétration du tireur, puis écart de niveau. |
| `UIkkiLevelGapRules` (`Combat/`) | Sous-système : `Data/EcartNiveau.csv` (Ecart;DegatsEnMoins;Esquive), ce que gagne un mob contre un pilote de niveau plus bas ; 100 = intouchable. |
| `UIkkiMobGuardComponent` (`Mobs/`) | Sur un mob : son évasion et son niveau face aux tirs des joueurs. Lu par `IkkiHitRoll` et `UIkkiHealthComponent` ; jamais entre joueurs. |
| `IkkiHitRoll` (`Combat/`) | **Seul endroit** du tirage « est-ce que ça touche » d'un tir de joueur : arme + précision du pilote et des buffs - évasion de la cible (et esquive de l'écart de niveau pour un mob), 10 % au minimum (sauf cible trop loin ou mob intouchable). `GetChanceAtDistance` : perte de précision au-delà de la portée du canon. |
| `UIkkiMissileLauncherComponent` (`Combat/`) | Clic droit : tire un `AIkkiMissile` si rechargé, guidé vers la cible ciblée si elle est dans l'angle d'acquisition au tir. Arme non guidée (Tank) : droit vers l'endroit où est la cible si elle est dans l'angle, sinon droit devant. Les tirs d'un même appui finissent toujours avant la recharge. Tirs x munitions selon l'arme, tirs doublés par la Frénésie. Bombardement actif : chaque tir passe par `UIkkiBombingComponent`. En ligne : le pilote voit son missile tout de suite, `ServerMissile` puis `MulticastMissile` en lancent une copie sur chaque machine, avec le même tirage de touche. |
| `AIkkiMissile` (`Combat/`) | Missile : suit sa cible (virage limité) ou va tout droit ; touche à moins de `HitRadius` ; perdu si la cible fait un tonneau à moins de `DodgeDistance` ; disparaît contre le décor ou en fin de vie. Missile explosif (`BlastRadius` > 0) : chacun explose seul, au plus près du premier ennemi passé dans son rayon, contre le décor ou au bout de sa portée ; une cible en tonneau l'esquive et il continue vers les suivantes. Traînée lue par le HUD. |
| `UIkkiBombingComponent` (`Combat/`) | Tant qu'un bombardement est actif, remplace chaque tir du lance-missiles par une salve de `AIkkiMissile` explosifs (munitions et dégâts de l'arme, plus ceux de la compétence), en petit cône depuis les deux côtés de l'avion (40 m de rayon au bout de la portée) : droit devant, ou vers le sol à angle fixe (20°). Le pilote la voit tout de suite, `ServerSalvo` puis `MulticastSalvo` la montrent aux autres ; qui blesse : `UIkkiMissileHitComponent`. Réglages : `FIkkiBombingSettings`. |
| `UIkkiTurretComponent` (`Combat/`) | Mode tourelle du Tank (compétence TOURELLE, à activer et désactiver) : le vol fige l'avion (`UIkkiFlightComponent::Hover`), la souris tourne la vue à 360° (`UIkkiCameraComponent::SetFreeView`), le canon la rejoint à sa vitesse maximale. Accroche seul une cible près du viseur, lâche si on force à la souris. Tourne chez le pilote ; direction du canon recopiée aux autres pour l'affichage. `IsTurretOn`, `GetWeaponRotation` : à appeler ailleurs. Réglages : `FIkkiTurretSettings`. |
| `UIkkiTurretModelComponent` (`Combat/`) | Le canon visible de la tourelle (forme simple), caché hors du mode tourelle. |
| `IkkiBlast` (`Combat/`) | **Seul endroit** des règles d'explosion : qui est un ennemi (ni le tireur, ni sa formation), dégâts à tous ceux du rayon (70 % au bord), tonneau = rien, un tirage par cible (`IkkiHitRoll`). |
| `UIkkiMineLayerComponent`, `AIkkiMine` (`Combat/`) | Mines du Bombardier : le serveur choisit l'endroit, chaque machine pose ses copies ; elles explosent au passage d'un ennemi (`IkkiBlast`). Réglages : `FIkkiMineSettings`. |
| `AIkkiExplosion` (`Combat/`) | L'image d'une explosion (boule de feu de 0,4 s), propre à chaque machine, sans dégâts. |
| `UIkkiTargetableComponent` (`Combat/`) | Marque un acteur comme cible ; `GetAllTargets` les liste. `IsTargetingPlayer` servira pour la grosse flèche. |
| `AIkkiRaceCourse` (`World/`) | Course : place les anneaux d'un tracé fixe, suit le tour du joueur local (départ/arrivée = anneau 0, ordre obligatoire, tours enchaînés), dernier et meilleur temps. |
| `AIkkiRaceGate` (`World/`) | Anneau de blocs sans collision ; vert si prochain ; `HasBeenCrossed` teste un passage. |

### World/
| Classe | Rôle |
|---|---|
| `AIkkiTestArena` | Une zone. Avec un niveau Unreal (colonne Niveau de `Zones.csv`), le sol, le décor et la lumière viennent du niveau ; l'arène n'ajoute que portails, pads, bords et mobs. Sinon elle fabrique tout : sol de 20 km avec relief (`UIkkiTerrainComponent`), bords (`UIkkiZoneBoundsComponent`), piliers (instances) posés sur le relief, lumière + ciel si absents ; le serveur y fait apparaître les mobs volants. `GetHalfSize` donne la limite de la zone. Place aussi la course. |
| `AIkkiWarpPortal` | Portail (anneau, réduit en ville par son échelle ; violet vers une zone, doré vers la ville, bleu vers l'accueil, pour changer de personnage). L'avion ou le personnage local qui le traverse appelle `UIkkiWarpComponent::RequestWarp`. |
| `AIkkiLandingPad` | Pad d'atterrissage : bloc de 120 x 80 m, près des portails (`Data/Pads.csv` : Zone;X;Y;Cap, en mètres et degrés). `IsParkedOnPad` (serveur compris) autorise le rachat et le changement de pièces, jamais du vaisseau. Créé par l'arène sur chaque machine, sans réseau. |
| `IkkiZones` (`IkkiZoneCatalog`) | Zones lues dans `Data/Zones.csv` (une ligne par zone, dans l'ordre ; `FIkkiZoneSettings` : nom, graine, hauteur, taille des collines, plaines, plateaux et falaises, trois couleurs du sol par hauteur, soleil, brume, Ville = proposée par le warp shop, Ouverte = accessible dès le départ, Taille = côté en mètres, Niveau = niveau Unreal `/Game/Maps/...` ou vide, Ordre = place dans le warp shop) et leurs portails dans `Data/Portails.csv` (Zone;Vers;X;Y en mètres ; Zone = numéro ou VILLE, Vers = numéro, VILLE ou ACCUEIL). `IkkiZones::Town` = la ville, `IkkiZones::Menu` = l'accueil. `GetDestinationName`. |
| `UIkkiZoneUnlocks` (+ `UIkkiZoneUnlockSave`) | Sous-système : maps ouvertes au personnage choisi (colonne Ouverte, plus celles débloquées, une sauvegarde par personnage). `IsUnlocked`, `Unlock` (à appeler par les futures missions). Seul le warp shop le consulte ; les portails, non. |
| `IkkiZoneLighting` | Soleil (hauteur, direction, couleur, force), ciel et brume de la zone ; crée ce qui manque, propre à chaque machine. |
| `AIkkiCharacterPreview` | Personnage de l'accueil : `AIkkiTownCharacter` sur un socle éclairé, qui tourne lentement. |
| `AIkkiLootCrate` | Caisse de butin qui tourne là où un mob est tombé (créée par le serveur) ; le premier avion à moins de 30 m la ramasse ; disparaît après 60 s. `Drop(World, Lieu, Source)`. |
| `UIkkiZoneBoundsComponent` | Bords de la zone : quatre murs invisibles et un plafond (4,5 km), bloquants comme le décor ; l'avion rebondit dessus (le plafond fait redescendre le nez). Construits sur chaque machine. |
| `AIkkiSea` | Mer d'un niveau : un grand plan au matériau animé et un bloc solide dessous. L'avion rebondit dessus ; on ne s'y pose pas (`IkkiGroundQuery::IsSea`). Posée dans le niveau. |
| `UIkkiTerrainComponent` | Hauteur du sol, pour tout le jeu : dans une zone à niveau, lit le paysage et la mer (`UseLevelGround`). Sinon, sol avec relief généré par le code (bruit de Perlin sur 3 tailles, plaines plates, départ plat). Même réglages = même terrain sur toutes les machines. `GetHeightAt(X, Y)`. Collision BlockAll. Réglages : `FIkkiTerrainSettings`. |

### Mobs/
| Classe | Rôle |
|---|---|
| `AIkkiMob` | Base des mobs (abstraite) : se balade sans tirer, ciblable (Maj), vie, couleur et taille de sa fiche, butin et réapparition. Serveur : choisit les chemins, décide de la mort. Chaque machine calcule la position à partir du chemin recopié. |
| `UIkkiMobAttackComponent` | Sur un mob : comportement (PACIFIQUE, RIPOSTE, AGRESSIF) et attaque (`Data/Attaques.csv`). Serveur : choisit la cible, tire, valide les touches annoncées. Cible recopiée (flèche rouge). |
| `AIkkiMobShot` (`Combat/`) | Tir de mob (briques BOULE, MISSILE à tête chercheuse, KAMIKAZE = tir invisible que suit le mob lui-même, `AIkkiMob::StartCharge`, pour rester ciblable et destructible), propre à chaque machine. La machine du joueur visé décide de la touche (tonneau = esquive) et l'annonce. |
| `UIkkiMissileHitComponent` (`Combat/`) | Sur l'avion. **Seul endroit** qui dit quelle machine décide qu'un missile de joueur ou son explosion blesse : le serveur pour un mob, la machine du pilote visé pour un avion (son tonneau compte tel qu'il le voit ; elle l'annonce au serveur). |
| `UIkkiMobShotReceiverComponent` (`Combat/`) | Sur l'avion : annonce au serveur qu'un tir de mob l'a touché. |
| `FIkkiMobRoam` (`Mobs/`) | Où un mob se balade : autour du point de son groupe (rayon), ou partout ; fuite loin du tireur, plus vite. |
| `AIkkiFlyingMob` | Mob volant (Type VOLANT), au-dessus du relief : modèle 3D de sa fiche (`UIkkiHullComponent`, comme les avions), sinon silhouette en blocs. |
| `AIkkiGroundMob` | Mob au sol (Type SOL) : bête trapue posée sur le relief (reconstruit chez chacun), suit la pente. |
| `FIkkiMobLeg` | Un bout de chemin (départ, arrivée, heure de départ du serveur, durée) ; `GetLocation(Now)` avec départ et arrivée en douceur. Seul ce bout passe par le réseau. |
| `IkkiMobWander` | Choix du prochain bout (serveur) : arrivée dans la zone loin du bord, chemin au-dessus du plus haut relief rencontré (sinon d'abord monter), sans traverser le décor fixe. Point de réapparition. |

### UI/Kit/ (charte graphique, réutilisable)
| Classe | Rôle |
|---|---|
| `IkkiUiStyle` | **Seul endroit** des couleurs, polices et tailles des menus, style « Hologramme » (verre sombre, traits turquoise, coins coupés). Formes blanches étirables et police Chakra Petch dans `Data/Interface/`. |
| `SIkkiButton` | Bouton à la charte (Slate) ; `Primary` = action principale de la page, en couleur vive. |
| `SIkkiCard` | Ligne à choisir dans une liste : icône, nom, ligne du bas, petit texte à droite ; choisie = trait lumineux, éteinte = ne convient pas, bien grisée avec le bas en vert = déjà possédé. |
| `SIkkiStatBars` | Panneau de stats en barres, par groupes, avec l'écart en vert ou en rouge. Ne connaît pas les objets : `IkkiStatComparison` lui donne ses lignes. |
| `SIkkiPanel` | Panneau centré avec titre ; chaque page de menu en est un. `MakeGlass` = le verre et son trait autour d'un contenu. |
| `SIkkiInfoToolTip`, `SIkkiInfoCard`, `FIkkiInfoCard` | **La fiche au survol, une seule pour tout le jeu** : icône, titre, tableau facultatif, lignes chiffrées (avec écart vert ou rouge), description, notes ; à droite, une colonne facultative d'additions (`Sums`). Largeur fixe, hauteur selon le contenu ; une partie vide disparaît. Fabriquée à l'ouverture seulement. Nouvel usage : remplir un `FIkkiInfoCard` et poser `.ToolTip(SIkkiInfoToolTip::Make(...))`. |
| `IkkiItemInfo` (`UI/Inventory/`) | Ce que la fiche dit d'un objet, partout pareil (sac, coffre, boutiques, atelier, hangar). Préfixe, suffixe et enchantements additionnés s'écrivent en vert à côté de la stat qu'ils améliorent (`FIkkiItemEffect::BonusStat`). |
| `IkkiStatReals` (`UI/Inventory/`) | Les valeurs réelles à côté de chaque stat de la fiche (« 120 (138) (+15 %) »), à partir du même `FIkkiStatSumInput` que `IkkiStatSums`. |
| `IkkiStatSums` (`UI/Inventory/`) | Les additions de la fiche : défense et évasion d'un vaisseau, dégâts et probabilité de toucher d'une arme, source par source, puis avec les buffs achetés par le pilote. Même calcul qu'en vol (`ApplyLoadout`, `ComputeStats`) : le changer ici aussi. |
| `SIkkiIcon`, `IkkiIconLibrary` | Icône commune de toutes les cases (objets, compétences, HUD) : image `Data/Icones/<nom>.png` (colonne Icone des tableaux, blanche, teintée de la couleur de la ligne sur fond sombre ; une image `avion_<nom>`, photo de l'avion 3D faite par `Outils/Avions/icones_avions.py`, garde ses couleurs ; sans image, carré de couleur et initiales) + petit texte en bas (« Lv2 », quantité), en haut à gauche (touche) et en haut à droite (lettres, sur une image). Colonne Lettres : vide = initiales du nom, « - » = aucune, sinon le texte écrit. Images game-icons.net, CC BY 3.0 : `CREDITS.md`, et une ligne au menu d'accueil. |
| `SIkkiTabs` | Onglets (rangée de boutons + une page visible) ; `Select`, `GetActiveIndex`, `OnTabSelected`. |
| `SIkkiLoadingScreen` | Écran de chargement (fond sombre, texte au centre). |
| `SIkkiConfirm` | Question avant une action sans retour (titre, explication, bouton de l'action, Annuler). |

### UI/Menu/
| Classe | Rôle |
|---|---|
| `UIkkiMenuScreen` | Affiche le menu par-dessus le terrain, passe d'une page à l'autre, branche les boutons sur `UIkkiOnlineSessions`. Créé par le contrôleur en mode menu. |
| `UIkkiMenuStage` | Caméra fixe du menu et le personnage exposé devant. |
| `SIkkiHomePage` (`Home/`) | Accueil : personnages à gauche, celui qu'on a choisi au milieu, Solo / Héberger / Rejoindre à droite ; en bas Nouveau, Réinitialiser, Effacer, Réglages, Quitter. Sans personnage, ouvre la création. |
| `SIkkiCharacterForm` (`Home/`) | Pop-up de création : nom et apparence (liste de `Personnages.csv`), choix définitif. |
| `SIkkiShopFrame` (`UI/Town/`) | Cadre commun des boutiques, à droite de l'écran (au milieu avec `Centered`), rétréci sur un écran étroit : nom, phrase du marchand (colonne Phrase de `Boutiques.csv`), crédits, contenu, message, Fermer. |
| `IkkiShopWidgets` (`UI/Town/`) | Morceaux communs du bas des pages de boutique : ligne d'information, matériaux demandés (`MakeIngredients`), prix, bouton d'action. |
| `SIkkiWorkshopPage` (`UI/Town/`) | Atelier : une ligne par recette dans un `SIkkiItemBrowser` ; sous l'objet, ce qu'on a / ce qu'il faut et le bouton Fabriquer. |
| `SIkkiEnchantPage` (`UI/Town/`) | Enchanteur : l'avion, ses pièces et celles du sac dans un `SIkkiItemBrowser` ; à droite les stats de l'exemplaire et leurs bonus (`IkkiEnchantStats`) ; sous l'image la stat à améliorer, les chances, le prix et le bouton Enchanter. |
| `SIkkiSellPage` (`UI/Town/`) | Boutique Vendre : inventaire (clic droit sur le sac = vendre) et liste des objets vendus avec Récupérer. |
| `SIkkiShopPage` (`UI/Town/`) | Boutique d'un ou plusieurs types d'objets, vaisseaux compris : `SIkkiItemBrowser` avec tout ce qui se vend ; éteint s'il manque le niveau ou si la pièce ne va pas à l'avion ; prix et Acheter sous l'image. |
| `IkkiShopPurchase` (`UI/Town/`) | Prix ou niveau manquant, achat et phrase de résultat, communs aux boutiques à liste. |
| `SIkkiJoinPage` | Amis Steam connectés (Rejoindre si l'ami joue), Actualiser, Rejoindre par IP (tests). |
| `SIkkiSettingsPage` (`Settings/`) | Onglets Graphismes (`SIkkiGraphicsTab` : qualité Bas à Épique, plein écran ou fenêtre), Gameplay (`SIkkiGameplayTab` : sensibilité de la souris), Touches (`SIkkiKeysTab` : liste lue dans `UIkkiInputSetup::GetKeyHelp`). |

### Characters/
| Classe | Rôle |
|---|---|
| `UIkkiCharacterRoster` (+ `UIkkiRosterSave`) | Sous-système, gardé sur le PC : personnages du joueur (8 max) et dernier choisi ; `Create`, `Select`, `ResetActive`, `EraseActive`. **Seul endroit** qui sait dans quel fichier est la progression de chacun : inventaire, niveaux, compétences et barre passent par `LoadSave` / `StoreSave` (noms dans `IkkiCharacterSaves`) et se relisent à `OnCharacterChanged`. Le personnage 0 garde les fichiers d'avant : le premier créé reprend l'ancienne partie. |
| `UIkkiPlaceMemory` (+ `UIkkiPlaceSave`) | Sous-système : reprise là où on a quitté (zone, position, cap ; une sauvegarde par personnage). `Remember` (contrôleur), `PrepareResume` (accueil : Solo et Héberger, donne la zone à ouvrir), `Resume` (Game Mode : replace le pion local avant la première image). Le point de réapparition reste le départ de la zone. |
| `UIkkiLookCatalog`, `FIkkiCharacterLook` (`Data/`) | Apparences proposées, lues dans `Data/Personnages.csv` (Id;Nom;Modele;Animation) : une ligne de plus = un personnage de plus. |
| `UIkkiLookComponent` | Sur le personnage de la ville : le joueur annonce son apparence au serveur, qui la vérifie et la recopie à tous. |

### Inventory/
| Classe | Rôle |
|---|---|
| `FIkkiItemDefinition` (`Data/`) | Un objet : id, nom, classes d'avion (une ou plusieurs lettres C/B/S/T, ou *), type (`EIkkiItemType` : Canon, Missile, Moteur, Vaisseau, Électronique, Matériau ; les types avant Matériau ont une case d'équipement, `IkkiEquipmentSlotCount`), niveau, valeur, prix, couleur d'icône, description. |
| `FIkkiItemInstance`, `FIkkiItemBonuses` (`Data/IkkiItemInstance.h`) | Un exemplaire : l'id du modèle et ses bonus à lui (préfixe, suffixe, leur tirage de 0 à 100, la stat de chaque niveau d'enchantement). Aucune valeur n'est gardée : changer un tableau change aussi les objets déjà trouvés. `IkkiItemInstances::Split/Join` : sauvegardes. |
| `UIkkiItemCatalog` | Sous-système : lit au démarrage les listes `Data/Objets/*.csv` (une par type, éditables dans Excel, « ; » ou « , », CSV UTF-8). `Find`, `GetAll`, `GetTypeName`. |
| `UIkkiInventory` | Sous-système : crédits (1 000 au départ), `AddItem`, `Buy` ; sac de 30 cases + une case d'équipement par type ; la classe de l'avion est celle du vaisseau piloté (`GetAircraftClasses`, `FitsAircraft`) ; `Move` (échange, refusé si le type ou la classe ne va pas) ; enregistré sur le PC (`UIkkiInventorySave`). Au premier lancement, sac vide et Chasseur offert avec ses pièces de base. Un objet ne s'achète qu'avec le niveau de pilote qu'il demande. |
| `IkkiInventoryShips.cpp` | Suite de `UIkkiInventory` : vaisseaux achetés (`FIkkiOwnedShip` : id et pièces montées). Un modèle ne s'achète qu'une fois (les doubles d'anciennes sauvegardes restent) : un exemplaire se désigne par sa place dans `GetShips` (`GetCurrentShipIndex`, `GetShipParts`, `PilotShip`, en ville : à l'appelant d'y veiller), achat (crédits + niveau du pilote, `HasLevelFor`), conversion des anciennes armures (sac, coffre) en vaisseaux, remplacement au chargement des pièces qui ne vont plus à la classe (`ReplaceMisfitParts`). Un vaisseau ne va jamais dans le sac. |
| `IkkiAircraftClass` (`Data/IkkiItemDefinition.h`) | Les quatre classes (`All`, `IsValid`, `GetName`, `DescribeClasses`, `FromShip`, `GetShipName`). Un vaisseau a une lettre, ou deux pour un hybride : il monte les pièces et lance les compétences de ses deux classes (`FitsClass`). |
| `FIkkiItemBag` | Des cases d'exemplaires (`FIkkiItemInstance`) avec leur nombre, matériaux empilés (99 max) : `Add`, `Remove`, `HasRoomFor`, `CountOf`. Partagé par le sac et le coffre commun. |
| `UIkkiChest` | Coffre commun à tous les personnages (48 cases), sauvegarde `IkkiChest` hors de `IkkiCharacterSaves` : réinitialiser ou effacer un personnage n'y touche pas. |
| `IkkiInventoryStacks.cpp` | Suite de `UIkkiInventory` : contenu des cases (`FIkkiSlotRef` : sac, équipement ou coffre), `Transfer` (sac <-> coffre), `CountOf`, `HasRoomFor`, `AddItem(Id, Quantité)`, `RemoveItems`. |
| `IkkiInventorySelling.cpp` | Suite de `UIkkiInventory` : vente (moitié prix, `SellOne`) et objets vendus récupérables au prix de vente (`BuyBack`, 20 max, vidés en quittant). |
| `UIkkiRecipeCatalog` | Sous-système : recettes lues dans `Data/Recettes.csv` (Resultat;Credits;Ingredient1;Quantite1;... autant de paires que voulu). |
| `IkkiCrafting` | Fabrication : `Check` (ce qui manque), `Craft` (retire ingrédients et crédits, tire préfixe et suffixe, range le résultat). `CheckCost` et `Pay` servent aussi aux enchantements. |
| `IkkiBonusStats` (`Progression/`) | Les stats qu'un bonus peut toucher (`EIkkiBonusStat` : les huit du pilote, puis vitesse, maniabilité, angle, portée), leurs mots dans les tableaux, leurs noms, et `FIkkiBonusTotals` (tout s'additionne). |
| `UIkkiAffixCatalog` | Sous-système : préfixes et suffixes (`Data/Affixes.csv`) et chances d'en avoir selon la source (`Data/ChancesAffixes.csv` : BUTIN, ATELIER). `MakeItem` tire un nouvel exemplaire. |
| `IkkiAffixCards` | Cartes de préfixe et de suffixe (matériaux sans prix, trouvés en butin) : `Use` en dépense une et tire un nouveau préfixe ou suffixe à la place de l'ancien. |
| `UIkkiEnchantRules` | Sous-système : stats au choix par type d'objet et gain par niveau (`Data/Enchantements.csv`), chances, niveaux perdus et prix de chaque niveau (`Data/NiveauxEnchantement.csv`, la dernière ligne est le maximum). |
| `IkkiEnchanting` | Enchanter un exemplaire : `Check`, `Enchant` (paie, tire au sort, ajoute ou retire des niveaux). |
| `IkkiItemBonusMath` | **Seul endroit** qui calcule les bonus d'un exemplaire : `Split` (enchantements, préfixe, suffixe à part), `Sum`, `SumEquipment` (attaque, précision, cadence, angle et portée d'une arme restent à cette arme, le reste va à l'avion), `MakeName`, `Validate` (serveur). |
| `UIkkiLootCatalog` | Sous-système : tables de butin lues dans `Data/Butin.csv` (Source;Objet;Chance;Min;Max ; Objet = CREDITS ou un id d'objet). `Roll(Source)` tire le contenu d'une caisse. |
| `UIkkiLootReceiverComponent` | Sur l'avion : `ClientReceiveLoot` range crédits et objets dans l'inventaire du joueur ; dernier message pour le HUD. |
| `IkkiItemEffects` | **Seul endroit** qui dit ce que fait la Valeur d'un objet : canon/missile = dégâts, moteur = vitesse normale en km/h, vaisseau = vie en plus, électronique = radar, portées canon et missiles (`FIkkiRadarStats`, `SetRadar`). `SetEngine` donne à l'avion les vitesses, maniabilités et boost du moteur monté. `SetWeapon` donne toutes les stats d'une arme au canon ou au lance-missiles, `GetEffects` donne les lignes chiffrées de la fiche au survol, `GetEffectText` l'effet principal en une ligne. `AddWeaponBonuses` ajoute à une arme la cadence et la précision de l'avion, puis ses propres bonus. |
| `UIkkiLoadoutComponent` | Sur l'avion : le pilote envoie son équipement, son niveau et ses points au serveur (au départ et à chaque changement) ; le serveur garde ce qui est permis (`IkkiLoadoutCheck::Validate`) et recopie à tous ; chaque machine applique la fiche de l'avion, les points et les pièces aux composants (vol, vie, bouclier, canon, missiles, visée). `GetStatValue(Stat)` = avion + points. |
| `FIkkiLoadout`, `IkkiLoadoutCheck` (`IkkiLoadout.h`) | Ce qui est envoyé (classe, pièces, niveau du pilote, points, compétences) et sa vérification par le serveur. `IkkiLocalLoadout::Make` : celui du pilote de ce PC. |
| `SIkkiTestButtons` | Onglet Niveau et stats : boutons d'essai (niveaux, crédits, cartes), présents aussi dans les releases pour l'instant (tests à deux), à retirer avant une vraie sortie. |
| `UIkkiShipSheets` (+ `FIkkiShipSheet`) | Sous-système : `Data/Fiches.csv`, une ligne par vaisseau (même Id que `Vaisseaux.csv`) : les huit stats sans point, recharge du Flux, poids, vitesse, maniabilité, soin, puis les huit coefficients (colonnes x...) et la lourdeur du virage (`Lourdeur` : retard de la direction, du roulis, du nez et de la caméra). **Seul endroit** qui calcule une stat : avion + points x valeur d'un point x coefficient. |
| `IkkiShipSheetInfo` (`UI/Inventory/`) | La fiche en lignes de texte, pour la fiche au survol. En grand : `IkkiStatComparison`. |

### Supply/ (étape 30 : usure et ravitaillement)
| Classe | Rôle |
|---|---|
| `EIkkiSupply`, `FIkkiAmmo` (`Data/IkkiSupply.h`) | Ce qui s'use et se rachète (vie, bouclier, Flux, balles, missiles) ; réserve de munitions d'une arme (`Ammo` du canon et du lance-missiles, comptée chez le pilote). |
| `UIkkiSupplyRules` | Sous-système : `Data/Ravitaillement.csv` (Element;Classe;Maximum;Prix;Recharge ; Recharge = points par seconde en vol ; Prix = de vide à plein ; Maximum vide = réglé ailleurs : vie, bouclier et Flux viennent de la fiche de l'avion). `UIkkiLoadoutComponent` applique les maximums. |
| `UIkkiAircraftCondition` (+ `UIkkiAircraftConditionSave`) | Sous-système, gardé sur le PC par personnage : état de l'avion entre deux maps, en parts de 0 à 1 ; `GetPrice`, `Buy`, `BuyAll` (selon les crédits s'il n'y en a pas assez). |
| `UIkkiConditionComponent` | Sur l'avion : le pilote envoie l'état gardé au serveur en arrivant (une fois par map), puis note l'état pendant le vol. Le serveur y fait remonter vie et bouclier. Après avoir été abattu : au moins 25 % de munitions. |
| `SIkkiSupplyPage` (`UI/Town/`) | Page de rachat, aussi sur les pads (`UIkkiAircraftCondition::OnBought` : l'avion reprend tout de suite ce qui est acheté) : fenêtre à l'arrivée en ville (`AIkkiPlayerController::OfferSupplies`, seulement s'il manque quelque chose) et boutique de genre RAVITAILLEMENT. |
- Bouclier : `UIkkiHealthComponent` a le bouclier de l'avion (`HullShield`, remonte en vol) et celui de la compétence (`SkillShield`, usé en premier). `GetShield` = les deux.

### UI/Inventory/
| Classe | Rôle |
|---|---|
| `UIkkiGameWindow` (`UI/`) | Fenêtre ouverte en jeu (avion, boutiques de la ville) : souris libre, l'avion va tout droit. |
| `SIkkiPauseMenu` (`UI/`) | Page de la touche Échap, en ville et en vol : Reprendre, Retour à l'accueil, Quitter le jeu. S'ouvre dans `UIkkiGameWindow` ; le jeu continue derrière. |
| `SIkkiAircraftWindow` (`UI/`) | Fenêtre de l'avion, la même en vol (contrôleur) et au hangar de la ville (`SIkkiShopWindow`) : onglets Vaisseaux, Mon avion (I), Compétences (K), Niveau et stats, Maîtrises. La touche de l'onglet ouvert ferme, une autre change d'onglet. Se rétrécit sur un écran étroit. |
| `SIkkiMyShipPage` | Onglet Mon avion : `SIkkiShipStage` au centre, quatre `SIkkiPartCard` autour, le sac (`SIkkiSlotGrid`, filtres Tout / Pièces / Matériaux) et `SIkkiStatBreakdownView` à droite. Souris sur une pièce du sac = stats si on la montait. |
| `SIkkiShipStage` | L'avion en grand (`IkkiIconLibrary::FindLargeBrush`, `Data/Icones/grands`), son nom, le niveau du pilote, et les traits vers les pièces (dessinés dans `OnPaint`). |
| `SIkkiItemPortrait` | Un avion ou un objet en grand sur son socle lumineux ; sert à `SIkkiShipStage` et à `SIkkiItemBrowser`. |
| `IkkiStatComparison` | Prépare les stats d'un objet pour `SIkkiStatBars` : un vaisseau à nu face à l'avion piloté à nu, une pièce face à celle qui est montée. Barre pleine = la plus grande valeur du jeu. |
| `SIkkiPartCard` | Un emplacement : case où déposer la pièce, type, nom, effet. |
| `SIkkiStatBreakdownView` | Les stats en total + parts (avion, pilote, pièces, buffs en cours), en chiffres et en barre, et l'écart avec un essai. |
| `IkkiStatBreakdown` (`Inventory/`) | Calcule ces lignes (les huit stats) pour un équipement donné, préfixes, suffixes, enchantements et buffs en cours compris. Moteur, armes et radar : dans leur fiche au survol. |
| `SIkkiItemBrowser` | Présentation commune des boutiques, de l'atelier et du hangar : filtre par classe (un hybride sort pour ses deux classes, un matériau toujours) et liste sur une colonne, objet en grand, stats comparées à droite. La page fournit la liste, le bas de chaque ligne et ce qui va sous l'image. |
| `SIkkiShipsPage` | Onglet Vaisseaux, le même en vol et au hangar de la ville : `SIkkiItemBrowser` avec les vaisseaux achetés et leurs pièces. Souris dessus = comparer ; un clic pilote le vaisseau (en ville seulement). |
| `SIkkiInventoryWindow` | Boutique Vendre : pièces du vaisseau piloté (4 cases) + sac (6 x 5), clic droit sur le sac = vendre. |
| `SIkkiSlotGrid` | Grille de `SIkkiItemSlot` : le sac ou le coffre. |
| `SIkkiItemSlot` | Une case : icône provisoire (`MakeIcon`, couleur + initiales, partagée avec les compétences), fiche au survol (`IkkiItemInfo` + gestes possibles), glisser-déposer (`FIkkiItemDragOp`). |

### Skills/ et UI/Skills/ (étape 22)
| Classe | Rôle |
|---|---|
| `FIkkiSkillDefinition` (`Data/`) | Une ligne de `Data/Competences.csv` (Id;Niveau;Nom;Classe;Effet;Puissance;Duree;Recharge;Couleur;Description). Briques : REPARATION (vie), BOUCLIER_RENDU (bouclier), ATTAQUE, DEFENSE, EVASION, BOUCLIER, MISSILES, VOLTE_FACE, SAUT_ARRIERE (Puissance = recul en m), GROUPE (lance les compétences de la colonne Groupe, « A+B+C »). Colonnes Flux et Groupe ; Cible = SOI (ou vide), MEMBRE (soi ou sa formation) ou JOUEUR (en plus, tout joueur à moins de 2 km) ou FORMATION (soi et tous les membres sur la map, sans choisir) ; Classe « - » = brique interne, absente de la fenêtre et de la barre. Colonnes Nombre (bombes, missiles, mines), Precision et Penetration (buffs ; la pénétration se retire de la défense de la cible) ; Bientot = OUI : ligne écrite d'avance, montrée à la boutique mais pas en vente, à vider une fois la brique codée en vol. |
| `UIkkiSkillCatalog` | Sous-système : lit le tableau ; plusieurs lignes du même Id = ses rangs 1, 2, 3… dans l'ordre de la colonne Niveau (niveau d'avion requis) : `FindRank`, `FindNextRank` ; `GetForClass`. |
| `UIkkiSkillBar` | Sous-système : barre de raccourcis 1 à 0, une par classe, gardée sur le PC (`UIkkiSkillBarSave`) ; remplie la première fois avec les compétences de la classe. |
| `UIkkiSkillComponent` | Sur l'avion : `UseSkill` (pilote, avec la cible) → le serveur vérifie (classe, recharge, vivant) et lance la brique. Buffs et recharges recopiés ; `ApplySkill` (serveur) lance un effet sans barre ni recharge ni Flux, pour de futurs objets ; une compétence se lance au rang acheté (`UIkkiLoadoutComponent::GetSkillRank`), un groupe lance chaque partie à son rang acheté (pas achetée : sautée), les buffs gardent le groupe en `SourceId`. `GetBuffStats(Acteur)` = effets en cours, lus par le canon, les missiles (Frénésie = plusieurs missiles), les tirs de mobs (évasion) ; défense et bouclier passent par `UIkkiHealthComponent`. Buffs perdus à la mort. Compétences à activer / désactiver (`IsToggle`, `IkkiSkillToggles.cpp`) : un effet sans fin qui prend du Flux chaque seconde et s'arrête à sec. Cibles et soins : `IkkiSkillTargets.cpp`. Marche arrière : `IsReverseOn`, lue par le vol (`WantsReverse`), dont la vitesse devient négative. |
| `UIkkiSkillTargetingComponent` | Sur le contrôleur : choix de la cible quand la colonne Cible est MEMBRE ou JOUEUR. Le curseur du vol, vert pendant le choix, sert à viser ; un pointeur à part (`HasOwnPointer`) quand la souris ne pilote pas (tourelle, vue arrière, posé) ; clic sur une bulle ou un avion, le sien compris (`AIkkiHUD::FindPlayerAt`, `UI/IkkiHUDTargeting.cpp`), touche `SelfCast` (à gauche du 1, absente de l'onglet Touches et de l'écran) = soi, même touche = annuler. La règle est `UIkkiSkillComponent::CanTarget`, la même pour l'affichage et le serveur. |
| `UIkkiSkillOwnership` (+ `UIkkiSkillOwnershipSave`) | Sous-système, gardé sur le PC : rangs achetés par le pilote, valables dans tous ses avions. `CanBuyNext`/`BuyNext` (prix en crédits = colonne Prix, pilote au niveau du rang), colonne Offert = OUI pour un rang donné d'office. Les rangs partent au serveur avec l'équipement (`FIkkiLoadout::SkillIds/SkillRanks`, vérifiés : rang existant, de la classe, pas au-dessus du niveau). |
| `SIkkiSkillRow` | Ligne de l'onglet Compétences : case, rang acheté, rang suivant (prix, niveau), bouton Acheter au hangar. |
| `SIkkiSkillShopPage` (`UI/Town/`) | Boutique des compétences : une ligne par compétence, son prochain rang à acheter, dans un `SIkkiItemBrowser`. « Tous » = seulement les compétences communes, un avion = seulement les siennes (`CommonApart`). |
| `IkkiSkillAreas.cpp` (`Skills/`) | Suite de `UIkkiSkillComponent` : ce qui agit autour de l'avion, dôme de la tourelle de défense (`IsDomeOn` = avion immobile) et provocation des mobs (`UIkkiMobAttackComponent::Taunt`). |
| `IkkiSkillComparison` (`UI/Skills/`) | Stats d'un rang en barres, comparées au rang qu'on a. **Seul endroit** qui nomme Puissance, Nombre et Precision selon l'effet. |
| `UIkkiFluxComponent` | Sur l'avion : jauge de Flux (étape 24). Taille (avion + points) et recharge : fiche de l'avion (`UIkkiShipSheets`). Le serveur recharge et dépense (`TryConsume`, appelé par `UIkkiSkillComponent` avec la colonne Flux de `Competences.csv`) ; le pilote reçoit la valeur (COND_OwnerOnly). HUD : barre violette au-dessus des compétences, case voilée s'il manque du Flux. |
| `SIkkiSkillsPage`, `SIkkiSkillSlot` | Onglet Compétences : compétences de la classe + barre ; glisser sur la barre, clic droit pour retirer. |
| `SIkkiStatsPage` | Onglet Niveau et stats : stats de l'avion en direct (`IkkiAircraftStats`) + `SIkkiStatPoints`. |
| `AIkkiHUD::DrawSkillBar` (`UI/IkkiHUDSkills.cpp`) | Barre en bas de l'écran : icône, touche, recharge, buff en cours. |

### Mastery/ (étape 45 : maîtrises, les niveaux gagnés à l'usage)
| Classe | Rôle |
|---|---|
| `FIkkiMasteryDefinition`, `UIkkiMasteryCatalog` | Une ligne de `Data/Maitrises.csv` (ce qui fait monter, XP par unité, bonus au niveau maximum) ; sous-système qui le lit, avec `Data/NiveauxMaitrise.csv` (Niveau;XP pour passer au suivant ; niveau max = dernière ligne avec XP + 1). |
| `UIkkiMasteries` (+ `UIkkiMasterySave`) | Sous-système, gardé sur le PC par personnage : niveau et XP de chaque maîtrise. Rien à voir avec le rang acheté (`UIkkiSkillOwnership`). |
| `UIkkiMasteryXpComponent` | Sur l'avion : **seul endroit** qui donne l'XP. Serveur : tirs qui touchent, compétences, soins, bouclier (`Report…`). Pilote : boost, tonneaux, marche arrière. Remise groupée, une fois par seconde ; un niveau gagné renvoie l'équipement au serveur. |
| `IkkiMasteryEffects` | **Seul endroit** qui applique les bonus : compétences, boost, tonneau, attaque des armes. |
| `UIkkiCombatStateComponent` (`Combat/`) | En combat : visé, touché, ou a touché un ennemi il y a moins de 10 s. |
| `FIkkiShotSource` (`Combat/`) | D'où vient un missile (tir normal ou salve de bombardement numérotée), porté jusqu'à la touche. |
| `FIkkiOwnedSkillSet` (`Skills/`) | Compétences achetées de l'avion, déjà améliorées par les maîtrises (`UIkkiLoadoutComponent::FindSkill`) : tout le jeu en vol lit celles-là, pas le catalogue. |
| `SIkkiMasteriesPage` (`UI/Skills/`) | Onglet Maîtrises : niveau, barre, ce qui fait monter. |
| `IkkiMasteryInfo` (`UI/Skills/`) | Remplit la fiche au survol d'une maîtrise : bonus au niveau du pilote, puis au niveau maximum. |
- Les niveaux partent au serveur avec l'équipement (`FIkkiLoadout::Masteries`, bornés par `IkkiLoadoutCheck`) puis à tous. `ApplyLoadout` est dans `IkkiLoadoutComponentEffects.cpp`.

### Progression/ (étape 23 : niveaux et points)
| Classe | Rôle |
|---|---|
| `UIkkiProgressionRules` | Sous-système : lit `Data/Niveaux.csv` (Niveau;XP pour passer au suivant;Points gagnés à ce niveau ; niveau max = dernière ligne) et `Data/Stats.csv` (Id;Nom;ParPoint;Unite;Note : ce que donne un point, avant le coefficient de l'avion). Colonne Maximum de `Stats.csv` : plafond du total en vol, appliqué par `UIkkiSkillComponent`. Colonne Signe : MOINS = la valeur, positive dans les tableaux et le code, s'écrit avec un moins à l'écran (réact). Icone, Couleur et Description : sa ligne dans l'onglet Niveau et stats. |
| `FIkkiStatDefinition`, `EIkkiStat` (`Data/`) | Les huit stats à points : ATTAQUE, PRECISION (sans effet avant l'étape combat), CADENCE, EVASION, DEFENSE, VIE, BOUCLIER, FLUX. |
| `UIkkiProgression` (+ `UIkkiProgressionSave`) | Sous-système, gardé sur le PC : un seul niveau de pilote et une seule répartition de points pour tous les avions. Une sauvegarde d'avant (niveaux par classe) est convertie au chargement : meilleur niveau de classe, points à replacer. `GetFreePoints`, `AddPoint` (gratuit), `RefundPoint` (prix en crédits ou en objets par palier, 0 = gratuit : `Data/Reprise.csv` De;A;Objet;Quantite, lu par `UIkkiProgressionRules::GetRefundCost`). |
| `UIkkiXpReceiverComponent` | Sur l'avion : le serveur appelle `GiveXp` quand un mob meurt (dernier qui l'a touché) ; chez le joueur, l'XP va au pilote ; message « +N XP » ou « Pilote LvN ! » pour le HUD. |
| `SIkkiStatPoints` (`UI/Skills/`) | Niveau, XP, points libres, une ligne par stat avec son nombre de points entre « − » et « + » (« − » grisés tant que le bouton Restat n'est pas enfoncé), prix du prochain point repris (« − » au hangar ; partout hors Shipping). |
| `IkkiStatPointInfo` (`UI/Skills/`) | Remplit la fiche au survol d'une stat à points : bonus des points, avion à nu, total et coefficient. |
- Le joueur envoie son niveau de pilote et ses points avec son équipement (`FIkkiLoadout`) ; le serveur les borne (niveau max, total de points) puis tout le monde les applique : vie, bouclier et cadence dans `UIkkiLoadoutComponent`, attaque/défense/évasion ajoutées aux buffs dans `UIkkiSkillComponent::GetBuffStats`. Tout s'additionne.
- XP des mobs : colonne XP de `Mobs.csv` (vide = Vie / 10). Rang des compétences : colonne Niveau de `Competences.csv` = niveau du pilote à partir duquel la ligne s'applique.

## Flux des touches
Souris / Z / S / Q / D / X / R → `UIkkiInputSetup` (actions) → `AIkkiPlayerController` → `UIkkiFlightComponent` du pawn → `AIkkiHUD` lit l'état pour l'affichage.

## Configuration
- `Config/DefaultEngine.ini` : `AIkkiGameMode` est le mode de jeu par défaut.
- `Config/DefaultInput.ini` : Enhanced Input activé.

### Formation/ (étape 28)
| Classe | Rôle |
|---|---|
| `IkkiFormations` | **Seul endroit** des règles : 6 joueurs au plus, chef = plus petit rang, mot de passe. Lecture partout (`GetAll`, `GetFormationOf`, `IsLeader`), changements sur le serveur (`Create`, `Join`, `Leave`, `MakeLeader`). |
| `FIkkiFormationMembership` | Place d'un joueur : numéro de formation, rang, mot de passe demandé ou non. Le mot de passe lui-même reste sur le serveur. |
| `AIkkiPlayerState` (`Core/`) | Porte la formation du joueur, recopiée à tous ; `CopyProperties` la garde au changement de map. |
| `UIkkiFormationComponent` | Sur le contrôleur : demandes au serveur (créer, rejoindre, quitter, inviter, exclure, nommer chef), invitation par `OpenQuestion`, messages par `UIkkiWarpComponent::ClientShowMessage`. |
| `UIkkiFormationFlightComponent` | Sur l'avion, chez son pilote seulement : vol accroché au chef (G). Donne la place à tenir dans le V (`ComputeStep`) ; `UIkkiFlightComponent` y va, et la souris tourne la vue pour viser (`UIkkiCameraComponent::SetAimOffset`). Réglages : `FIkkiFormationFlightSettings`. |
| `SIkkiFormationWindow` (`UI/Formation/`) | Fenêtre de la touche F, en ville et en vol. |
| `AIkkiHUD::DrawFormation` (`UI/IkkiHUDFormation.cpp`) | Une bulle par autre membre à gauche (nom, vie, bouclier ; pas soi-même), et son nom au-dessus de lui. |

### Network/
| Classe | Rôle |
|---|---|
| `UIkkiWarpComponent` | Sur le contrôleur : voyage de zone, avec `?from=` (zone quittée) pour arriver devant le portail du retour (`AIkkiTestArena::GetArrivalTransform`). Seul = `OpenLevel(Entry?solo?zone=N)` ; en ligne = demande au serveur, puis question et messages du vote. La ville voyage comme une zone (`zone=-1`). Accueil = retour au menu, sans vote. Affiche `SIkkiLoadingScreen`. |
| `UIkkiWarpVoteComponent` | Sur le Game Mode (serveur) : vote du groupe quand un joueur passe un portail. Tous acceptent = `ServerTravel` ; un refus ou 20 s sans réponse = personne ne part. Voyage « seamless » (`bUseSeamlessTravel`) : la connexion reste ouverte, chaque joueur reçoit un nouveau contrôleur à l'arrivée. Dans l'éditeur (Play), Unreal le désactive : essayer en Standalone ou en release. |
| `UIkkiOnlineSessions` | Sous-système du Game Instance, seul endroit qui parle au service en ligne (Steam, ou NULL sans Steam) : `HostGame` (crée la partie visible des amis puis ouvre `Entry?listen`), `RefreshFriends`/`GetFriends`, `JoinFriend` (trouve et rejoint la partie d'un ami, marquée `IKKI`), `JoinAddress` (IP, tests), invitations Steam acceptées. |
| `FIkkiNetState` | État compact d'un avion : heure d'envoi, position, vitesse, orientation, inclinaison visuelle (roulis, tangage et lacet du modèle). |
| `UIkkiNetSyncComponent` | Sur l'avion. Pilote : envoie son état 30 fois/s (RPC serveur non fiable ; l'hôte publie directement). Serveur : relaie (`ReplicatedState`, sauf au pilote). Autres machines : affichent l'avion 0,1 s dans le passé en glissant entre deux états (prolongé 0,25 s au plus si rien n'arrive, téléporté si saut > 100 m). Réglages : `FIkkiNetSettings`. |

## Réseau (étape 9)
- **Chacun pilote le sien sans attendre** : le vol tourne sur la machine du joueur, qui envoie son état. Le serveur relaie, sans resimuler. Pas de mouvement répliqué par Unreal (`SetReplicateMovement(false)`).
- **Les autres avions** suivent les états reçus (interpolation) : vol, réapparition et tirs ne tournent pas pour eux.
- **Terrain** : l'arène est répliquée (toujours pertinente), puis chaque machine construit le même relief, les mêmes piliers et anneaux. Lumières non répliquées (une par machine).
- **Canon en ligne (9b)** : les avions ont `Health` et `Targetable`. Avion abattu : le serveur remet la vie et demande au pilote de réapparaître (`UIkkiRecoveryComponent::ClientRespawn`).
- **Pas encore en ligne** : missiles (un missile local ne blesse pas un autre joueur). Pas encore de vérification anti-triche des positions reçues.
- Tester dans l'éditeur : menu à côté de Play, « Number of Players » = 2, « Net Mode » = « Play As Listen Server ».

## Niveaux Unreal (`Content/Maps/`)
- `Archipel` : première map, modifiable à la main dans l'éditeur (sculpter, poser du décor). Play depuis ce niveau : on y vole tout de suite. Un niveau est binaire : une seule personne le modifie à la fois.
- `Outils/Maps/creer_archipel.py` en a fait la première version, à partir du relief `archipel.r16` (calculé par `archipel_relief.mjs`). Il refuse de tourner si le niveau existe.
- `Outils/Maps/poser_decor.py` y a posé le décor (`Content/Maps/Decor/`) : aiguilles, arches et épave sont des acteurs à déplacer (dossier Decor de la liste) ; les arbres se peignent et s'effacent avec l'outil Feuillage. Formes créées pour le jeu par `decor_formes.mjs`, places par `decor_places.mjs`, aides de matériaux dans `ikki_materiaux.py`.
- `Outils/Maps/troncs.py` rend solides les troncs des arbres peints, feuillage traversable (`UIkkiTreeCollision`, module `IkkiEditor`) ; `SOLID = False` pour revenir en arrière.
- `Outils/Maps/poser_lointain.py` pose les montagnes au-delà du bord (acteur `Lointain`, sans collision, calculé par `archipel_lointain.mjs`). Relancé, il refait seulement leur matière ; la brume qui les cache est `MIST` dans `ikki_materiaux.py`, partagée avec la mer. Règle pour toute map : du relief au-delà de la limite de vol. Si on sculpte le relief tout au bord, le raccord est à refaire.
- `Outils/Maps/texturer_archipel.py` refait les matières et le ciel de l'archipel, sans toucher au relief ni au décor. Le code du sol et des rochers est dans `ikki_sol.py`, celui des nuages dans `ikki_nuages.py` (quantité : `COVER`), leur pose dans `ikki_ciel.py` (acteur `Nuages`, et ombre par la lumière du soleil). Images dans `textures/`, préparées par `textures_sol.py` et `nuages_bruit.py`.
- Module `IkkiEditor` (éditeur seulement) : `UIkkiMapBuilder::CreateLandscape`, pour ce script.
- Les décors d'autres auteurs vont dans `CREDITS.md` ; leurs fichiers restent hors du dépôt public, sauf domaine public (CC0).
