# Journal des étapes

## Étape 0 : projet vide (19/12/2026)
- Créé à la main : `ProjectIkki.uproject` (UE 5.9), module C++ `ProjectIkki`, cibles Game et Editor, `AIkkiGameMode` vide, Config minimale, `.gitignore`.
- Documents : `CLAUDE.md`, `ARCHITECTURE.md`, `JOURNAL.md`.
- À tester par Ced : le projet s'ouvre dans l'éditeur sans erreur.
- Validé par Ced le 19/12/2026 : le projet s'ouvre et affiche une map.

## Étape 1 : vol de base (19/12/2026)
- Avion provisoire en blocs (`AIkkiAircraftPawn`), vol dans `UIkkiFlightComponent` : souris = curseur virtuel dans un cercle, l'avion tourne d'autant plus vite que le curseur est loin du centre et s'incline dans les virages. Z = rapide, S = lent, rien = normal.
- Touches créées dans le code (`UIkkiInputSetup`), HUD provisoire (`AIkkiHUD`), terrain d'essai avec piliers (`AIkkiTestArena`).
- Pas encore de retour à l'horizon (étape 2).
- À tester par Ced : Play, cliquer dans la vue, piloter. Maj+F1 libère la souris.
- Retour de Ced : bien dans l'ensemble, mais l'avion restait bloqué après avoir percuté le sol, et on pouvait sortir de la zone.
- Correctif : rebond au sol (nez relevé à 15°, perte de vitesse selon l'angle du choc), sortie automatique si l'avion est enfoncé dans un obstacle, `UIkkiRecoveryComponent` (réapparition hors zone ou si bloqué 1,5 s).
- Validé par Ced le 19/12/2026 : vol bien (un peu mou, à régler plus tard), rebond au sol « vraiment excellent ». Fusionné dans `main`.

## Strafe et rebond sur les obstacles (19/12/2026, branche etape-3-strafe)
- Demande de Ced : Q/D font glisser l'avion sur le côté en l'inclinant, pendant que la souris garde le contrôle du nez (glisser à droite en pointant à gauche). Le double appui (tonneau) viendra ensuite.
- `UIkkiStrafeComponent` + `FIkkiStrafeSettings` ; le vol ajoute la glissade et l'inclinaison.
- Rebond sur les murs et colonnes : le cap est réfléchi si le choc n'est pas trop rasant.
- Validé par Ced le 19/12/2026 : strafe, rebond sur les colonnes, sensibilité souris 0,0055.

## Étape 2 : horizon et boucles (19/12/2026, branche etape-2-horizon)
- Demande de Ced : le nez ne doit jamais s'arrêter en haut ; on peut boucler, et l'horizon automatique remet l'avion à l'endroit pendant la manœuvre.
- Orientation du vol passée en quaternion (seul `UIkkiFlightComponent` change pour le vol ; strafe, rebonds et vitesses inchangés).
- `UIkkiHorizonComponent` : automatique par défaut, X = mode libre, R (mode libre) = redressement de 45° par pression.
- Retour de Ced : « excellent », mais R doit redresser en continu tant qu'il est maintenu, pas par pressions. Changé : R maintenu = redressement progressif à 90°/s (`RelevelRollRate`).
- Retour de Ced : trop lent, passé à 225°/s. Pour l'étape caméra : dans le jeu qu'il connaît, redresser et vue arrière étaient la même touche (décision reportée).
- Validé par Ced le 20/12/2026 : boucles, horizon automatique, X, R maintenu à 225°/s. Fusionné dans `main`.

## Étape 3 : tonneau, boost, rase-mottes (20/12/2026, branche etape-3-tonneau-boost)
- Feu vert de Ced le 20/12.
- `UIkkiRollComponent` : double appui Q ou D (0,3 s) = tonneau d'un tour en 0,5 s avec écart sur le côté, recharge 1,5 s.
- `UIkkiBoostComponent` : Espace maintenu = 14000 cm/s, réserve de 3 s, recharge 0,4 s/s.
- `UIkkiGroundSkimComponent` : jusqu'à +4000 cm/s sous 15 m de hauteur, plus rien au-dessus de 80 m.
- HUD : réserve de boost, recharge du tonneau, bonus de rase-mottes.
- Retour de Ced : timing du tonneau et boost bien. Écart du tonneau trop grand : 5000 → 1700 cm/s. Délai de recharge du boost supprimé (0 s) pour les petits coups.
- Validé par Ced le 20/12/2026 : tonneau, boost par petits coups (il faut doser, pas de plafond à ajouter), rase-mottes. Réserve de boost un peu courte : à revoir plus tard. Fusionné dans `main`.

## Release 0.1 (20/12/2026, branche release-0.1)
- Demande de Ced : une version Windows à zipper et donner.
- Config : carte de départ /Engine/Maps/Entry, /Engine/BasicShapes toujours empaquetées (chargées par LoadObject), Shipping.
- Empaquetage RunUAT BuildCookRun hors du dépôt, dans J:\DEV\CLAUDE\ProjectIkki_Release (zip 320 Mo). Aucun secret dedans. `Build/` ajouté au .gitignore.
- Testée par Ced le 20/12/2026 : la version empaquetée marche. Fusionné dans `main`.

## Correctif : horizon automatique en montée (20/12/2026, branche correctif-horizon-auto)
- Retour de Ced : en horizon automatique, en montant, l'avion se décale sur le côté et on ne peut pas boucler.
- Cause : la correction de roulis restait forte (jusqu'à 220°/s) même nez vers le ciel, et retournait l'avion en haut de la boucle.
- Correctif (accord de Ced) : vitesse maximale 90°/s ; aucune correction tant que la souris commande le tangage ; correction plus douce quand le nez est loin de l'horizontale. R (mode libre) inchangé.
- Échap quitte le jeu (dans la version empaquetée, il ne faisait rien).
- Retour de Ced : mieux, mais long délai avant la remise à plat (le curseur devait revenir presque au centre). Réglé : l'horizon cède progressivement entre 0,15 et 0,5 de commande de tangage (`ManeuverStartInput`/`ManeuverFullInput`), vitesse max 115°/s (Ced : ne pas trop accélérer), correction moins réduite nez incliné.
- Retour de Ced : il préfère que l'horizon redresse tout le temps, sans attendre. Blocage pendant la manœuvre retiré ; gardé : 115°/s max et correction plus douce nez vers le ciel.
- Validé par Ced le 20/12/2026 : redressement tout le temps, « le timing est bon ». Pour une vraie boucle : mode libre (X). Fusionné dans `main`, release 0.2.

## Étape 4 : caméra (20/12/2026, branche etape-4-camera)
- Plan confirmé par Ced : R maintenu = vue arrière (caméra devant l'avion, passage très rapide mais pas instantané), souris = caméra sur 360° haut/bas, avion tout droit sans pouvoir tourner, remise à plat en mode libre. R relâché = vue normale, la direction reprend où le curseur était.
- `UIkkiCameraComponent` (nouveau dossier `Camera/`) tourne le bras de caméra ; `UIkkiFlightComponent::SetSteerSuspended` ; le contrôleur fait tout le geste R dans `SetLookBackHeld`.
- Retour de Ced : caméra vraiment bien, retour en vue normale parfait ; le passage en vue arrière doit être très rapide (pas instantané : une future classe tirera peut-être vers l'arrière). `LookBackSpeed` 45 (au lieu de 18), retards de caméra coupés pendant la vue arrière.
- Retour de Ced : au relâchement de R, l'avion semblait bondir en avant (le retard de suivi de la caméra revenait d'un coup). Corrigé : retard de suivi toujours actif, seul le retard de rotation est coupé en vue arrière.
- Ced a du mal à se faire à la caméra : essai avec le haut et le bas de la souris inversés pendant R (`bInvertOrbitPitch`).
- Ced : en vue arrière la caméra est trop près. Bras de caméra 2600 cm en vue arrière (`LookBackArmLength`), 1400 en vue normale.
- Ced : en vue arrière la caméra tournait autour d'un point resté derrière l'avion (retard de suivi). Retard de suivi presque nul pendant R (`LookBackLocationLagSpeed` 80), avec retour en douceur au relâchement. Bras ramené à 1800 cm en vue arrière (sans retard, la caméra n'est plus rapprochée).
- Validé par Ced le 20/12/2026 (haut/bas inversé gardé). Fusionné dans `main`.
- Complément demandé par Ced : molette = zoom de la caméra pendant R (200 cm par cran, de 7 à 50 m), distance gardée d'une fois sur l'autre.
- Zoom validé par Ced le 20/12/2026. Fusionné dans `main`.

## Étape 5 : HUD, visée et cibles d'entraînement (20/12/2026, branche etape-5-hud)
- Discussion avec Ced (notée dans CONCEPTION.md section 4) puis feu vert sur ce plan :
- Grand cercle de la souris aux deux tiers de la hauteur de l'écran.
- Cercle de visée au centre de l'écran (`UIkkiAimComponent`, cône de 4°, portée 400 m), rouge quand une cible est dedans.
- Cinq cibles d'entraînement immobiles ; carré si dans le grand cercle, flèche au bord sinon.
- Jauge de boost. `CreateBlock` déplacé dans `UIkkiVisualLibrary` (partagé par l'avion et les cibles).
- Retour de Ced : bien. Collisions entre avions retirées (l'avion ignore le canal Pawn, les cibles sont des Pawn) ; décor et sol inchangés.
- Validé par Ced le 20/12/2026. Fusionné dans `main`.

## Étape 6 : ciblage et canon (20/12/2026, branche etape-6-canon)
- Règles de Ced (CONCEPTION.md section 4) : Maj cible l'ennemi du cercle (change de cible, annule si vide) ; la cible reste ciblée hors du cercle jusqu'à la portée ; gros triangle rouge dessus. Bombardier : canon normal mais faible, skills de bombardement sans ciblage.
- `UIkkiAimComponent` : ciblage ; vue tirée du contrôleur (`GetPlayerViewPoint`).
- `UIkkiCannonComponent` : rafale 10 balles/s, 10 dégâts, touche assurée si la cible ciblée est dans le cercle ; traînées dessinées par le HUD.
- `UIkkiHealthComponent` ; cibles d'entraînement à 200 PV, réapparition 5 s.
- HUD : cercle orange (cible dans le cercle, Maj pour cibler), rouge (cible ciblée dedans, le canon touche).
- Validé par Ced le 20/12/2026. Fusionné dans `main`.

## Étape 7 : missiles (20/12/2026, branche etape-7-missiles)
- Plan validé par Ced : clic droit = missile visible avec traînée ; suit la cible ciblée (même hors du cercle), sinon tout droit ; recharge réglable par lance-missiles (1,5 s) ; disparaît au bout d'un temps (6 s) ou contre le décor.
- Ced : un tonneau esquive le missile, qui est alors perdu et ne touchera plus personne (`DodgeDistance` 30 m, prêt pour les futurs ennemis).
- 70 dégâts (cible à 200 PV), 160 m/s, virage 180°/s.
- Ced : comme pour le canon, le missile n'est guidé que si la cible ciblée est dans le cercle de visée au moment du tir ; sinon tout droit.
- Validé par Ced le 20/12/2026. Fusionné dans `main`.

## Étape 8 : course à points de passage (20/12/2026, branche etape-8-course)
- Plan validé par Ced : départ (anneau 0) qui lance le chrono, boucle de 9 anneaux dans l'ordre (dont des passages bas pour le rase-mottes), retour au départ = arrivée, tours enchaînés ; anneau suivant vert, flèche verte hors écran, chrono, dernier et meilleur temps.
- `AIkkiRaceCourse`, `AIkkiRaceGate`. HUD réparti en trois fichiers (il dépassait 300 lignes) ; `ProjectIfInFront` et `DrawEdgeArrow` partagés par les cibles et la course.
- À régler plus tard (Ced) : la distance de ciblage est trop courte.
- Retour de Ced : le 2e anneau invisible (fin et lointain, d'autres en partie dans le sol). Anneaux plus grands (rayon 25 m) et épais (3 m), toujours à 5 m au-dessus du sol, piliers retirés autour des anneaux.
- Ced : des anneaux semblaient sortir de la carte. Tracé resserré (60 %), tout tient à moins de 1,1 km du départ.
- Cause probable de l'anneau « sous la map » : l'éditeur ouvre par défaut la carte modèle OpenWorld de l'Unreal (un relief plus haut que notre sol). L'éditeur ouvre maintenant la carte vide Entry, comme le jeu empaqueté (`EditorStartupMap`).
- Idée de Ced : chaque anneau mesure la hauteur du sol sous lui (rayon vers le bas, objets fixes seulement) et se place au-dessus, quelle que soit la carte. Le missile ne s'arrête plus que sur les objets fixes (pas sur les avions).
- Validé par Ced le 20/12/2026 (meilleur temps mémorisé OK). L'éditeur ouvre maintenant la carte vide Entry. Fusionné dans `main`.

## Terrain avec relief (20/12/2026, branche terrain-relief)
- Demande de Ced : ne plus voler sur un sol plat. Nouveau `UIkkiTerrainComponent` (maillage procédural, plugin ProceduralMeshComponent) qui remplace le plan plat.
- Collines jusqu'à 2000 m (150 m puis 600 m avant), vallées, plaines plates pour le rase-mottes ; zone plate de 400 m autour du départ. Le terrain est calculé (pas de fichier image) : identique dans l'éditeur, le jeu empaqueté et, plus tard, chez tous les joueurs en ligne.
- Les piliers et les cibles se posent sur le relief ; les anneaux mesuraient déjà la hauteur du sol.
- Ced : 150 m paraît plat. Sommets montés à 600 m.
- Ced : 600 m un peu mieux, encore plus haut. Sommets à 2000 m ; plafond de la zone monté de 3 à 5 km.
- Ced : les montagnes plaisent, mais des anneaux à nouveau dans le sol (pentes raides). Chaque anneau prend maintenant le plus haut point du relief dans un disque de 50 m autour de lui, plus 15 m de marge.
- Validé par Ced le 20/12/2026 (montagnes à 2000 m, anneaux au-dessus du relief). Fusionné dans `main`, release 0.4.

## Correctif : boost à vide (20/12/2026, branche boost-vide)
- Bug vu par Ced dans la 0.4 : réserve vide, le boost continuait. La recharge immédiate le rallumait à chaque image. Maintenant, une fois la réserve vidée, il faut relâcher Espace pour pouvoir rebooster.
- Validé par Ced le 20/12/2026. Fusionné dans `main`, release 0.4.1.

## Étape 9a : se voir voler en ligne (20/12/2026, branche etape-9-reseau)
- Ced laisse Claude attaquer le réseau. Plan en 4 petites étapes dans CONCEPTION.md section 8.
- Chaque joueur pilote son avion sur sa machine, sans attendre le serveur, et envoie son état 30 fois par seconde. Le serveur relaie aux autres. Les autres avions sont affichés 0,1 s dans le passé et glissent entre deux états reçus (`UIkkiNetSyncComponent`).
- Le terrain est répliqué puis reconstruit par chaque machine (même calcul). Les joueurs apparaissent à 30 m les uns des autres.
- Pas encore en ligne : tirs, dégâts, cibles (chacun les siennes).
- Testé à deux dans l'éditeur par Ced le 20/12/2026 : « ça marche bien ». Fusionné dans `main`.

## Étape 9b : canon en ligne (20/12/2026, branche etape-9b-combat)
- Les avions des joueurs ont des points de vie et peuvent être ciblés (Maj) comme les cibles d'entraînement.
- Le canon touche comme avant (cible verrouillée dans le cercle = touché) ; ce que le tireur voit fait foi, le serveur vérifie seulement la portée (avec une marge pour le retard), applique les dégâts et montre la rafale aux autres joueurs.
- Avion abattu : il réapparaît au départ avec toute sa vie. Le HUD affiche sa propre vie.
- Missiles en ligne : étape suivante.

## Étape 10 : menu d'accueil et Steam (20/12/2026, branche etape-10-menu, empilée sur etape-9b-combat)
- Ced : l'étape 9b n'a pas pu être bien testée (avion sous le terrain), à reprendre plus tard ; on passe au menu. Steam choisi directement (pas d'IP à taper, pas de ports à ouvrir), avec la liste d'amis dans « Rejoindre ».
- Menu au lancement du jeu (mode menu du Game Mode), terrain en décor : Héberger, Rejoindre, Jouer seul, Réglages, Quitter. Charte graphique réutilisable dans `UI/Kit` (couleurs, polices, bouton, panneau).
- Steam : `UIkkiOnlineSessions` crée une partie visible des amis, liste les amis connectés, rejoint la partie d'un ami (ou une invitation Steam). « Rejoindre par IP » reste pour tester seul sur un PC.
- Réglages : sensibilité de la souris, gardée d'une partie à l'autre.
- Dans l'éditeur, Play à plusieurs joueurs saute le menu ; Play à un joueur montre le menu (« Jouer seul » pour voler).
- Ced : réglages en onglets comme dans tous les jeux. Graphismes (qualité, plein écran), Gameplay (souris), Touches (liste ; modifiables plus tard). Les touches sont maintenant dans une seule table de `UIkkiInputSetup`, lue aussi par l'onglet.

## Étape 11 : hangar du hub (20/12/2026, branche etape-11-hangar, empilée sur etape-10-menu)
- Ced : test Steam reporté (son frère n'est pas dispo). Hangar en petite étape : bouton Hangar dans le menu ; vaisseau qui tourne au centre ; équipement à gauche (provisoire) ; boutiques à droite (pages vides) ; Décoller (vol seul pour l'instant) et Retour.
- La silhouette de l'avion est partagée entre l'avion et le hangar (`CreatePlaceholderShip`).
- Testé par Ced le 20/12/2026 : fonctionne. Mais le hub sera plutôt une ville simple où l'on marche, avec des boutiques ; on ne peaufine pas cette page. À faire plus tard : un inventaire en fenêtre à cases avec des icônes à déplacer.

## Étape 12 : portails (warp) entre zones (20/12/2026, branche etape-12-portails)
- Demande de Ced : un grand cercle qu'on traverse pour passer d'une zone à l'autre ou revenir en ville, avec un petit chargement.
- Deux zones (Vallée verte, Canyon rouge : autre relief, plus haut, sol ocre). Deux portails devant le départ : violet vers l'autre zone, doré vers la ville (= menu pour l'instant). Écran « Chargement : ... ». Nom de la zone dans le HUD.
- En ligne : le serveur emmène tout le groupe (ServerTravel). Le portail doré fait quitter la partie à celui qui le prend.
- Partagé : anneau de blocs (`CreateRing`) et passage d'un disque (`SegmentCrossesDisc`) servent aux anneaux de course et aux portails.

## Étape 13 : inventaire et objets (20/12/2026, branche etape-13-inventaire, empilée sur etape-12-portails)
- Objets dans des fichiers Excel (CSV), une liste par type dans `Data/Objets/` ; 18 objets de départ (4 canons, 2 missiles, 4 moteurs, 4 blindages, 4 électroniques). Ced ajoute ou retire une ligne, le jeu relit au démarrage.
- Fenêtre d'inventaire (touche I) : 5 cases d'équipement + sac de 30 cases, glisser-déposer, infobulles. Gardé sur le PC.
- Le hangar montre l'équipement réel ; chaque boutique liste les objets de son type (achat plus tard).
- Pas encore : effet des objets sur l'avion, achat, restriction par classe d'avion.

## Étape 14a : classe de l'avion et effets des objets (21/12/2026, branche etape-14a-objets)
- Feu vert de Ced le 21/12 (nouveau fil). Plan : 14a classe + effets, 14b crédits, drops et achat.
- Classe de l'avion choisie au hangar (C chasseur, B bombardier, S support, T tank), gardée sur le PC. Les objets d'une autre classe sont grisés (inventaire, boutiques) et ne se montent pas ; changer de classe démonte vers le sac ce qui ne va plus.
- Après test (Ced, 21/12) : blindage, moteur et électronique = un par classe ; canon et missile = un seul modèle pour tous (le tank se distinguera par ses skills). La colonne Classe accepte aussi plusieurs lettres (« CBS »).
- Effet de la Valeur (`IkkiItemEffects`) : canon et missile = dégâts, moteur = vitesse en % de la normale, blindage = vie en plus (base 200), radar du chasseur = portée de verrouillage en plus en %. Les autres électroniques (viseur, soins, bouclier) : effet plus tard. Case vide = valeur de base.
- En ligne : le serveur vérifie l'équipement envoyé par le pilote et le recopie à tous (`UIkkiLoadoutComponent`).
- HUD : vie en points (« Vie : 280 / 280 ») et classe de l'avion.
- Provisoire jusqu'à l'achat : les objets ajoutés aux listes arrivent dans le sac au lancement.
- Discussion avec Ced (21/12) : **l'armure donne la classe**. Les boutons C, B, S, T du hangar sont remplacés par le choix de l'armure (`SIkkiArmorPicker`) ; une armure est toujours montée ; en vol (touche I) la case armure est bloquée. Changer d'armure démonte vers le sac le moteur et l'électronique qui ne vont plus. Le serveur déduit la classe de l'armure. Une ancienne sauvegarde monte une armure de la classe choisie avant.
- Retour de test de Ced (21/12) : pas de boutons d'armure à part. L'inventaire s'ouvre aussi au hangar (I ou bouton « Inventaire (I) ») ; l'armure s'y glisse dans sa case comme les autres objets. En vol (I), on change tout sauf l'armure, bloquée jusqu'au hangar.
- Validé par Ced le 21/12/2026 (« c'est excellent »). Fusionné dans `main`.

## Étape 15 : bords de la map et mobs volants (21/12/2026, branche etape-15-mobs)
- Feu vert de Ced le 21/12 : mobs avant les crédits (14b). Mob volant d'abord ; Ced trouvait 8 mobs trop peu : 24 par zone, réglable (`FIkkiMobSettings` sur l'arène).
- 15a : `UIkkiZoneBoundsComponent`, quatre murs invisibles et un plafond à 4,5 km. L'avion rebondit sur les murs comme sur les piliers ; contre le plafond, le nez redescend. La réapparition hors zone reste en secours.
- 15b : `AIkkiFlyingMob`, petite silhouette violette ; balade de point en point (`IkkiMobWander`) : arrivée à plus de 300 m du bord (Ced : les mobs ne doivent pas sortir), chemin au moins 80 m au-dessus du plus haut relief rencontré (ils ne traversent pas le sol), sans traverser les piliers. Ciblable et abattable (150 PV), réapparaît ailleurs au bout de 20 s. Ne tire pas.
- En ligne : le serveur choisit les chemins et décide des dégâts ; seul le chemin passe par le réseau (`FIkkiMobLeg`), chaque machine calcule la position (fluide, très peu de données). Les missiles en ligne restent à faire : depuis un joueur qui rejoint, ils ne blessent pas encore les mobs (le canon, oui).
- Validé par Ced le 21/12/2026 (« ça fonctionne, ils sont bien éparpillés »). Fusionné dans `main`.

## Étape 14b : crédits, drops et achat (21/12/2026, branche etape-14b-credits)
- Feu vert de Ced le 21/12, après les mobs. Craft plus tard (« une chose à la fois »).
- Crédits : 1 000 au départ, gardés sur le PC ; affichés dans le HUD, l'inventaire, le hangar et les boutiques.
- Butin dans `Data/Butin.csv` (Source;Objet;Chance;Min;Max) : MOB_VOLANT (40 à 80 crédits, parfois un moteur, une électronique ou un blindage), CIBLE (10 à 20 crédits). Plus tard, chaque fiche de mob nommera sa table (Ced).
- Caisse dorée qui tourne là où le mob ou la cible est tombé ; le premier avion à moins de 30 m la ramasse (message dans le HUD) ; disparaît après 60 s. En ligne : caisse des mobs décidée par le serveur ; caisse des cibles d'entraînement propre à chaque joueur.
- Boutiques : bouton Acheter (prix retiré, objet dans le sac ; refus si pas assez de crédits ou sac plein).
- Fin du provisoire de la 14a : les objets ne sont plus ajoutés au sac au lancement.
- Lecture des CSV partagée (`IkkiCsv`) entre objets et butin.
- Validé par Ced le 21/12/2026 (« ça fonctionne bien, j'aime bien » ; graphismes à peaufiner plus tard). Fusionné dans `main`.

## Étape 16 : craft (21/12/2026, branche etape-16-craft)
- Feu vert de Ced le 21/12 (« garder l'esprit modulaire, pour modifier et enrichir »).
- Nouveau type d'objet Matériau (`Data/Objets/Materiaux.csv`) : Ferraille, Circuit, Cristal d'énergie. Ne se monte pas ; s'empile jusqu'à 99 par case (nombre sur l'icône) ; glisser une pile sur une autre du même matériau les réunit. Une boutique Matériaux en plus.
- Butin : les mobs lâchent de la ferraille (60 %), des circuits (30 %), parfois un cristal (8 %) ; les cibles un peu de ferraille. Message « 3 x Ferraille ».
- Recettes dans `Data/Recettes.csv` (6 pour commencer) ; page Atelier (bouton au hangar) : ce qu'on a / ce qu'il faut, Fabriquer.
- Code : piles dans `IkkiInventoryStacks.cpp`, recettes `UIkkiRecipeCatalog`, fabrication `IkkiCrafting`, page `SIkkiWorkshopPage`.
- Après test (Ced : « ça a l'air de marcher ») : 200 mobs volants par zone (au lieu de 24), posés au hasard sur toute la carte. Réseau : un mob n'est vérifié qu'une fois par seconde, chaque changement (nouveau bout de chemin, dégât, abattu) part tout de suite (ForceNetUpdate). HUD : carrés et flèches seulement pour les cibles à moins de 2 km (`MarkerRange`), plus la cible verrouillée et celles qui nous visent.
- Réglages de Ced en testant : trois portées distinctes, verrouillage (Maj) le plus loin : verrouillage 1,2 km (x3, `FIkkiAimSettings::Range`), missiles guidés à 800 m (x2, `FIkkiMissileSettings::Range`), canon 400 m (`FIkkiCannonSettings::Range`). Cercle rouge seulement à portée du canon.
- Boost (Ced) : réserve vidée à zéro = plus de boost jusqu'à la recharge complète (7,5 s), jauge rouge pendant ce temps. Réglage `RestartFraction` (1 = pleine, 0 = sans pénalité). Une réserve pas vidée se réutilise tout de suite.
- HUD (Ced) : carré jaune = cible trop loin pour la verrouiller, rouge = verrouillable (Maj), triangle = verrouillée. Rond central : orange quand la cible verrouillée est dans le cercle à portée des missiles, rouge à portée du canon, blanc sinon.
- Vente (Ced) : boutique Vendre au hangar, clic droit sur un objet du sac = vendu à moitié prix ; liste des objets vendus (20 derniers, vidée en quittant) avec Récupérer au prix de vente. Double-clic sur un objet du sac = monté dans sa case s'il convient (l'armure seulement au hangar).
- Validé par Ced le 21/12 à 23h30 (craft, vente, 200 mobs, portées, boost) ; fusionné dans main, release 0.7.

## Étape 17 : fiches de mobs (21/12/2026, branche etape-17-fiches-mobs)
- Feu vert de Ced le 21/12 23h32 (« allez, je suis chaud »).
- `Data/Mobs.csv` : une ligne par mob (Id;Nom;Vie;Vitesse m/s;Balade m;HauteurMin m;HauteurExtra m;Reapparition s;Couleur;Taille;Butin). Trois mobs : Guêpe (petite, rapide, fragile, jaune), Rôdeur (l'ancien mob violet), Cuirassé (gros, lent, costaud, rouge, meilleur butin).
- `Data/Peuplement.csv` (Zone;Mob;Nombre) : zone 1 = 120 guêpes, 60 rôdeurs, 20 cuirassés ; zone 2 = 60, 100, 40. Toujours 200 par zone.
- Butin : nouvelles tables MOB_PETIT et MOB_GROS. Les réglages de mobs en dur sur l'arène sont supprimés.
- Butin en groupes (Ced) : une ligne de Butin.csv peut nommer une autre table (groupe). PIECES_NIV1 liste les 12 pièces de niveau 1 une seule fois (la Chance y sert de poids : moteurs 4, électronique 3, blindages 2) ; MOB_VOLANT a 35 % d'en tirer une, MOB_GROS 50 % d'en tirer 1 ou 2.
- Validé par Ced le 21/12 à 23h53 (il passe au mob au sol) ; fusionné dans main.

## Étape 18 : mob au sol (21/12/2026, branche etape-18-mob-sol)
- Feu vert de Ced le 21/12 23h53. Colonne Type dans `Mobs.csv` (VOLANT ou SOL). Premier mob au sol : le Crabe (400 PV, 12 m/s, vert-gris, taille 1,5, butin MOB_SOL), 40 par zone.
- Code : base commune `AIkkiMob` (vie, mort, butin, réapparition), variantes `AIkkiFlyingMob` et `AIkkiGroundMob`. Le mob au sol est posé sur le relief par chaque machine, le réseau ne recopie que son chemin. Caisse de butin lâchée 10 m au-dessus du mob.
- Validé par Ced le 21/12 à 23h59 (« pas mal du tout ») ; fusionné dans main.

## Étape 19 : mobs qui ripostent (22/12/2026, branche etape-19-mobs-ripostent)
- Feu vert de Ced le 22/12 à 0h. Idée de Ced : des briques de comportement et d'attaque programmées une fois, assemblées dans Excel.
- `Data/Attaques.csv` (Id;Type;Degats;Portee m;Cadence s;VitesseTir m/s) ; brique BOULE (boule lente orange, visée là où sera l'avion). `Mobs.csv` : colonnes Comportement (PACIFIQUE, RIPOSTE, AGRESSIF) et Attaque. Guêpe pacifique, Rôdeur et Crabe ripostent, Cuirassé agressif (800 m).
- Esquive : c'est la machine du joueur visé qui dit si la boule le touche ; en plein tonneau, elle passe. Le serveur vérifie (bon tir, bonne cible, une seule fois).
- Mort du joueur : avion caché 3 s (« Abattu ! Réapparition dans N s »), puis départ de la zone avec toute sa vie. Rien de perdu.
- Clic droit gardé enfoncé (Ced) : un missile part à chaque fin de recharge.
- Aimant (Ced) : une caisse de butin file vers l'avion le plus proche à moins de 1,5 km, à 600 km/h (plus vite que le boost).

## Étape 20 : groupes de mobs (22/12/2026, branche etape-20-groupes-mobs, à la suite de la 19)
- Feu vert de Ced le 22/12 0h31. `Peuplement.csv` : Zone;Mob;Groupes;TailleMin;TailleMax;Rayon (m). Chaque groupe a un point au hasard ; ses mobs se baladent dans le rayon et réapparaissent près du point.
- `Mobs.csv` : Comportement FUYARD (s'enfuit 8 s, 2,5 fois plus vite, loin du tireur) et colonne Entraide (OUI : tout le groupe réagit au tireur).
- Réglage de départ : Guêpes fuyardes solidaires (tout l'essaim fuit), Rôdeurs ripostent en groupe, Crabes ripostent seuls, Cuirassés agressifs seuls.
- HUD (Ced) : de 2 à 7 km, un petit point de la couleur du mob (DotRange), qui rapetisse et s’efface en douceur avec la distance (1 à 3 px) ; il reste aussi sous le carré jusqu’à 300 m ; au-delà, rien (la carte fait 20 km).
- Les petits points conviennent à Ced (« pas mal du tout »).
- Étapes 19 et 20 validées par Ced le 22/12 à 1h05 (il demande la release 0.8) ; fusionnées dans main.

## Étape 21 : nouvelles attaques de mobs (22/12/2026, branche etape-21-attaques-mobs, à la suite de la 20)
- Feu vert de Ced le 22/12 0h53. Deux briques de plus dans `Data/Attaques.csv`, avec une colonne Virage (degrés/s, vide = tout droit) :
  - MISSILE : fuseau jaune qui vire vers l'avion ; un tonneau à moins de 30 m le fait décrocher (il file tout droit).
  - KAMIKAZE : le mob fonce lui-même sur l’avion (on voit bien l’avion qui charge, pas une boule) ; il disparaît sans butin puis réapparaît. L'abattre avant qu'il charge.
- Changer l'arme d'un mob = changer sa case Attaque dans `Mobs.csv`. Cuirassé : MISSILE_LOURD (1 km). Nouveau mob Frelon (orange, agressif, KAMIKAZE), en petits groupes.
- Mort du joueur : gros « GAME OVER » au centre de l’écran (Ced, clin d’œil aux vieux joueurs), compte à rebours dessous.
- Validé par Ced le 22/12 à 1h05 (« il va être temps de faire une petite release ») ; fusionné dans main, release 0.8.

## Correctif : tirs et kamikazes à travers le sol (22/12/2026, branche correctif-tirs-sol)
- Vu par Ced sur la release 0.8 : des mobs semblaient traverser le sol. C'étaient les Frelons kamikazes (et les missiles) qui, après avoir raté l'avion, filaient tout droit à travers le relief. Maintenant, un tir ou un kamikaze qui touche le relief ou le décor s'y arrête et disparaît.
## Étape 22 : compétences (22/12/2026, branche etape-22-competences)
- Feu vert de Ced le 22/12 à 18h14. `Data/Competences.csv` : une ligne par compétence et par niveau (Id;Niveau;Nom;Classe;Effet;Puissance;Duree;Recharge;Couleur;Description). Les compétences monteront de niveau avec l'avion (niveau 1 tant que la progression n'existe pas).
- Briques : REPARATION, ATTAQUE (+% dégâts), DEFENSE (-% dégâts reçus), EVASION (% de chances qu'un tir ennemi rate), BOUCLIER (absorbe des points de dégâts), MISSILES (plusieurs missiles par tir).
- Choix de Ced : Attaque, Défense, Évasion pour toutes les classes ; une par classe : Frénésie (chasseur, deux missiles par tir), Surcharge (bombardier), Bouclier (tank), Soin (support). Ordre des classes : chasseur, bombardier, tank, support.
- Touche K : fenêtre des compétences de la classe, avec les stats de l’avion (buffs compris) ; on les glisse sur la barre (touches 1 à 0), une barre par classe gardée sur le PC. HUD : barre en bas avec recharge, buff en cours et bouclier.
- En ligne : le serveur vérifie et lance ; buffs recopiés à tous. L'évasion se tire sur la machine du joueur visé (comme le tonneau).
- Retour de Ced : en AZERTY, les touches 1 à 0 arrivent comme & é " ' ( … : on écoute les deux ; la touche ' ouvrait l'outil de débogage d'Unreal, déplacé sur / du pavé numérique (Config/DefaultInput.ini).
- Retours de Ced : un buff dure toute sa recharge (Duree = Recharge dans le tableau ; on pourra le perdre plus tard si un ennemi débuffe). Frénésie = plusieurs salves à une demi-seconde d'écart (tac, tac), chaque salve tire ce que l'arme tire d'habitude.
- Validé par Ced le 22/12 à 18h38 (il demande une release pour tester en ligne avec son frère) ; fusionné dans main, release 0.9.

## Correctifs après le premier test à deux (22/12/2026, branche correctif-test-a-deux)
- Test de Ced avec son frère sur la release 0.9 : connexion difficile (chez Ced, pas de bouton Rejoindre quand son frère hébergeait, alors que l'inverse marchait) ; une fois connectés, ils se perdaient de vue (avions petits, carte immense).
- Page Rejoindre : un bouton Rejoindre pour chaque ami connecté (« en jeu » ou « en ligne »), sans attendre que Steam dise qu'il joue ; la liste se relit toute seule toutes les 5 s.
- Les avions des joueurs ont un point gris foncé plein (Ced préfère au bleu), visible à toute distance (les mobs gardent leur point qui s'efface au loin).
- Release 0.9.1 demandée par Ced le 22/12 à 19h pour retester à deux ; fusionné dans main.

## Étape 23 : niveaux et points (22/12/2026, branche etape-23-niveaux)
- Règles décidées avec Ced (voir CONCEPTION section 5, « Règles des niveaux »). Feu vert le 22/12 vers 19h.
- Nouveaux tableaux : `Data/Niveaux.csv` (XP pour passer chaque niveau, 50 au niveau 1 puis de plus en plus), `Data/Stats.csv` (à 500 points : attaque +100 %, défense 50 %, évasion 30 %, vie +1000), colonne XP dans `Mobs.csv` (Guêpe 8, Rôdeur 15, Frelon 10, Crabe 40, Cuirassé 60).
- Le mob abattu donne son XP à celui qui l'a touché en dernier, pour la classe qu'il pilote ; « Classe niveau N ! » en grand.
- Fenêtre K : niveau, XP, points libres, un « + » par stat, « Rendre les points ». Les points sont gardés par armure.
- Les compétences prennent le rang du niveau de classe : les deuxièmes lignes de `Competences.csv` passent au niveau 10.
- Tout l'équilibrage (courbe d'XP, valeurs des stats, XP des mobs) reste à faire.
- Retours de Ced : on rend ses points seulement au hangar (partout dans l'éditeur, pour tester) ; la fenêtre K s'ouvre aussi au hangar (touche K ou bouton Compétences).
- Ced : inventaire et compétences réunis dans **une seule fenêtre à onglets**, la même en vol et au hangar : Équipement (I), Compétences (K), Niveau et stats. La touche de l'onglet ouvert ferme la fenêtre.
- Ced (19h30) : plus de niveau ni de points de joueur, seulement le niveau de l'avion, 5 points par niveau (500 au niveau 100). `Stats.csv` donne maintenant les valeurs pour chaque classe, selon ses profils : à 500 points, chasseur attaque 120 / défense 30 / évasion 40 / vie 800 ; bombardier 80 / 50 / 25 / 1000 ; tank 100 / 80 / 10 / 2000 ; support 40 / 80 / 10 / 1200. Flux 100 (support 200), pas encore utilisé. Défense plafonnée à 85 % avec les buffs.
- Ced (19h37) : reprendre un point doit coûter. Boutons « + » (gratuit) et « − » (payant, au hangar) sur chaque stat ; le bouton « Rendre les points » disparaît. Prix dans `Data/Reprise.csv`, par palier de points déjà repris avec l'armure : crédits ou n'importe quel objet. Pour tester, des crédits : 50, puis 150 au-delà de 20 points repris, 400 au-delà de 50.
- Ced : un bouton **Restat** à enfoncer pour que les « − » soient cliquables (sinon grisés), pour ne pas payer par erreur.
- Validé par Ced le 22/12 à 19h47 (« ça fonctionne », mise en page plus tard) ; fusionné dans main.

## Étape 24 : jauge de Flux (22/12/2026, branche etape-24-flux)
- Feu vert de Ced le 22/12 à 19h47. Chaque compétence coûte du Flux (nouvelle colonne Flux de `Competences.csv` : buffs communs et Soin 30, Frénésie, Surcharge et Bouclier 40).
- La jauge se recharge seule en vol (`Data/Flux.csv` : 5 par seconde, support 8) ; sa taille est une stat où l'on place des points (FLUX dans `Stats.csv` : 100 au départ, 200 à 500 points, support 300).
- HUD : barre violette « Flux » au-dessus des compétences ; une case voilée de violet s'il manque du Flux. Le coût s'affiche dans l'info-bulle de la compétence.
- Au passage : la barre du HUD prend le rang de la compétence au niveau de l'avion.
- Ced (19h56) : compétences **groupe** réglées dans Excel (brique GROUPE, colonne Groupe « ATTAQUE+DEFENSE+EVASION »), un seul coût en Flux et une seule recharge. Les trois buffs communs sont remplacés dans le jeu par **Renfort** (les trois d'un coup, 60 de Flux, recharge 30 s) ; Attaque, Défense et Évasion restent dans le tableau avec la classe « - » (lancées seulement par un groupe). Les barres déjà gardées perdent les anciens buffs et reçoivent Renfort. Le lancement ne dépend pas de la barre : un objet pourra lancer un groupe (défense + évasion...) plus tard.
- Ced (20h30), après essai : les compétences **s'achètent**. Tout part vierge (colonne Offert prévue mais vide), chaque rang s'achète au hangar, onglet Compétences (bouton Acheter), en crédits (colonne Prix : rang 1 à 300-400, rang 10 à 3000, Renfort 800) et avec l'avion au niveau du rang. Achats gardés par avion. L'onglet montre tout : rang débloqué ou grisé ; on ne glisse sur la barre que ce qu'on a. Attaque, Défense et Évasion redeviennent visibles (elles s'achètent) ; Renfort lance chacune au rang acheté. Le serveur reçoit les rangs avec l'équipement et les vérifie.
- Ced (20h37) : Renfort s'achète à partir du niveau 2 de l'avion.
- Ced (20h39) : le niveau de l'avion s'affiche au hangar, dans l'encadré AVION entre la classe et les crédits.
- Rangs 1, 2, 3… comptés dans l'ordre des lignes, séparés du niveau d'avion requis (colonne Niveau) : changer un niveau requis dans le tableau ne casse plus un achat (Renfort acheté avant le passage au niveau 2 restait « rang 1 » avec un « rang 2 » proposé).
- Ced (20h43) : une **icône commune**, la même partout (inventaire, compétences, barre du HUD), avec un petit texte en bas facultatif : « Niv. N » pour une compétence (Ced dit « niveau » pour le rang : les fenêtres disent « niveau » pour la compétence et « avion niveau N » pour le niveau requis), la quantité pour une pile d'objets. Images de game-icons.net (CC BY 3.0, auteurs Lorc et Delapouite) dans `Data/Icones/`, choisies par la colonne Icone des tableaux ; crédits dans `CREDITS.md` et au menu d'accueil. Sans image : carré de couleur et initiales, comme avant.
- Ced (23h07) : une même image pour toute une famille (turbine pour tous les moteurs), en gardant les **lettres** par-dessus pour les distinguer. Sur une image, les lettres s'écrivent en petit en haut à droite (la touche de la barre est en haut à gauche, le niveau ou la quantité en bas). Nouvelle colonne Lettres dans Competences.csv et les tableaux d'objets : vide = initiales du nom, « - » = aucune lettre, sinon le texte voulu.
- Ced (23h09) : équipement = une image par famille (turbine pour les moteurs, missile-swarm pour les missiles, cannon pour les canons), **une seule lettre en haut : la classe** de l'avion (C, B, S, T ; « - » pour un objet de toutes les classes et les matériaux), et **en bas le niveau** de l'objet (« Niv. 1 », colonne Niveau). Les matériaux gardent la quantité en bas.
- Ced (23h12) : le texte du bas devient **« LV.N »** (level) au lieu de « Niv. N », plus simple pour l'international.
- Validé par Ced le 22/12 à 23h15 (« nickel », il demande une release) ; fusionné dans main, release 0.10.

## Étape 25a : zones dans Excel (22/12/2026, branche etape-25-zones)
- Demande de Ced (23h17) : deux zones vraiment différentes, en nettoyant les zones écrites provisoirement dans le code ; on passe d'une zone à l'autre par les portails, avec une correspondance logique ; plus tard, la ville enverra directement dans certaines zones seulement, et un marchand téléportera, contre paiement, vers les villes débloquées.
- `Data/Zones.csv` : une ligne par zone (Hauteur et Collines en mètres ; Plateaux = nombre de marches, Falaise = part de la marche en falaise ; trois couleurs du sol par hauteur ; soleil : hauteur, direction, couleur, force ; Brume et sa couleur ; Ville = 1 si la ville y envoie). Le sol a trois sections de maillage, une par bande de couleur.
- `Data/Portails.csv` : Zone;Vers;X;Y (mètres depuis le centre ; Vers = numéro de zone ou VILLE). Le portail regarde vers le centre de la zone. En passant un portail, on arrive à 300 m devant le portail du retour (option `?from=`), cap vers le centre.
- Choix provisoires (à régler par Ced dans Excel) : Vallée verte en collines douces, plein jour, brume légère ; Canyon rouge en 5 plateaux à falaises, soleil bas orangé, brume chaude ; portails toujours près du départ.
- Validé par Ced le 22/12 à 23h25 (« surpris en rentrant dans le canyon, sympa ; deux maps vraiment différentes, c'est propre » ; graphismes plus tard) ; fusionné dans main.

## Étape 26a : la ville et le personnage (22/12/2026, branche claude/project-thread-eci4v3)
- Demande de Ced : type MMO, tous les joueurs dans la ville avec un petit personnage simple, pas de saut, tout à plat, boutiques dans des murs autour d'une place bien dégagée. Feu vert le 22/12 à 23h30.
- Place de 80 m, quatre rues de 50 m bordées de murs avec des devantures vides (une couleur d'auvent par côté). Personnage : ZQSD selon la caméra, souris pour regarder.
- « Jouer seul » et « Héberger » arrivent en ville. Portail doré des zones -> ville ; en ville, portail violet -> Vallée, portail bleu -> hangar (le menu actuel, en attendant la 26b, sinon on ne pouvait plus changer d'armure sans relancer le jeu). « Décoller » au hangar part toujours directement en vol.
- `Portails.csv` accepte VILLE dans la colonne Zone et HANGAR dans la colonne Vers.
- En ligne, un portail emmène toujours tout le groupe, ville comprise ; le portail du hangar fait quitter la partie à celui qui le prend.
- Ced (23h39) : « très bien comme début ». À sa demande, Manny Simple d'Unreal remplace le personnage en formes simples ; il doit rester facile à changer (deux chemins dans `Config/DefaultGame.ini`). Fichiers d'Epic gardés sur le PC, hors du dépôt public.

## Étape 27 : accueil et choix du personnage (22/12/2026, branche claude/project-thread-hptxbh, à la suite de la 26a)
- Demande de Ced (23h53) : partir du début, comme si on se connectait avec son personnage. Page d'accueil avec les personnages à gauche, celui qu'on a choisi qui tourne au milieu, Solo / Héberger / Rejoindre à droite, Nouveau / Réinitialiser / Effacer en bas ; le dernier choisi est mémorisé ; on arrive en ville.
- Ced (23h54) : « Nouveau » ouvre une pop-up avec une liste de personnages, Manny et Quinn pour commencer ; choix définitif.
- Les apparences sont dans `Data/Personnages.csv`, à la place des deux chemins de `DefaultGame.ini`. En ligne, chacun voit le personnage choisi par les autres.
- Confirmé par Ced (0h05) : chaque personnage a sa propre progression (avions, niveaux, crédits, objets, compétences). Le premier créé reprend la partie d'avant.
- Le hangar reste accessible par un bouton de l'accueil, en attendant les boutiques en ville (26b).
- Fusionnée dans main avec la 26a le 23/12 à 0h05, à la demande de Ced.

## Étape 26b : boutiques et coffre commun (23/12/2026, branche claude/project-thread-eci4v3)
- Demande de Ced (0h07) : un marchand par type d'objet (canons, missiles, armures, moteurs), un marchand de bric-à-brac pour tout le reste, un marchand de compétences, un coffre commun à tous les personnages (« au milieu de la place, ou dans un petit coin, peu importe »), et du modulaire pour pouvoir en rajouter.
- Ced (0h07) : boutiques encastrées dans les murs avec un commerçant derrière, et un plan invisible devant : on clique dessus, même d'un peu loin.
- `Data/Boutiques.csv` : une ligne par boutique (numéro d'emplacement, nom, genre, types vendus, couleur, personnage du marchand). Les emplacements sans ligne gardent une devanture fermée.
- La visée ne regarde que le cap de la caméra (20 m) : pas besoin de viser juste. La touche E fait comme le clic. Échap ferme d'abord la fenêtre ouverte.
- Rachat, atelier et hangar (armure, points) ont aussi leur emplacement en ville ; le portail bleu vers l'ancien menu reste pour l'instant.
- Le coffre (48 cases) a sa propre sauvegarde. À savoir : un personnage réinitialisé reçoit de nouveau les objets de départ, donc on peut remplir le coffre ainsi ; à revoir quand les objets de départ ne serviront plus aux essais.
- Les cases et les piles du sac sont devenues `FIkkiItemBag`, partagé avec le coffre.
- Validé par Ced le 23/12 à 0h24 (« j'ai testé, c'est excellent ») ; fusionné dans main. Il demande de retirer le bouton Hangar de l'accueil et l'ancienne page qui va avec.

## Nettoyage : l'ancienne page Hangar (23/12/2026)
- Ced (0h24), après avoir testé l'accueil et les boutiques (« c'est excellent ») : le bouton Hangar de l'accueil et sa page n'ont plus lieu d'être. Retirés, avec le vaisseau qui tournait. Tout ce qu'on y faisait se fait en ville : armure et reprise de points au Hangar, achats, atelier et rachat chez les marchands, décollage par le portail.
- Le portail bleu de la ville, qui menait à cette page, s'appelle maintenant « Accueil » : il sert à changer de personnage (`ACCUEIL` dans `Portails.csv`).

## Portails rapprochés (23/12/2026)
- Demande de Ced (0h32) : en ville, le portail de la Vallée verte plus près du centre (trop long de traverser toute la place) : il passe de 80 à 15 m, derrière le coffre. Le Canyon rouge ne garde que le portail vers la Vallée verte ; c'est elle qui ramène en ville. Seul `Data/Portails.csv` change.
- Validé par Ced le 23/12 à 0h36 (« c'est excellent ») ; fusionné dans main.

## Release 0.11 (23/12/2026)
- Demandée par Ced (0h38) pour tester la ville en ligne avec son frère ; faite depuis main (3cb7792), 320 Mo. Contient les étapes 25a, 26a, 26b et 27, le nettoyage de l'accueil et les portails. Le guichet de départ (26c) attend.

## Menu Échap et reprise au même endroit (25/12/2026, branche claude/project-thread-48m5uy)
- Demande de Ced : Échap, en ville ou sur une map, ouvre une page avec « Quitter le jeu » au lieu de quitter ; en revenant dans le jeu, on est là où on l'a quitté, le vaisseau au même endroit.
- Page : Reprendre, Retour à l'accueil, Quitter le jeu. Échap la referme. Le jeu continue derrière, comme pour l'inventaire (l'avion va tout droit).
- Reprise par personnage, en vol comme en ville, avec Solo et Héberger. L'avion repart à plat, dans le même cap. Qui rejoint une partie arrive au départ de la zone, comme avant.
- Avion abattu : il réapparaît toujours au départ de la zone, pas à l'endroit de la reprise.
- Validé par Ced le 25/12 à 17h00 (« super, ça marche impeccable ») ; fusionné dans main.

## Voyage à deux : vote du groupe (25/12/2026, branche claude/project-thread-09y3to, à compiler et à tester)
- Test à deux de Ced avec son frère : dès que l'un change de map, l'invité est renvoyé hors de la partie. Cause probable : l'ancien voyage coupait la connexion, et l'invité devait se reconnecter par Steam pendant que l'hôte chargeait encore. Le voyage garde maintenant la connexion ouverte.
- Demande de Ced : quand un joueur passe un portail, un pop-up demande aux autres s'ils acceptent ; si tout le monde dit oui, le groupe part ensemble.
- Choix provisoires : passer le portail vaut un oui ; fermer le pop-up vaut un non ; 20 s pour répondre. Le portail Accueil reste individuel : si c'est l'hôte qui le prend, la partie s'arrête pour tous.
- Chacun sur sa map : écarté pour l'instant (un serveur Unreal ne fait tourner qu'une map à la fois).

## Étape 28a : les formations (25/12/2026, branche claude/project-thread-aksl63, à tester)
- Demande de Ced : un menu sur la touche F pour voir sa formation, en créer une, inviter des joueurs, ou en chercher une et y entrer, avec ou sans mot de passe. Un chef et jusqu'à 5 autres joueurs.
- Partie du vote du groupe aux portails (claude/project-thread-09y3to), dont elle réutilise le pop-up Oui / Non.
- Choix provisoires : seul le chef invite ; inviter sans formation en crée une sans mot de passe ; un invité n'a pas besoin du mot de passe ; 30 s pour répondre ; si le chef part, le plus ancien membre le remplace.
- Trouvé au passage : un avion à plus de 150 m d'un invité disparaissait de son écran (réglage par défaut d'Unreal). Les avions des joueurs restent maintenant visibles à toute distance.
- Ced testera à deux avec son frère, sans joueur simulé.
- Premier essai de Ced le 25/12 à 17h15 (« pas mal ») : il veut la liste des membres à gauche, une bulle par joueur avec sa vie et son bouclier. Fait. Le bouclier est à la même échelle que la vie. On ne se voit pas soi-même dans la liste : ses infos sont déjà dans le HUD.

## Étapes 28b et 28c : vol en formation et soin ciblé (25/12/2026, branche claude/project-thread-aksl63, à tester)
- Ced (17h18) laisse Claude organiser la suite de ce qui a été dit.
- 28b : G accroche l'avion au chef (à moins de 1 km) ou le décroche. Place en V derrière lui, mêmes mouvements ; la souris tourne la vue (40° sur les côtés, 25° en hauteur) pour viser et tirer. Chacun garde son tonneau. On se décroche tout seul si le chef change, est abattu ou s'éloigne.
- 28c : colonne Cible dans `Competences.csv`. Le Soin vise JOUEUR : touche, puis clic sur une bulle ou sur un joueur entouré en vert ; deuxième appui = soi ; clic dans le vide ou Échap = annuler. Un membre se soigne de partout sur la map, un autre joueur à moins de 2 km. Pendant le choix, l'avion va tout droit.
- Les autres compétences restent sur soi : il suffit de remplir leur case Cible pour changer.

## Retouches de l'étape 28c (25/12/2026, à tester)
- Ced : plus de recharge sur le Soin (Recharge 0 accepté dans le CSV, seul le Flux limite).
- Ced : une touche pour lancer la compétence choisie sur soi, celle à gauche du 1, repérée par sa place pour marcher sur tous les claviers (`IkkiKeyboard`). Le jeu ne l'indique nulle part. Unreal s'en servait pour sa console, déplacée sur F10.
- Ced : son propre nom n'apparaît plus dans la liste pendant le choix. La même touche de compétence une deuxième fois annule.

## Étape 26c : warp shop (25/12/2026, branche claude/project-thread-eci4v3)
- Demande de Ced (18h05) : un « warp shop » en ville, avec simplement la liste des maps existantes ; prévoir dès maintenant que les maps se débloquent au fur et à mesure. Plus tard, ce sont des missions qui les débloqueront.
- Une ligne de plus dans `Data/Boutiques.csv` (genre WARP). Gratuit pour l'instant. Une map verrouillée reste affichée, éteinte.
- `Zones.csv` : colonne Ville = proposée par le warp shop, nouvelle colonne Ouverte = accessible dès le départ. Les deux maps sont ouvertes ; mettre 0 pour voir une map verrouillée.
- Les portails ne regardent pas encore si la map est débloquée.
- À plusieurs, le départ passe par le même chemin que les portails, donc par le vote du groupe quand sa branche sera fusionnée.

## Courir en ville (25/12/2026, branche claude/project-thread-eci4v3)
- Demande de Ced (18h12) : courir en ville avec Shift. Touche maintenue : 12 m/s au lieu de 6,5 (`FIkkiWalkSettings::RunSpeed`). En vol, Shift cible toujours.

## Noms au-dessus des joueurs et des mobs (25/12/2026, branche claude/project-thread-tg567j, à tester)
- Demande de Ced (18h17) : le nom au-dessus des joueurs, en ville et sur les maps, et au-dessus des mobs avec leur niveau, d'une couleur selon l'écart avec le niveau du joueur. Un seul système pour tous.
- Le nom rétrécit un peu avec la distance, reste lisible, puis s'efface. Réglages dans `Data/Etiquettes.csv`, couleurs dans `Data/CouleursNiveau.csv`.
- `Mobs.csv` : nouvelle colonne Niveau, seulement affichée (elle ne change pas la force du mob). Valeurs provisoires.
- Joueurs : deux couleurs seulement (Ced, 18h18), blanc pour sa nation, rouge pour l'autre. Les nations n'existent pas encore : tous les joueurs sont en blanc.
- Choix provisoires : un joueur porte le nom de son personnage au lieu de son nom Steam, partout ; le niveau de l'avion est écrit en vol ; un membre de la formation garde son nom à toute distance.

## Étape 29a : style Hologramme et structure commune des boutiques (25/12/2026, branche claude/project-thread-dive1p, à tester)
- Demande de Ced (18h10) : travailler le côté graphique de l'interface et une vraie structure pour les boutiques, « une impression de beau jeu » ; un peu futuriste, science-fiction, mais arcade : des choses sérieuses et d'autres moins.
- Trois maquettes proposées, Ced choisit la A, « Hologramme » (18h15).
- Tous les menus prennent la charte (`IkkiUiStyle`, `Data/Interface/`). Boutiques : même cadre partout, cartes et détail pour les objets et l'atelier, une phrase par marchand (colonne Phrase de `Boutiques.csv`, facultative).
- En ville : même stand pour toutes, teinté par la couleur du tableau. Boutique ouverte = la vue se tourne vers le marchand, la page est à droite.
- Pas encore fait : le robot du Bric-à-brac.

## Release 0.12 (25/12/2026)
- Demandée par Ced (18h30) après son essai seul : style Hologramme, warp shop et touche « sur soi » lui conviennent ; il finira les autres tests au fil du temps.
- Faite depuis 1393670 (claude/project-thread-dive1p), 321 Mo : warp shop, course, noms, Hologramme, formations, vote du groupe, menu Échap et reprise. Lancée 45 s sans affichage ni Steam, sans plantage. Rien n'a été essayé à deux.

## Étape 29b : interface de vol Hologramme (25/12/2026, branche claude/project-thread-dive1p, à tester)
- Demande de Ced (19h47) : une vraie interface de vol à la place des textes de debug en haut à gauche.
- En bas à gauche l'avion (classe, vie, bouclier, boost), en bas à droite la vitesse, l'altitude, les gaz, les recharges du missile et du tonneau, en haut à gauche le lieu et les crédits. Butin et XP en étiquettes sous le lieu.
- Barre de compétences, formation, course, messages, GAME OVER, noms et aide de la ville passent à la même charte et à la même police. Tout suit maintenant la taille de l'écran.
- La jauge de vie et son panneau clignotent en rouge sous 30 %. L'altitude est comptée depuis le niveau zéro de la carte, pas depuis le sol.

## Étape 29c : cadran de vie et de bouclier (25/12/2026, branche claude/project-thread-dive1p, à tester)
- Essai de Ced (23h47) : il ne comprend que le boost ; vie et bouclier se confondent, il veut des chiffres. Il ne voit pas quand il est touché.
- Son idée : un cercle en haut à gauche, vie en rouge à gauche et bouclier à droite, remplis de bas en haut, le boost en ligne dessous et le Flux en ligne à droite.
- Coup reçu : bords de l'écran rouges (vie) ou bleus (bouclier), points perdus en grand à côté du cadran, et la part perdue reste blanche un instant.
- Ced (23h50) inverse deux barres : le boost au milieu en bas, au-dessus des compétences, pour le voir quand on s'en sert ; le Flux sous le cadran.
- Le lieu et les crédits passent en haut à droite.
- Bug vu par Ced (23h52) : toutes les boîtes du HUD étaient vides, et les noms au-dessus des joueurs et des mobs ne s'affichaient sans doute pas non plus. Le Canvas n'écrit rien sans `UFont`, même avec une police Slate valable : `FIkkiHudPaint::Text` lui en donne un.

## Correctif : collision avec les collines (25/12/2026, à tester)
- Ced (23h47) : l'avion traverse le sol de la Vallée verte.
- Cause : dans l'éditeur, Unreal gardait en cache la collision d'un ancien relief (sommets de 150 m, contre 2000 m affichés). Juste en plaine, 13 fois trop basse dans les collines. Aucun réglage de vol n'était en cause.
- `UIkkiTerrainComponent::GetMeshId` donne une empreinte du maillage : un relief différent a sa propre collision.

## Perte de vie contre le sol (26/12/2026, à tester)
- Demande de Ced (00h15) : perdre un peu de vie quand on heurte le sol, « un cinquième ou un sixième ». Un sixième pour commencer.
- Choix de Claude : la défense ne réduit pas la perte, mais le bouclier l'absorbe. Frôler le sol (moins de 9 degrés environ) ne coûte rien, pour garder le rase-mottes. Glisser sur une pente compte pour un seul choc. Colonnes et murs invisibles : rien.

## Release 0.13 (26/12/2026)
- Demandée par Ced (00h16). Faite depuis 8c59dcc, 321 Mo : la 0.12, plus l'interface de vol et son cadran (29b, 29c), la collision du sol réparée et la perte d'un sixième de la vie contre le sol.
- Lancée 45 s sans affichage ni Steam, sans plantage. Rien n'a été essayé à deux, et elle n'est pas sur itch.io.

## Perte de vie contre tout le décor (26/12/2026, à tester)
- Ced (00h28) : la perte de vie marche sur le sol, il la veut sur tout ce qu'on touche, poteaux compris.
- La règle ne regarde plus le type d'obstacle : tout ce qui arrête l'avion compte. Seule exception, confirmée par Ced : les murs et le plafond invisibles de la zone.

## Release 0.14 (26/12/2026)
- Demandée par Ced (00h32). Faite depuis d974032, 321 Mo : la 0.13, plus la perte de vie contre tout le décor.
- Lancée 45 s sans affichage ni Steam, sans plantage. Rien n'a été essayé à deux, et elle n'est pas sur itch.io.

## Étape 30a : ravitaillement en ville (26/12/2026, branche claude/project-thread-qq9phe, à tester)
- Demande de Ced (00h40) : une fenêtre qui s'ouvre au retour en ville pour racheter vie, bouclier, Flux et armes, vraiment pas cher au début ; plus tard, des pads dans les maps.
- Avant, l'avion était neuf à chaque map et les armes tiraient sans compter : il n'y avait rien à racheter. L'usure est maintenant gardée par personnage, d'une map à l'autre et d'une partie à l'autre.
- Choix de Claude : 2000 balles et 60 missiles ; un bouclier par avion (C 60, B 80, S 100, T 150) ; plein complet à 60 crédits (Flux compris, qui se recharge toujours seul en vol). Pas assez de crédits : on remplit ce qu'ils permettent.
- Abattu : vie et bouclier pleins comme avant, et au moins 25 % de munitions.
- Marchand « Ravitaillement » à la place 13, pour y revenir après avoir fermé la fenêtre.
- Balles et missiles restants affichés en bas à droite en vol.
- Ced (26/12, 00h50) : en vol, la vie remonte d'un point par seconde et le bouclier de cinq (colonne Recharge de `Data/Ravitaillement.csv`).
- Ced (00h50) : le rachat en ville marche bien.

## Release 0.15 (26/12/2026)
- Demandée par Ced (00h59). Faite depuis 4dbcf32, 321 Mo : la 0.14, plus le ravitaillement en ville, les munitions, le bouclier de l'avion et la remontée de la vie et du bouclier.
- Lancée 45 s sans affichage ni Steam, sans plantage. Rien n'a été essayé à deux, et elle n'est pas sur itch.io.

## Armure bloquée dans l'inventaire (26/12/2026, validé par Ced le 27/12)
- Signalé par Ced : avec la touche I, l'armure ne se changeait plus. Ce n'était permis que chez le marchand Hangar, et le refus était muet.
- L'armure se change maintenant partout en ville avec la touche I. En vol, toujours pas. Une ligne en bas de la fenêtre le dit.
- Inchangé : une armure est toujours montée, on la remplace par une autre sans pouvoir la retirer.

## Release 0.16 (27/12/2026)
- Demandée par Ced (01h20). Faite depuis 4db7b54, 321 Mo : la 0.15, plus l'armure qui se change partout en ville.
- Lancée 45 s sans affichage ni Steam, sans plantage. Rien n'a été essayé à deux. Ced l'envoie lui-même sur itch.io.

## Fuite de mémoire en vol (27/12/2026, à tester)
- Signalé par Ced (02h12) : la mémoire vidéo se remplit, puis la RAM, puis le jeu plante. Windows a relevé 79 Go pour la 0.16.
- Cause, depuis la 0.13 : le cadran de vol rechargeait ses images à chaque image affichée, sans jamais libérer les copies.
- `IkkiIconLibrary::LoadDataTexture` garde maintenant chaque image chargée et la rend à chaque demande.
- Mesuré dans l'éditeur (`-game`, zone 0) : avant, 15 Go après une quarantaine de secondes de vol ; après, stable pendant une minute (2,9 Go de RAM, 534 Mo de mémoire vidéo). Stable aussi en ville.

## Release 0.17 (27/12/2026)
- Accord de Ced (02h13). Faite depuis 4ae14f1, 321 Mo : la 0.16, plus la fuite de mémoire corrigée.
- Lancée 45 s sur l'accueil, sans fenêtre ni Steam : pas de plantage, mémoire stable. Le vol a été mesuré dans l'éditeur, pas dans la release. Rien n'a été essayé à deux, et elle n'est pas sur itch.io.

## Avions 3D selon l'armure (27/12/2026, validé par Ced le 27/12)
- Demandé par Ced (11h57) : l'avion affiché est celui de l'armure montée. Chasseur, bombardier, support, tank : `Data/Avions.csv`.
- Les quatre fichiers exportés par Ced étaient le même fichier, pièces réduites à presque rien (première image de l'animation du kit). Les avions sont remontés depuis le kit d'origine ; Ced corrige ses fichiers de son côté.
- Choix de Claude, validé en jeu par Ced : images 220 (chasseur), 85 (bombardier) et 145 (support et tank) de l'animation du kit. Le support et le tank ont le même avion (Ced, 27/12) : le kit n'en contient que trois finis.
- Pour remplacer un avion : mettre le GLB du même nom dans `import/montes/` (dans Blender : nez vers +X, avion centré sur l'origine), fermer Unreal, lancer `Outils/Avions/importer_avions.py`.
- Vérifié en vol, seul : les quatre armures montées l'une après l'autre changent l'avion. Pas essayé à deux ni en release.

## Release 0.18 (27/12/2026)
- Demandée par Ced (12h13). Faite depuis 6314fe9, 328 Mo : la 0.17, plus les avions 3D selon l'armure.
- Lancée 40 s sur l'accueil, sans affichage ni Steam : pas de plantage, mémoire stable. Les modèles sont bien dans le paquet, mais les avions n'ont été vus en vol que dans l'éditeur, pas dans la release. Rien n'a été essayé à deux. Ced l'envoie lui-même sur itch.io.

## Un modèle 3D par armure (27/12/2026, validé par Ced le 27/12)
- Demandé par Ced (12h17) : une structure à répéter dans tout le jeu, où chaque armure va avec son modèle 3D, et un export par avion.
- Chaque armure nomme son avion : nouvelle colonne Avion de `Data/Objets/Blindages.csv`. `Data/Avions.csv` liste les avions (Id;Modele;Longueur). Avant, l'avion dépendait de la classe : deux armures de chasseur auraient forcément eu le même.
- Le support a maintenant son propre fichier (`support`), même allure que le tank : on peut changer l'un sans toucher à l'autre.
- Ajouter une armure : une ligne dans `Blindages.csv`, avec le nom d'un avion dans la colonne Avion.
- Ajouter un avion : son GLB dans `import/montes/` (à la main, ou une ligne dans `Outils/Avions/monter_avions.py`), lancer `Outils/Avions/importer_avions.py`, puis une ligne dans `Data/Avions.csv`. Aucun code à écrire.
- Armure sans avion, nom inconnu ou modèle absent : silhouette en blocs.
- Ced (12h31) : l'armure du tank prend l'avion « Practica » de MatiasMyma (CC BY 4.0) ; le support garde le sien. L'ancien avion du tank reste disponible sous le nom `tank`.
- Ced (12h25) : pas de release sans les crédits. Auteurs des avions cités à l'accueil.

## Release 0.19 (27/12/2026)
- Demandée par Ced (12h37). Faite depuis 759de82, 347 Mo : la 0.18, plus l'avion nommé par chaque armure, l'avion de MatiasMyma pour le tank et les auteurs des avions cités à l'accueil. `CREDITS.md` est dans le paquet.
- Lancée 40 s sur l'accueil, sans affichage ni Steam : pas de plantage, mémoire stable. Les cinq modèles sont dans le paquet, mais l'avion du tank n'a été vu en vol que dans l'éditeur, pas dans la release. Rien n'a été essayé à deux. Ced l'envoie lui-même sur itch.io.

## Icônes des armures (27/12/2026, à tester par Ced)
- Demandé par Ced (12h38) : l'icône de chaque armure est tirée de son vrai avion 3D. Images validées par Ced (12h42).
- `Outils/Avions/icones_avions.py` (Blender) photographie les avions d'`import/montes/` : `Data/Icones/avion_<nom>.png`, en couleurs, fond transparent. Une image dont le nom commence par `avion_` n'est pas teintée par le jeu.
- Nouvel avion : lancer l'outil avec son nom, puis écrire `avion_<nom>` dans la colonne Icone de `Blindages.csv`.
- Noms (Ced, 12h43) : avions et icônes s'appellent classe + niveau : `chasseur_1`, `bombardier_1`, `support_1`, `tank_1` (l'ancien `practica`). Le niveau lu par le jeu reste celui de la ligne de `Blindages.csv` ; il est affiché, mais n'empêche pas encore de monter l'armure.
- Affichage (Ced, 12h45) : pas de chiffre dans le nom à l'écran, et un niveau s'écrit « Lv1 » partout (avant : « LV.1 », « Niv. 1 » ou « niveau 1 » selon l'endroit). Une seule fonction : `IkkiLevelText::Make`.

## Sons du réacteur et du boost (27/12/2026, à tester par Ced)
- Demandé par Ced (12h46) : un son de réacteur permanent, subtil, qui bouge un peu, et un « pchit » en plus au boost. Premiers sons du jeu.
- Sons fabriqués par calcul (`Outils/Sons/fabriquer_sons.py`), aucun auteur à créditer. Ced a gardé deux moments de l'essai A : la première seconde (réacteur) et le souffle de 20 à 21 s (boost).
- Volumes dans `Data/Sons.csv`, en %, relus à chaque lancement du jeu : pas besoin de recompiler.
- On n'entend que son propre avion ; silence en ville, à l'accueil et quand l'avion est abattu.
- Ced (14h31), après essai : réacteur validé ; au boost, pas de « tchouc » au départ. Le souffle commence 0,18 s plus tard et monte en douceur ; le boost tenu est un souffle régulier.

## Étape 31a : boutique et hangar de vaisseaux (27/12/2026, à tester par Ced)
- Demandé par Ced : acheter des avions avec leurs stats, il faut l'argent et le niveau, et choisir au hangar parmi ceux qu'on a. Plan en quatre étapes accepté (14h52).
- Les 4 armures sont devenues 4 vaisseaux : `Blindages.csv` s'appelle `Vaisseaux.csv` (mêmes Id, donc les points placés sont gardés). Prix provisoire : 2 000 crédits chacun, livré avec ses pièces de base.
- Le marchand d'armures vend les vaisseaux. Nouvel onglet Vaisseaux dans la fenêtre de l'avion (touche I) et au Hangar : on choisit lequel piloter, en ville seulement. Chaque vaisseau garde ses pièces.
- Personnages existants : armure montée et armures du sac deviennent des vaisseaux ; un double est remboursé au prix de revente. Une armure restée au coffre commun part au hangar par un double-clic.
- Nouveau personnage : le Chasseur est offert, les autres s'achètent.
- Les vaisseaux ne tombent plus des mobs, ne se fabriquent plus à l'atelier et ne se revendent pas pour l'instant.

## Étape 31b : niveau du pilote et fiches d'avion (27/12/2026, à tester par Ced)
- Demandé par Ced (22h36), d'après ses deux fiches d'exemple : un seul niveau de pilote, 1 point par niveau dans huit stats, et des avions qui font rapporter ces points plus ou moins.
- `Data/Fiches.csv` : une ligne par avion (stats de base, vol, coefficients). `Data/Stats.csv` : ce que donne un point. `Niveaux.csv` : 1 point par niveau. `Flux.csv` disparaît, la recharge est dans la fiche.
- Vie, bouclier et Flux de départ : comme avant. Nouveau au niveau 1 : un peu d'attaque, d'évasion et de défense selon l'avion, poids (accélération et freinage), vitesse, maniabilité, +20 % de soin pour le Support.
- La vitesse de l'avion s'ajoute au bonus du moteur. La cadence agit sur le canon et sur la recharge des missiles. La précision se place déjà, mais n'agira qu'à l'étape combat.
- Canon : le retard d'une image est rattrapé sur la balle suivante, sinon un petit bonus de cadence ne se verrait pas ; il tire donc un peu plus vite qu'avant à certaines vitesses d'affichage.
- Personnages existants : le pilote prend son meilleur niveau de classe et replace tous ses points (gratuit).
- La fiche s'affiche à la boutique et au hangar ; au ravitaillement, le bouclier s'affiche maintenant en %.
- Ced (22h51), après essai : pas de bouton « Piloter », on clique sur le vaisseau, on ferme, et c'est celui-là qu'on garde.

## Étape 31b bis : avions des niveaux 5 et 10 (27/12/2026, à tester par Ced)
- Demandé par Ced (22h57) : les 4 avions purs du niveau 10, puis les 6 hybrides du niveau 5. Prix provisoires : 5 000 et 10 000 crédits.
- Forces et faiblesses données par Ced (22h59) : les fiches du niveau 1 ont été retouchées aussi (Bombardier +10 % d'attaque, Support 14 % de défense, Tank 450 de vie et 160 de bouclier).
- Hybride : colonne Classe à deux lettres (`CS`). Pièces et compétences des deux classes ; une compétence achetée pour le Chasseur sert aussi dans ses hybrides. Barre de raccourcis à part pour chaque hybride. Stats : la moyenne des deux types, moins 5 à 7 %.
- Colonne Teinte de `Vaisseaux.csv` : vert au niveau 5, bleu au niveau 10.
- Ced (23h00) : reprendre un point de stat est gratuit pour l'instant (`Reprise.csv`).
- Ced (23h05) : les formes des 6 hybrides sont acceptées (à affiner plus tard). Chacune est montée avec les pièces du kit Star Sparrow : `chasseur_bombardier_1`, `chasseur_support_1`, `chasseur_tank_1`, `bombardier_support_1`, `bombardier_tank_1`, `support_tank_1`.
- Ced (23h11) : on peut acheter plusieurs fois le même vaisseau et équiper chaque exemplaire différemment. Au hangar ils sont numérotés (« Chasseur n°2 ») ; la boutique montre combien on en a. Les points de stats du pilote restent communs à tous.
- Ced (23h12) : pour essayer les avions, onglet Niveau et stats, deux boutons « Test : +10 niveaux » et « Test : +50000 crédits » (`SIkkiTestButtons`). Absents des releases.
- Ced (23h23) : un nouveau personnage commence avec le sac vide et un avion déjà équipé ; un avion acheté arrive avec les pièces de base de son niveau (`FitStandardParts`). Pièces de base du niveau 10 ajoutées, un peu meilleures (valeurs et prix provisoires) ; les hybrides du niveau 5 reçoivent celles du niveau 1. Il faut le niveau du pilote pour acheter une pièce. Les personnages existants gardent leur sac.

## Étape 29d : grande fenêtre d'inventaire (27/12/2026, à tester par Ced)
- Demandé par Ced (23h21) : revoir l'inventaire, une grande fenêtre avec l'avion, ses stats et ses bonus. Maquette acceptée (23h25 « j'aime beaucoup »), codée avec ce qui existe déjà (23h26).
- Onglet « Mon avion » (I) : l'avion au centre, ses quatre pièces autour, le sac dessous sur toute la largeur avec trois filtres, les stats à droite avec ce qui vient de l'avion, du pilote et des pièces.
- Souris sur une pièce du sac : les totaux deviennent ceux qu'on aurait en la montant, écart en vert ou en rouge, et l'emplacement s'allume.
- Pas encore dans la fenêtre, car pas encore dans le jeu : module, préfixes, suffixes, enchantements. La boutique Vendre garde l'ancienne présentation.
- Grandes images des avions : `Data/Icones/grands`, faites par `icones_avions.py --taille 512`. Sans elles, la petite icône est agrandie.
- Ced (23h42), après essai : fenêtre validée (« j'aime beaucoup »). Les pièces de l'avion ne se changent qu'en ville, comme le vaisseau ; en vol on regarde, on compare et on range le sac. Le serveur garde l'avion et les pièces du départ (`UIkkiLoadoutComponent`).

## Release 0.20 (27/12/2026)
- Demandée par Ced (23h55). Faite depuis 5c4af7f, 297 Mo : la 0.19, plus les icônes des avions, les sons du réacteur et du boost, la boutique et le hangar de vaisseaux, le niveau du pilote, les avions du niveau 10, les six hybrides et la grande fenêtre d'inventaire.
- Corrigé avant de la faire : les grandes images des avions (`Data/Icones/grands`) n'étaient pas embarquées, un sous-dossier de `Data/` demande sa propre ligne dans `ProjectIkki.Build.cs`. Police et personnages de la ville ajoutés aux crédits de l'accueil.
- Fabriquée avec `-nodebuginfo` : plus de fichier .pdb dans le paquet, d'où la taille plus petite.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable. Fichiers du paquet contrôlés (données, images, sons, modèles, crédits). Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- Ce lancement a réécrit les sauvegardes d'inventaire et de progression de la release sur le PC de Ced, sans copie avant. À l'avenir, copier `%LOCALAPPDATA%\ProjectIkki\Saved\SaveGames` avant de lancer une release.

## Étape 29e : fiche au survol des objets (28/12/2026, à tester par Ced)
- Demandé par Ced (0h05) : une jolie fiche au survol, petite écriture, hauteur selon le nombre d'informations, la même pour tout. Nom et niveau sur la même ligne, stats dessous, avions compatibles en bas, toujours par leurs noms (jamais « tous »). Les armes d'abord, les moteurs ensuite.
- Remplace les deux vieilles bulles (objets, compétences) et apparaît aussi sur les cartes des boutiques, de l'atelier, du hangar et sur les ingrédients.
- Armes : seuls les dégâts sont propres à chaque arme. Le reste de la fiche, dans l'ordre donné par Ced (0h09 : tirs, dégâts, probabilité de toucher, cadence, portée, angle de visée), montre les réglages communs d'aujourd'hui, dont 100 % de chances de toucher. Les armes du Tank et les missiles du Bombardier n'existent pas encore.

## Étape 30 : de vraies stats pour chaque arme (28/12/2026, à tester par Ced)
- Demandé par Ced (0h09 à 0h12), d'après son exemple du chasseur de niveau 10. Nouvelles colonnes de `Canons.csv` et `Missiles.csv` : Tirs, Munitions, Toucher, Portee (m), Angle (degrés depuis le centre de l'écran), puis Cadence (tirs/s), ou Recharge (s), Vitesse (km/h) et Braquage (degrés/s). Le jeu s'en sert en vol et la fiche les affiche.
- Niveau 10 = les chiffres de Ced ; niveau 1 = un peu en dessous, choisis par Claude, provisoires. Unités de la vitesse et de la portée supposées : km/h et m.
- Toucher : un tirage par balle, et un à l'arrivée du missile. Chance = arme + précision (avion et points du pilote, qui sert enfin) - évasion de la cible, 10 % au minimum. Les mobs n'ont pas d'évasion.
- Ced (0h12) : le tonneau n'esquive que les missiles. Il ne sert donc plus contre les boules des mobs ; il marche encore contre leurs missiles et les kamikazes.
- Le cercle à l'écran est celui du canon ; il passe à l'orange dès que la cible verrouillée est dans l'angle d'acquisition du missile, même hors du cercle.
- Pas encore fait : armes propres au Tank, missiles propres au Bombardier.

## Étape 31 : de vraies stats pour chaque moteur (28/12/2026, à tester par Ced)
- Armes et fiche au survol (étapes 29e et 30) essayées par Ced : « j'aime beaucoup » (0h24).
- Demandé par Ced (0h24) : quatre vitesses (basse, normale, haute avec Z, boost), une maniabilité à chacune, la durée du boost ; dans Excel et sur la fiche. `Moteurs.csv` : Valeur = vitesse normale en km/h, puis VitBasse, VitHaute, VitBoost, ManBasse, ManNormale, ManHaute, ManBoost (degrés par seconde), DureeBoost et RechargeBoost (s).
- On tourne le mieux à vitesse normale. La maniabilité suit la vitesse réelle, donc elle change en douceur en accélérant ou en freinant.
- Vitesses : celles du jeu d'avant, pour ne pas changer le vol d'un coup. L'exemple de Ced (250 / 400 / 600 / 900) est environ deux fois plus rapide. Maniabilité et boost du niveau 10 Chasseur et Support : ceux de son exemple (100 = 70 degrés par seconde). Niveau 1, Bombardier et Tank : provisoires, choisis par Claude.
- La fiche de l'avion multiplie maintenant aussi la vitesse de boost.
- Ced (28/12, 9h55), après essai : « c'est pas mal », mais la fiche du moteur devient un tableau : bas, normal, haut, boost à gauche ; vitesse et angle en deux colonnes ; durée et recharge du boost, puis le prix, en bas.

## Étape 32 : nouvelle boutique de vaisseaux (28/12/2026, à tester par Ced)
- Demandé par Ced (10h14) : fenêtre trop petite. Les vaisseaux sur une colonne à gauche, avec un filtre par type où les hybrides sortent pour chacune de leurs classes ; à droite, des stats plus parlantes et plus de place.
- Grande fenêtre au milieu de l'écran : filtre et liste, vaisseau en grand avec le prix et Acheter, puis ses stats en trois groupes (Combat, Survie, Vol et Flux).
- Chaque stat a une barre, qui va jusqu'au meilleur vaisseau du jeu, et l'écart avec l'avion piloté en vert ou en rouge. Pour le poids, moins est mieux.
- Les « x1,3 » deviennent ce que rapportent vraiment 10 points du pilote dans ce vaisseau.
- Ced (10h23), après essai : « j'aime bien cette présentation ». Reprise pour le hangar, qui est la même fenêtre en ville et dans l'inventaire (`SIkkiShipBrowser`, commun aux deux). Un clic pilote toujours le vaisseau en ville ; pour comparer sans changer, il suffit de passer la souris dessus.

## Étape 33 : table des armes du Tank et du Bombardier (28/12/2026, à tester par Ced)
- Ced (10h30) : le Bombardier garde le canon du Chasseur et du Support. Le Tank a ses canons, avec plus de portée et un peu plus de dégâts. Le Bombardier et le Tank ont leurs propres missiles, non guidés : ils filent tout droit, explosent près de ce qu'ils rencontrent (un rayon) et s'esquivent au tonneau comme les autres.
- Ced (10h31) : pour l'instant, seulement la table ; le comportement en vol se fera dans un autre fil.
- Fait : lignes `T` et `B` dans `Canons.csv` et `Missiles.csv`, nouvelle colonne Explosion (rayon en m), Braquage 0 = tout droit. Chiffres choisis par Claude, provisoires. Les Tanks et Bombardiers déjà achetés reçoivent l'arme de base de leur classe, l'ancienne va dans le sac.
- Règles de vol données par Ced (10h33), pour l'autre fil : un missile guidé doit être verrouillé, et un tonneau le perd pour de bon, il ne touchera jamais un autre avion. Un missile qui va tout droit n'a pas besoin de verrouillage ; le tonneau l'esquive, mais il continue et explose s'il rencontre une autre cible derrière.
- Pas encore fait : l'explosion à proximité. D'ici là, ces missiles partent droit devant et ne touchent que la cible verrouillée, à moins de 5 m. À décider : dégâts à tous ceux du rayon ou à un seul, et si la probabilité de toucher (100 % dans la table) compte. Pas de recette d'atelier pour ces armes.

## Étape 34 : toutes les boutiques d'objets comme celle des vaisseaux (28/12/2026, à tester par Ced)
- Demandé par Ced (10h40) : canons, missiles, moteurs et les autres prennent la présentation de la boutique de vaisseaux et du hangar : filtre par type d'avion en haut, liste sur une colonne, objet au milieu, stats à droite.
- Fait pour Canons, Missiles, Moteurs, Bric-à-brac et l'Atelier, avec une seule présentation commune (`SIkkiItemBrowser`). Les stats sont comparées à la pièce montée ; une pièce d'une autre classe est éteinte et ne se compare pas. Les matériaux sortent avec tous les filtres.
- Le moteur garde ses quatre lignes Bas, Normal, Haut, Boost, en barres : d'abord les vitesses, puis les angles, puis la réserve de boost.
- Pas touchés, sur demande de Ced (10h40) : rachat d'objets (peut-être plus tard) et ravitaillement.
- Plus tard (Ced, 10h41) : la boutique de compétences, rangée de la même façon par type d'avion, avec celles pour tous (attaque, défense, évasion) dans chaque filtre. D'abord, il faut écrire les compétences.

## Étape 34b : un vaisseau ne s'achète qu'une fois (28/12/2026, à tester par Ced)
- Ced (11h00) : on ne voyait pas bien si un avion était déjà acheté ; un seul exemplaire de chaque, marqué « Possédé » à la place du prix dans la boutique, sans bouton Acheter. Remplace l'achat en plusieurs exemplaires du 27/12.
- Les doubles déjà achetés restent au hangar, avec leurs pièces.
- Ced (11h06) : l'avion possédé reste dans la liste, sa ligne bien grisée et « Possédé » en vert pour que ça saute aux yeux.


## Étape 35 : boutique des compétences (28/12/2026, à tester par Ced)
- Demandé par Ced (10h59) : même présentation que les autres boutiques. Chaque compétence a cinq niveaux, aux niveaux 1, 10, 20, 30 et 40 du pilote ; la boutique ne montre que le prochain à acheter, jamais les anciens.
- `Competences.csv` contient les 26 compétences de la liste, cinq lignes chacune. Certaines gagnent en nombre : les bombardements passent de 3 à 8 projectiles, les mines de 2 à 6. Chiffres et prix choisis par Claude, provisoires.
- Les 18 compétences pas encore codées en vol sont marquées « Bientôt » (colonne Bientot) : on les voit avec leurs chiffres, on ne peut pas les acheter.
- Un achat vaut pour tous les avions du pilote, plus par classe : la boutique ne demande pas pour quel avion on achète. Les anciens achats sont gardés, au meilleur niveau.
- Ced (11h03) : défense du vaisseau, du pilote, des compétences et plus tard des enchantements s'additionnent, 80 au maximum. Plafond dans `Stats.csv` (colonne Maximum), le même pour l'évasion (avant : 85 et 90, dans le code).
- Pour rester dans cette norme, Défense et Évasion donnent 10 à 20 % au lieu de 20 à 30, et leurs versions d'équipe 5 à 10 %. Le Tank le plus solide d'aujourd'hui arrive juste à 80 : 20 du vaisseau, 30 des 100 points du pilote, 20 de Défense, 10 de Défense d'équipe.
- Pas modifiées en vol : Attaque ne donne pas encore de précision, Surcharge reste un bonus de dégâts pendant 40 s.

## Release 0.21 (28/12/2026)
- Demandée par Ced (11h13). Faite depuis 1b326de, 297 Mo : la 0.20, plus la fiche au survol, les stats de chaque arme et de chaque moteur, les armes du Tank et du Bombardier, les boutiques, l'atelier et le hangar refaits, un seul exemplaire par avion et la boutique des compétences.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés. Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- Connu : les missiles du Tank et du Bombardier partent tout droit sans exploser à proximité (étape 33) ; 18 compétences sur 26 sont marquées « Bientôt ».

## Étape 36 : saut arrière et volte-face (28/12/2026, à tester par Ced)
- Demandé par Ced (11h15) pour commencer le gameplay des compétences. Pour le Chasseur, le Bombardier et leurs hybrides ; en vente à la boutique des compétences.
- Volte-face : demi-tour, le nez pointe exactement à l'opposé et le curseur revient au centre.
- Saut arrière : l'avion recule de 180 m en 1 s sans changer de cap, puis repart à sa vitesse. Distance = colonne Puissance de `Competences.csv`, durée = colonne Duree. La souris dirige toujours, et un choc arrête le recul (il coûte de la vie, comme les autres chocs).
- Choix de Claude, provisoires : 180 m à tous les niveaux ; les niveaux ne raccourcissent que la recharge (20 à 12 s). Flux 25.
- La manœuvre part tout de suite chez le pilote, sans attendre le serveur. Elle décroche du chef de formation ; si c'est le chef qui fait une volte-face, les autres rejoignent leur nouvelle place en douceur.
- Ced (14h04), après essai : « j'aime beaucoup », caméra très bien. Reculer un peu plus : 180 m au lieu de 150. On ne doit pas voir l'avion tourner d'un côté pendant la volte-face : elle se fait maintenant en une image (avant 0,15 s), la caméra le contourne comme avant ; les autres joueurs la voient aussi d'un coup. Autre idée de Ced, gardée si ça ne plaît pas : une sorte de flip.
- Rien n'a été essayé à deux.

## Inclinaison de l'avion (28/12/2026, à tester par Ced)
- Demandé par Ced (11h16) : en strafe, l'avion reste penché du côté du strafe même si la souris tire de l'autre côté ; il penche plus, près de 90° sans les atteindre, et plus tôt. Visuel seulement, le pilotage ne change pas.
- Chiffres choisis par Claude : 70° en strafe (avant 35), 80° au plus en virage (avant 60), deux fois plus rapide, et penché fort dès un petit mouvement de souris (`BankCurve`).
- Ced (14h08), après essai : l'inclinaison gauche-droite et le comportement en strafe sont bons, mais ça bouge un peu trop vite ; en haut-bas l'avion paraît figé ; le cercle de la souris peut être plus grand.
- Réglé, chiffres de Claude, à tester : l'avion se penche un quart moins vite, en virage comme en strafe (la vitesse de glissade ne change pas : Ced précise que c'est l'effet visuel, 14h09) ; le nez du modèle se lève ou plonge jusqu'à 20° (`MaxVisualPitch`, visuel seulement, vu aussi par les autres joueurs) ; cercle à 80 % de la hauteur de l'écran au lieu de 66. Le curseur garde la même vitesse à l'écran, il faut donc aller un peu plus loin pour virer à fond.
- Ced (14h13), après essai : « j'aime beaucoup », ralentir encore un tout petit peu la vitesse du « barrel ». Compris comme le tonneau : un tour en 0,6 s au lieu de 0,5, écart sur le côté inchangé (5,4 m, donc 14,2 m/s au lieu de 17). L'esquive dure donc 0,1 s de plus. À tester.
- Ced (29/12, 00h39) : le tonneau à 0,6 s est bien, mais « barrel » voulait dire la vitesse à laquelle l'avion se penche avec Q ou D. Elle est réduite d'un tiers (`StrafeBankInterpSpeed`, propre au strafe ; le virage à la souris ne change pas). Il propose aussi 15° d'inclinaison : compris comme le nez en haut-bas, 15° au lieu de 20. À tester.
- Ced (29/12, 00h47), après essai : vitesse du strafe et nez à 15° « impeccables ». Tonneau encore un peu rapide : 0,7 s au lieu de 0,6, même écart sur le côté (12,15 m/s). L'esquive dure 0,1 s de plus. À tester.
- Ced (29/12, 01h19), après essai : tonneau encore « un chouïa » plus lent : 0,8 s au lieu de 0,7, même écart sur le côté (10,65 m/s). À tester.
- Ced (29/12, 13h36) : en virage à la souris, l'avion paraît encore très plat ; une petite inclinaison de plus, 5 à 10° au plus, surtout sur la fin. Précision (13h37) : une fois bien penché, il lève un peu le nez, à droite comme à gauche. Penché à 80°, lever le nez le fait pointer vers l'intérieur du virage : c'est ce que fait le modèle. Fait : 10° au plus (`MaxVisualYaw`), surtout en fin de mouvement (`VisualYawCurve`), visuel seulement, vu aussi par les autres joueurs. Validé par Ced (13h39) : « c'est top ».
- Ced (29/12, 13h40) : quand on commence à tirer la souris, l'avion ne se penche pas assez vite, on dirait qu'il strafe. Fait : en virage à la souris seulement, il penche plus fort dès un petit mouvement (`TurnBankCurve` 0,45 au lieu de 0,6) et un tiers plus vite (`TurnBankInterpSpeed` 8 au lieu de 6). Strafe, nez et angles inchangés. Validé par Ced (13h43) : « juste excellent ».

## Étape 37 : préfixes, suffixes et enchantements (28/12/2026, à tester par Ced)
- Demandé par Ced (14h05) : coder d'abord les tables et la mécanique, équilibrer quand les compétences et le reste seront là. Tout se règle dans Excel : `Affixes.csv`, `ChancesAffixes.csv`, `Enchantements.csv`, `NiveauxEnchantement.csv`.
- Chaque pièce, vaisseau compris, garde ses propres bonus. Un préfixe et un suffixe se tirent au butin et à l'atelier ; on enchante à la nouvelle boutique Enchanteur, en choisissant la stat. Tout s'additionne, défense et évasion plafonnées comme avant.
- Déjà décidé par Ced (27/12) : on choisit la stat, un raté ne fait rien perdre à la pièce (colonne Perte à 0).
- Choix de Claude, provisoires : +5 au maximum, réussite 100/100/80/65/50 %, matériaux et crédits dépensés même si c'est raté ; 30 % de chances d'un préfixe et autant d'un suffixe au butin, 60 % à l'atelier, jamais sur un objet acheté ; une boutique à part plutôt que dans l'Atelier ; l'attaque, la cadence, la précision et l'angle d'une arme ne servent qu'à cette arme.
- Les anciennes sauvegardes se relisent : leurs objets n'ont simplement aucun bonus.
- Rien n'a été vu à l'écran ni essayé à deux.

## Étape 37b : cartes de préfixe et de suffixe (29/12/2026, à tester par Ced)
- Ced (00h49), en testant l'étape 37 : enchantement et préfixe/suffixe sont deux choses différentes. L'enchantement monte une stat avec des matériaux (+5), comme aujourd'hui. Le préfixe et le suffixe viennent chacun d'une carte trouvée en butin, et on ne sait pas ce qu'elle va donner.
- Les pièces trouvées ou fabriquées n'en ont donc plus toutes seules (`ChancesAffixes.csv` à 0 ; remonter les chiffres suffit pour y revenir). Celles déjà obtenues gardent les leurs.
- Choix de Claude, provisoires : les cartes s'utilisent chez l'Enchanteur ; chances en butin de 3 à 25 % selon l'ennemi (`Butin.csv`) ; pas en vente. Bouton d'essai « +20 cartes », jamais dans les releases.
- Ced (00h51) : écrire plein de préfixes et suffixes, faibles, moyens et forts pour chaque stat, puis des hybrides ; même principe pour les deux. Première série : 48 préfixes et 48 suffixes (45 depuis 01h00), 13 familles en trois forces et 9 hybrides à deux stats. Noms, chiffres et fréquences (10 / 5 / 2, hybrides 3) de Claude, à revoir dans `Affixes.csv`.
- Ced (00h52) : une nouvelle carte efface l'ancien préfixe ou suffixe, après une boîte de confirmation (`SIkkiConfirm`). Des cartes d'effacement, peut-être plus tard.
- Ced (00h57) : la cadence s'appelle « réact » et s'écrit en bonus ; +50 divise par 2 le temps entre deux tirs (avant, il fallait +100). Canon et missiles. Maximum 80, soit cinq fois plus de tirs : choix de Claude, colonne Maximum de `Stats.csv`. Le mot CADENCE reste dans les tableaux.
- Ced (00h58), qui change l'écriture : la réact s'affiche avec un moins, en vert, et avec le pourcent (« -50 % »), parce qu'elle réduit le temps. Le calcul ne change pas. Dans les tableaux Excel les chiffres restent positifs ; la colonne Signe de `Stats.csv` décide de l'affichage. Le pourcent s'écrit maintenant aussi dans les colonnes étroites des fiches.
- Ced (01h00) : un préfixe ou un suffixe ne sort que sur le type d'objet qui lui correspond, l'attaque sur une arme par exemple, jamais sur l'armure ou le moteur. Colonne Types d'`Affixes.csv`, resserrée : attaque, réact et angle sur les armes ; précision sur les armes et l'électronique ; vie, défense et bouclier sur le vaisseau ; Flux sur l'électronique et le vaisseau ; évasion partout sauf sur les armes ; vitesse et maniabilité sur le moteur ; portée sur l'électronique. Répartition de Claude, sauf l'attaque. L'attaque d'avion (6 lignes) disparaît ; téméraire et du Corsaire deviennent réact + angle. Reste 45 préfixes et 45 suffixes ; un objet d'essai dont le bonus n'a plus le droit d'y être le perd.
- Ced (01h02) : la réact arrivera à peu près à 50 au maximum. Plafond mis à 50 dans `Stats.csv` (80 avant) ; tout sera équilibré à la fin.
- Ced (01h09), après essai : « pas mal du tout ». Dans les fiches, le bonus s'écrit à côté de la stat qu'il améliore (« Temps de recharge 2 s -5,5 % », « Dégâts par munition 150 +2 % »), préfixe, suffixe et enchantements additionnés, sans lignes en plus ni provenance. Pareil chez l'Enchanteur. Une stat que la pièce n'a pas (évasion sur un moteur) garde sa ligne. La fiche du canon montre maintenant le temps entre deux tirs (125 ms) au lieu de la cadence (8 par seconde), pour que la réact en moins se lise dans le bon sens : choix de Claude.
- Ced (01h08) : 4 s de recharge pour les missiles, c'est trop long : 2 s. L'explosif du bombardier, plus lent, passe de 5,5 à 3 s (choix de Claude). Les missiles tirent donc deux fois plus souvent ; dégâts et munitions à revoir à l'équilibrage.

## Étape 38 : les missiles du Tank et du Bombardier explosent à proximité (29/12/2026, à tester par Ced)
- Demandé par Ced (01h24) : si un ennemi est assez près, le missile explose, sauf si la cible fait un tonneau. Dans une salve (8 missiles tout droit, par exemple), chaque missile explose de son côté. Dégâts de zone.
- Le missile explose au plus près de l'ennemi, pas dès le bord du rayon, et aussi contre le sol ou le décor. Une cible en tonneau à moins de 30 m l'esquive pour de bon ; il continue et peut exploser sur une autre (règle de Ced du 28/12).
- Rayon : colonne Explosion de `Missiles.csv`, 15 m comme écrit à l'étape 33.
- Choix de Claude, provisoires : 70 % des dégâts au bord du rayon ; l'explosion part toujours, mais l'évasion d'un joueur peut lui éviter les dégâts (un tirage par cible) ; ni le tireur ni sa formation ne sont touchés ; boule de feu orange, sans son.
- Comme avant, les missiles du clic droit ne sont pas encore en ligne : ceux d'un joueur qui a rejoint une partie ne blessent pas les mobs.

## Étape 38b : les deux bombardements du Bombardier (29/12/2026, à tester par Ced)
- Demandé par Ced (01h26). Aérien : la salve part tout droit devant l'avion, sans autre direction possible. Au sol : elle part toujours vers le sol, même avion à l'envers, en chute « arcade » avec un angle qui ne change jamais. Chaque projectile explose de son côté, comme à l'étape 38.
- Ced (01h27) : les deux compétences ajoutent des dégâts et des munitions à celles de l'arme. Une arme à 2 munitions avec un bombardement à +3 en tire 5.
- En vente à la boutique des compétences : +3 munitions au premier rang, +8 au dernier (colonne Nombre de `Competences.csv`), comme l'étape 35. Avec les missiles du Bombardier (2 munitions par tir), la salve va donc de 5 à 10.
- Dégâts en plus en pourcent, additionnés à l'attaque : +20 % au premier rang, +60 % au dernier (choix de Claude ; avant, la colonne Puissance était un nombre de dégâts). La salve ne coûte que du Flux, pas de missiles de la réserve.
- Choix de Claude, provisoires (`FIkkiBombingSettings`) : chute à 60° sous l'horizon dans le cap de l'avion ; projectiles côte à côte, 10 m d'écart en l'air et 15 m au sol ; rayon du missile monté en l'air (15 m), 25 m au sol. La salve part dès l'appui sur la touche, sans « armer » la compétence (idée du 20/12, CONCEPTION.md section 4).
- En ligne, les salves blessent les mobs même lancées par un joueur qui a rejoint la partie, et tout le monde les voit. Rien n'a été essayé à deux.
- Ced (01h29) : toutes les armes de Bombardier passent en 2 x 2 (« bam, bam ») : deux tirs de deux missiles à chaque appui. Fait pour ses deux missiles dans `Missiles.csv` ; son canon est celui du Chasseur et du Support, pas touché. Les dégâts par munition n'ont pas changé : un appui peut donc faire quatre fois plus de dégâts et dépense 4 missiles, à revoir à l'équilibrage. Les bombardements restent une seule salve.

## Étape 38c : bombardements à activer et désactiver (29/12/2026, à tester par Ced)
- Ced (01h37 à 01h39), après essai de 38b : « pas mal du tout », mais il le voit autrement. Remplace le lancement direct de 38b.
- Une touche active le bombardement, la même touche le désactive ; tant qu'il est actif, il consomme du Flux. Actif : le clic droit tire en bombardement, sans viser. Pas actif : les missiles du Bombardier sont des missiles normaux, il faut verrouiller et ils suivent la cible. C'est nécessaire pour le Chasseur-Bombardier, qui utilise les deux.
- La salve part des deux points de départ des missiles de l'avion et s'ouvre en petit cône, en l'air comme vers le sol (avant : une ligne trop large).
- Elle garde le rythme de l'arme : une arme en 2 x 2 avec un bombardement à +2 tire 4 puis 4.
- Les missiles du Bombardier sont donc guidés dans `Missiles.csv` (virage 30 et 35, précision 75 et 80 %, comme ceux du Chasseur) ; leur colonne Explosion ne sert plus qu'en bombardement. Les roquettes du Tank ne changent pas : tout droit, explosion à proximité.
- Choix de Claude, provisoires : +2 à +6 munitions par tir selon le niveau (donc 8 et 8 au dernier) ; 12 de Flux par seconde et plus de recharge ; un seul bombardement actif à la fois ; seules les munitions de l'arme sortent de la réserve.
- Ced (01h40), pour plus tard : des missiles en 4 x 1, qui avec +2 feront 4 x 3 (« bam, bam, bam, bam »), pour un long bombardement. Rien à coder : il suffira d'une ligne dans `Missiles.csv` (Tirs 4, Munitions 1).
- Ced (01h41) : comme un fusil à pompe ; le Bombardier est fait pour se battre au contact, de loin il arrose seulement une petite zone. Pas de baisse des dégâts avec la distance : c'est le cône qui fait le travail.
- Ced (01h42) : les missiles ont une portée, et au bout la salve couvre une petite zone, sans être dispersée. Le cône est donc réglé par la zone au bout de la portée : 40 m de rayon (`SpreadAtRange`, choix de Claude). La portée est celle du missile monté (1000 m au niveau 1, 1200 au niveau 10), au sol comme en l'air ; au bout, le projectile explose. Vaut aussi pour les roquettes du Tank.
- Ced (01h45), après essai : la recharge des missiles paraît durer 20 s, il en veut 2 (peut-être 4 plus tard, avec des réductions) ; en l'air, les munitions sont beaucoup trop lentes et on ne comprend pas ce qui se passe.
- Cause : une erreur de Claude dans `Missiles.csv`. Un point-virgule dans la description des missiles du Bombardier décalait toutes leurs colonnes : 25 s de recharge, 3 km/h, 75 m de portée. Corrigé, et recharge à 2 s (3 avant). Ne jamais écrire de point-virgule dans un texte des tableaux.
- Missiles explosifs deux fois plus gros, avec une traînée orange, pour mieux les voir (choix de Claude).
- Ced (01h50), après essai de la correction : « super cool, pas mal du tout ». Mais le bombardement au sol part trop sous l'avion, on le voit peu : il doit partir plus devant. L'angle passe de 60° à 20° sous l'horizon (choix de Claude, calculé pour que la salve reste dans l'image en vol normal). En contrepartie, avec 1000 m de portée, il touche le sol jusqu'à 340 m de hauteur environ (870 m avant) ; plus haut, il explose en l'air.
- Ced (01h51), missiles du Tank : 1 x 6. Il faut verrouiller une cible, dans un angle d'environ 45° devant l'avion ; les missiles partent alors tout droit vers l'endroit où elle est. Si elle vient vers le Tank elle les prend, si elle part sur le côté elle les évite. Ils explosent près de ce qu'ils rencontrent, comme ceux du bombardement.
- Fait : 6 roquettes d'un coup, côte à côte (lecture de Claude de « 1 x 6 », comme les 8 missiles d'un coup décrits à 01h24) ; angle 45 dans la colonne Angle, donc 45° de chaque côté. Sans cible dans l'angle et à portée, rien ne part, ni munition ni recharge perdue, et le HUD écrit « sans cible ». Dégâts inchangés par roquette (175 et 220), donc six fois plus par tir : à équilibrer plus tard.

## Étape 39 : précision du canon selon la distance, radar à deux portées (29/12/2026, à tester par Ced)
- Demandé par Ced (01h52) : le canon tire jusqu'à la portée du radar, mais au-delà de sa propre portée il perd en précision avec la distance et manque ses tirs. Avant, il ne touchait jamais au-delà de sa portée.
- Ced (01h52) : un joueur qui met beaucoup de précision sur son canon doit toucher plus loin que la portée du canon. Ced (01h53) : pour tous les canons, Tank compris, et le radar a une portée pour le canon et une pour les missiles.
- Jusqu'à la portée du canon, rien ne change. Plus loin, la précision perd 60 points par portée de canon en plus (`RangeLoss`, choix de Claude). Canon standard de niveau 1 (85 %, 350 m) : 59 % à 500 m, 25 % à 700 m, plus rien vers 850 m. Avec 30 % de précision en plus : 89 %, 55 %, et plus rien vers 1020 m. La précision au-dessus de 100 % sert donc à toucher de loin.
- Le minimum de 10 % par balle reste contre l'évasion, mais pas contre la distance.
- Toutes les pièces électroniques servent maintenant de radar : colonnes PorteeCanon et PorteeMissile d'`Electronique.csv` (m). On verrouille jusqu'à la plus grande des deux, donc aussi loin qu'avant ou un peu plus ; un missile vise jusqu'à la plus petite de sa portée et de celle du radar. Le bonus de portée allonge les deux. Portées canon choisies par Claude : 1200 m Chasseur, 1100 Tank, 900 Bombardier et Support, 100 m de plus au niveau 10 ; sans pièce, 800 m.
- La Valeur des pièces électroniques ne sert plus au radar du Chasseur ; viseur, relais de soins et bouclier actif n'ont toujours pas leur effet propre.
- Cercle de visée : rouge à portée du canon, orange à portée des missiles, et maintenant jaune quand seul le canon peut toucher, de loin (choix de Claude).
- Les tirs des mobs ne changent pas. Rien n'a été essayé à deux.
- Ced (01h57) : 60 missiles, ça part trop vite, il en veut environ 1000. La réserve de tous les avions passe à 1000 (`Ravitaillement.csv`). Le prix ne change pas : 15 crédits pour refaire le plein complet.
- Ced (02h01), après essai du Tank : malentendu, « 1 x 6 » voulait dire 6 fois un missile, à la suite (tac, tac, tac), depuis le centre de l'avion comme un canon. Cible verrouillée dans l'angle : chacun part droit vers elle ; sinon, droit devant par rapport à l'avion. On peut donc toujours tirer.
- Fait : 6 x 1 dans `Missiles.csv`, « sans cible » retiré. Un missile toutes les 0,29 s environ avec 2 s de recharge : l'écart entre les tirs se raccourcit pour que la série finisse avant la recharge (0,5 s au plus, comme le Bombardier). Chaque missile vise la cible au moment où il part.

## Release 0.22 (29/12/2026)
- Demandée par Ced (02h07). Faite depuis 2ff30fb, 297 Mo : la 0.21, plus le saut arrière et la volte-face, l'inclinaison de l'avion et le tonneau à 0,8 s, les enchantements et les cartes de préfixe et de suffixe, les missiles explosifs du Tank et du Bombardier, les deux bombardements, la réserve de 1000 missiles, la précision du canon selon la distance et le radar à deux portées.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés, crédits compris. Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- Connu : les missiles du clic droit d'un joueur qui a rejoint une partie ne blessent pas les mobs (les bombardements, si).

## Missiles du clic droit en ligne (29/12/2026, à tester par Ced à deux)
- Demandé par Ced (02h15), à partir de la release 0.22. Les missiles du clic droit n'existaient que sur l'écran du tireur : ceux d'un joueur qui a rejoint la partie ne blessaient pas les mobs, et personne ne voyait ceux des autres.
- Chaque missile vole maintenant sur toutes les machines, pour tous les avions, les six roquettes du Tank comprises. Le tireur voit le sien tout de suite.
- Contre un mob, c'est le serveur qui décide. La chance de toucher est tirée une seule fois, par le tireur, et partagée : son écran montre presque toujours le même résultat.
- Contre l'avion d'un joueur, c'est l'écran de celui qui est visé qui décide, comme pour les tirs des mobs : un tonneau fait à temps chez lui esquive. Avant, l'hôte ne voyait pas les tonneaux des autres : ses missiles les touchaient quand même. Vaut aussi pour les bombardements.

## Release 0.23 (29/12/2026)
- Accord de Ced (02h21). Faite depuis 248c3d5, 297 Mo : la 0.22, plus les missiles du clic droit en ligne.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés, crédits compris. Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- À deux, il faut la 0.23 des deux côtés.

## Étape 40 : mode tourelle du Tank, en l'air (29/12/2026, à tester par Ced)
- Demandé par Ced (02h29) : une touche active le mode, la même l'arrête, comme les bombardements. L'avion se fige en l'air. Le canon tourne à 360°, avec un angle maximum en haut et en bas. Une cible assez près du curseur est accrochée toute seule et le canon la suit, à une vitesse maximale : si elle passe trop près, il met une petite seconde à se retourner. Forcer à la souris décroche. Le même mode au sol viendra quand l'avion se posera.
- Ced (02h30) : si la caméra est tournée avec R au moment d'activer, la caméra ne bouge pas, c'est le canon qui vient s'aligner sur elle.
- C'est la compétence « Tourelle d'attaque » de la liste, renommée « Mode tourelle » et mise en vente ; les avions hybrides avec Tank peuvent l'acheter aussi. La tourelle de défense reste « bientôt ».
- Choix de Claude, provisoires (`FIkkiTurretSettings`, `Competences.csv`) : canon à 150° par seconde (demi-tour en 1,2 s), de 65° vers le bas à 85° vers le haut ; accrochage à moins de 8° du viseur et à portée canon du radar ; 10° à forcer pour décrocher, puis 1 s avant que la même cible soit reprise ; jamais un membre de sa formation. 12 de Flux par seconde, sans recharge ; +20 % de dégâts au canon au premier rang, +60 % au dernier (avant : une arme à part). L'avion se remet à plat et repart dans le sens de son nez.
- On tire toujours soi-même (clic gauche). Le canon ne touche que s'il a fini de tourner : une croix orange montre où il pointe en attendant. Les missiles partent aussi dans l'axe de la tourelle. Boost, tonneau, volte-face, saut arrière et vol en formation sont coupés pendant le mode.
- La tourelle affichée est faite de formes simples, sans modèle 3D.
- Ced (02h44), après essai : « vraiment pas mal du tout ». Mais il ne comprend pas la sphère qui apparaît au-dessus de l'avion : c'était le socle provisoire de la tourelle. Retirée, il ne reste que le canon.
- Ced (02h45) : il n'y a pas de canon à part, les tirs partent de l'avant du vaisseau. Fait : plus de tourelle affichée, c'est le vaisseau entier qui pivote pour viser (lecture de Claude), à la même vitesse maximale. En quittant le mode, il repart donc là où il visait.
- Ced (02h47), précision : non, le vaisseau ne tourne pas ; il y a bien un canon, il voit le principe. Version précédente remise : vaisseau figé, le canon visible tourne au-dessus et tire, sans la sphère du socle.
- Ced (02h45) : l'accrochage automatique lui plaît, on le garde. « On retrouve vraiment le tank volant, c'est génial. »

## Release 0.24 (29/12/2026)
- Demandée par Ced (02h51), qui trouve le mode tourelle « très bien ». Faite depuis 3b213be, 297 Mo : la 0.23, plus le mode tourelle du Tank.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés, crédits compris. Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- À deux, il faut la 0.24 des deux côtés.

## Étape 41 : se poser, pads et Tank au sol (29/12/2026, à tester par Ced)
- Demandé par Ced (12h42) : une mécanique très arcade pour se poser, touche C (elle était libre). Le Tank se pose partout et se déplace au sol ; les autres seulement sur un pad, un gros bloc rectangulaire qu'il faut survoler. L'avion descend plus ou moins vite selon la hauteur (1,2 à 4 s). C de nouveau : il redécolle, même pendant la descente.
- Ced (12h43) : un pad près des warps, où racheter munitions, Flux, vie et bouclier, et changer toutes ses pièces, mais pas l'armure (le vaisseau) : pour elle, il faut aller en ville. Ced (12h45) : la même fenêtre qu'en arrivant en ville. Elle s'ouvre toute seule une fois posé, s'il manque quelque chose ; E la rouvre. Le serveur vérifie que l'avion est bien sur un pad.
- Choix de Claude, provisoires (`FIkkiLandingSettings`, `Data/Pads.csv`) : pads de 120 x 80 m, à 200 m environ de chaque portail (deux dans la Vallée verte, un dans le Canyon rouge) ; on se pose depuis 400 m de haut au plus ; les hybrides avec Tank se posent partout aussi. Tank au sol : Z avance (108 km/h), S recule, Q et D glissent sur le côté, la souris le tourne ; il épouse la pente, ne grimpe pas au-delà de 50° et tombe s'il roule dans le vide. Boost, tonneau, manœuvres et formation coupés au sol. Les armes et le mode tourelle marchent ; en mode tourelle, le Tank ne roule plus.
- Connu : si le chef d'une formation se pose, les avions accrochés à lui le suivent jusqu'au sol ; G pour se décrocher.
- Ced (12h57), après essai du Tank : « pas mal du tout, j'aime beaucoup ». Il hésite à tourner avec des touches au lieu du strafe ; on garde comme ça pour l'instant.
- Ced (13h00) : les autres avions devraient pouvoir bouger aussi sur le pad. Fait : mêmes commandes que le Tank, mais ils s'arrêtent au bord du pad (choix de Claude), et assez lentement (Ced) : 32 km/h en avant (`PadForwardSpeed`).
- Ced (13h03) : au sol, le Tank avance à la vitesse normale de son moteur (au lieu de 108 km/h pour tous). Recul et côtés inchangés (54 km/h).
- Ced (13h04) : sur le pad, les vaisseaux classiques avancent et reculent avec Z et S et tournent avec Q et D (pas de strafe) ; la souris bouge la caméra à 360° sans bouger l'avion. Le Tank garde ses commandes. Choix de Claude : 90°/s.
- Ced (13h08), après essai : « c'est très bien, j'aime beaucoup, impeccable ». Demande : posés, seuls les Tanks peuvent tirer. Fait : canon, missiles et bombardements coupés pour les autres (`AreWeaponsOff`) ; leurs compétences de soin et de bonus marchent encore.
- Ced (13h17), après essai : « ça marche très bien comme on voulait ». Deux retouches de caméra : posé, elle reste au-dessus de l'avion (Tank compris) même quand on regarde vers le ciel (`GroundExtraHeight`) ; sur un pad, elle garde sa direction quand l'avion tourne avec Q et D.
- Ced (13h22) : « pas mal du tout », mais la caméra au sol un petit peu plus basse : 70 cm en plus au lieu de 150.

## Caméra qui accompagne les virages (29/12/2026, à tester par Ced)
- Demandé par Ced (12h59) : la caméra reste fixe vers l'avion ; une petite rotation du côté où on tourne, haut, bas, gauche, droite, progressive et pas violente.
- Choix de Claude, provisoires (`FIkkiCameraSettings`) : 6° au plus à gauche et à droite, 4° en haut et en bas, selon la position du curseur. L'avion se décale donc un peu de l'autre côté de l'écran. Rien en vue arrière, en tourelle, au sol ni en formation.
- Le viseur reste au centre de l'écran, donc il regarde lui aussi un peu plus vers l'intérieur du virage.
- Ced (13h22), après essai : pas mal, mais vraiment trop faible ; essayer un angle trois fois plus grand. Fait : 18° à gauche et à droite, 12° en haut et en bas, même durée (à tester).
- Ced (13h25), après essai : pas mal du tout, mais un décalage encore plus grand, et une caméra un peu plus proche à vitesse lente et normale. Fait : 30° à gauche et à droite, 18° en haut et en bas ; caméra rapprochée de 4,5 m jusqu'à la vitesse normale, inchangée à vitesse rapide, au sol et en tourelle (à tester).
- Choix de Claude : en montant, la caméra descend de 2 m au plus, sinon l'avion sortirait par le bas de l'écran ; en piquant, elle monte d'autant.
- Ced (13h29), après essai : « j'aime bien », mais encore un peu plus près à basse vitesse. Fait : 7 m plus proche à vitesse lente au lieu de 4,5 m ; vitesse normale inchangée (à tester).
- Ced (13h30), pas sûr de lui : le délai entre la souris et la caméra est bien, mais un petit peu plus court, plus nerveux. Fait : environ 0,36 s au lieu de 0,5 s (`TurnLookSpeed` 5,5 au lieu de 4 ; à tester, remettre 4 si c'était mieux avant).
- Ced (13h33), après essai : « vraiment excellent », la distance à vitesse lente lui plaît ; rapprocher un petit peu les autres. Fait : 6 m plus proche à vitesse normale au lieu de 4,5, et 2,5 m plus proche à vitesse rapide et en boost ; vitesse lente inchangée (à tester). Ced (13h35) : « c'est pas mal ».
- Ced (13h54) : le mouvement gauche-droite lui plaît, mais il est très rapide ; un petit lissage, moins instantané. Compris comme la caméra, pas l'avion. Fait : un lissage de plus à gauche et à droite seulement (`TurnLookYawSmoothSpeed` 8, environ 0,12 s de plus) ; angles et haut-bas inchangés (à tester).
- Ced (14h03) : selon le vaisseau, on peut vouloir un virage plus pâteux, au moins visuellement ; un paramètre réglable pour chacun. Fait : colonne `Lourdeur` de `Data/Fiches.csv` (100 = comme maintenant, 200 = deux fois plus lent, 50 = deux fois plus vif). Elle joue sur la vitesse à laquelle l'avion se penche et lève le nez à la souris et sur la rotation de la caméra, pas sur le pilotage ni le strafe. Tous les vaisseaux sont à 100 (à tester).
- Ced (14h05) : la distance de la caméra dépend de la vitesse de l'avion : très proche pour un avion très lent, plus loin pour un très rapide, et l'écart suit la différence de vitesse. Fait : elle suit la vitesse réelle (moteur, vaisseau, rase-mottes) au lieu des paliers lent, normal, rapide (`CloseFollowBySpeed`). Les distances validées sont gardées à 90, 180 et 324 km/h, soit à peu près les paliers du Support ; choix de Claude (à tester).
- Ced (14h12), en essayant une lourdeur haute : la caméra traîne bien, mais l'avion se penche tout de suite avec la souris. Cause : à 100 l'avion se penche en 0,12 s environ, donc deux fois plus lent restait invisible. Fait : au-dessus de 100, l'inclinaison et le nez arrivent en plus en retard, 0,5 s à 200 (`HeavyLeanDelay`). Pilotage et strafe inchangés (à tester).
- Ced (14h12), précision : l'inclinaison du strafe est bien ; c'est celle du gauche-droite à la souris qui n'a pas de délai. Donc le « petit smooth » de 13h54 visait sans doute l'avion, pas la caméra : un petit retard à 100 aussi, 0,12 s (`LeanDelay`, 0 = comme avant ; à tester).
- Ced (14h16) : que le changement d'angle qui suit la souris soit lui aussi proportionnel à cette vitesse. Compris comme la direction de l'avion, donc le pilotage : au-dessus de 100, elle suit la souris avec du retard, 0,4 s à 200 (`HeavyTurnDelay`). Le virage maximal ne change pas, et à 100 le pilotage reste exactement le même (à tester).
- Ced (14h16) : l'avion changeait de direction avant de se pencher, effet bizarre ; la direction doit suivre la lourdeur comme le reste. L'inclinaison et le nez partent maintenant de la même commande retardée que la direction (`TurnSteer`), 0,6 s à 200. `HeavyLeanDelay` disparaît : un seul retard, `HeavyTurnDelay`. À 100, rien ne change (à tester).

## Étape 42 : les quatre soins du Support (29/12/2026, à tester par Ced)
- Demandé par Ced (13h45) : Réparation rend de la vie, Soin rend du bouclier (les noms étaient inversés dans la liste du 28/12), et chacun a une version pour toute la formation. Les soins individuels se lancent sur n'importe quel avion cliqué à l'écran, sur un nom de la formation à gauche, ou sur soi avec la touche à gauche du 1.
- Ced (13h46) : recharge de 0,2 s pour les soins individuels, 2 s pour ceux de groupe.
- Les identifiants du tableau n'ont pas changé (`SOIN` = Réparation, `REPARATION_BOUCLIER` = Soin) : un rang déjà acheté reste acheté.
- Compilé sans erreur sur le PC de Ced, pas encore essayé en jeu.
- Choix de Claude, provisoires : les soins de groupe partent tout de suite avec leur touche, soignent aussi celui qui lance, et marchent à toute distance sur la map ; seul, ils ne soignent que soi. Points rendus et Flux du tableau inchangés (80 à 250 pour 30 de Flux ; en groupe 50 à 150 pour 50). Le bonus de soin de l'avion compte aussi pour le bouclier.
- Ced (13h58), après essai : les soins de groupe marchent (vie et bouclier), la touche à gauche du 1 aussi. À corriger (13h57) : pendant le choix de la cible l'avion ne suivait plus la souris, la souris n'allait pas jusqu'à la liste de la formation, et cliquer sur son propre avion ne faisait rien. Fait (à tester) : l'avion continue de se piloter ; un pointeur blanc va jusqu'aux bords de l'écran (au-delà du grand cercle, l'avion tourne au maximum de ce côté) ; son propre avion a aussi son cercle vert. Cliquer dans le vide annule toujours.
- Ced (14h02), après essai : « excellent », il veut ce curseur en permanence, partout à l'écran, et vert quand une compétence attend sa cible. Fait (à tester) : un seul curseur blanc en vol, qui sort du grand cercle ; la croix jaune disparaît. En revenant de loin, l'avion tourne au maximum tant que le curseur est hors du cercle.
- Ced (14h02) : le cercle autour de son avion est « une très, très bonne idée », un peu plus petit (fait : 7 % de la hauteur de l'écran au lieu de 9) ; plus tard, les cercles ne seront plus affichés. On doit pouvoir soigner n'importe quel avion autour de soi : c'est déjà le cas à moins de 2 km, sans limite dans sa formation.

## Étape 43 : marche arrière du Support (29/12/2026, à tester par Ced)
- Demandé par Ced (13h48) : la compétence s'active et se désactive avec sa touche. Active, S fait reculer à la vitesse normale du moteur ; sans S, l'avion avance à la vitesse normale. Le boost fait avancer même avec S maintenu.
- Choix de Claude, provisoires : Z reste la vitesse rapide ; 8 de Flux par seconde au premier rang, 4 au dernier, sans recharge ; environ 1,2 s pour passer de l'avant à l'arrière (`ReverseAcceleration`) ; pas de bonus de rase-mottes en reculant ; un mur touché en reculant repousse l'avion vers l'avant.
- Ced (13h55), après essai : la transition entre l'avant et l'arrière lui a d'abord paru un peu lente, « mais en vrai non, c'est pas mal ». On n'y touche pas.

## Release 0.25 (29/12/2026)
- Demandée par Ced (14h25). Faite depuis e08778b, 297 Mo : la 0.24, plus l'atterrissage et les pads, le Tank qui roule au sol, la caméra et l'inclinaison en virage, les quatre soins et la marche arrière du Support, le curseur permanent et la lourdeur par vaisseau.
- Ced a réglé la `Lourdeur` dans Excel : 120 pour les Bombardiers, 140 pour les Supports, 160 pour les Tanks, niveaux 1 et 10. Chasseurs et hybrides restent à 100.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés, crédits compris. Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- À deux, il faut la 0.25 des deux côtés.

## Retours du test à deux sur la release 0.25 (29/12/2026, branche claude/project-thread-fmzs29, à tester par Ced)
- Demandés par Ced (19h57) après un essai avec son frère.
- Les trois boutons d'essai (+10 niveaux, +50000 crédits, +20 cartes) sont aussi dans les releases pour l'instant, pour leurs tests. À retirer avant une vraie sortie.
- Les cinq avions immobiles du tout début sont retirés de la carte (`AIkkiTrainingTarget` supprimé, lignes CIBLE de `Data/Butin.csv` aussi). Les missiles touchent bien les mobs, dit Ced.
- Mobs qui foncent (Frelon, KAMIKAZE) impossibles à verrouiller : au départ de la charge, le vrai mob était caché et une copie sans vie ni cible fonçait à sa place. Maintenant c'est le mob lui-même qui fonce : il garde le verrouillage, son nom et sa vie, et on peut l'abattre en pleine charge.
- Choix de Claude : abattu pendant sa charge, il donne son butin et son expérience comme d'habitude ; s'il touche ou s'il rate, toujours rien. Le tonneau et l'évasion marchent comme avant.
- Souris (Ced, 19h58) : trop sensible au centre ; une belle zone morte, puis de la marge avant de s'incliner davantage. Proposé, puis accepté par Ced (20h00) : `DeadZone` 15 % au lieu de 8 %, puis une réponse plus douce près du centre (`SteerCurve` 1,6 ; 1 = comme avant). Virage maximal inchangé au bord du cercle. Vaut aussi pour la visée en formation (à tester). Plus tard : un curseur ou une courbe dans les options des joueurs.
- Sensibilité de la souris dans les options (Ced, 20h01) : jusqu'à x10 au lieu de x3. Le curseur est progressif, pour rester précis autour de x1 (à tester).
- Ced (20h04), après essai : la sensibilité lui plaît, mais la zone morte est beaucoup trop grande ; quatre fois plus petite. Fait : `DeadZone` 3,75 % au lieu de 15 % ; `SteerCurve` inchangé (à tester).
- Ced (20h07), après essai : « c'est pas mal, j'aime bien ». Zone morte et réponse de la souris validées.

## Release 0.26 (29/12/2026)
- Accord de Ced (20h07). Faite depuis 0e75e5c, 297 Mo : la 0.25, plus les retours du test à deux (Frelons verrouillables et destructibles en pleine charge, avions immobiles retirés, trois boutons d'essai dans la release) et la souris (réponse douce au centre, sensibilité jusqu'à x10).
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés, crédits compris. Rien n'a été vu à l'écran ni en vol dans la release, ni essayé à deux. Ced l'envoie lui-même sur itch.io.
- À deux, il faut la 0.26 des deux côtés.

## Étape 44a : l'archipel, première map en vrai niveau Unreal (29/12/2026, à tester par Ced)
- Demandé par Ced (20h13) : une troisième map, faite de zéro, placée en premier : ville, archipel, Vallée verte, Canyon rouge. Dessus : un pad, un portail vers la ville, un portail vers la Vallée verte. Surtout du PVE, dans le ton de l'existant, avec de la mer, de la terre et des îles. Il veut pouvoir y poser du décor lui-même.
- Plan validé par Ced (20h17) : « franchement, le plan me plaît beaucoup ».
- Fait : le niveau `/Game/Maps/Archipel` (relief, couleurs selon la hauteur et la pente, mer animée, lumière), et le code pour qu'une zone soit un niveau. Les deux autres maps restent fabriquées par le code.
- Choix de Claude, provisoires : nom « Archipel du Levant », 10 km de côté ; l'avion rebondit sur la mer et personne ne s'y pose ; le portail de la Vallée verte qui menait à la ville mène à l'archipel ; pas de course ni de mobs sur cette map pour l'instant (étapes suivantes).
- Sur le PC de Ced : compilé (éditeur et jeu Shipping), niveau `Content/Maps/Archipel.umap` créé (5,8 Mo, 64 morceaux de paysage, un calque modifiable, sans World Partition). Vu en images, prises en jeu : vol, plage, lagon, îles ; vues du canyon, du volcan et de toute la carte prises dans l'éditeur.
- Réglé d'après ces images : couleur de la brume (noire par défaut, elle faisait une bande sombre à l'horizon) et densité plus faible, ciel plus clair, mer moins éclatante au loin et jusqu'à l'horizon (200 km), couches des falaises irrégulières, lave dans tout le cratère, grain fin de près.
- Mesuré hors écran en 1920 x 1080 sur le PC de Ced (RTX 2080 Ti) : 3,7 ms de carte graphique par image sur l'archipel. Pas essayé : à deux, dans une release, passage des portails.
- `HighResShot` montre un relief en escalier (il force le niveau de détail du paysage) : prendre les images en jeu avec `shot`.

## Étape 44b : le décor de l'archipel (29/12/2026, à tester par Ced)
- Ced (20h50), après essai de l'étape 44a : « c'est pas mal comme départ, j'aime bien » ; il voudrait que ce soit plus joli.
- Fait : 50 aiguilles, 5 arches, l'épave d'un porte-avions et environ 18 000 arbres (palmiers sur les plages, arbres ronds, sapins en hauteur). Toutes les formes sont créées pour le jeu : aucun modèle tiers, donc aucun crédit à ajouter. Brèche du volcan élargie et adoucie.
- Choix de Claude, provisoires : on traverse les arbres sans dégât, mais on se cogne aux rochers et à l'épave.
- Ensuite, proposé à Ced : textures du sol, nuages, mer plus fine, fumée et lave du volcan ; puis les mobs coin par coin et la course.
- Posé dans le niveau sur le PC de Ced et réglé d'après des images : crêtes du volcan adoucies (elles faisaient des dents de scie), eau sombre contre les rochers et l'épave (turquoise réservé aux plages), feuillages plus clairs.
- Vérifié : les 50 aiguilles, les 5 arches et l'épave bloquent, l'ouverture des arches est libre, les 18 780 arbres n'ont pas de collision. Vol de 60 s sans erreur. Carte graphique : 5,1 ms par image au départ, 5,0 ms au-dessus de la forêt la plus dense (3,7 ms avant le décor).
- Piège : une mesure de collision par script juste après le chargement du niveau ne trouve aucun rocher (formes encore en préparation) ; attendre quelques secondes.

## Essai : troncs solides dans l'archipel (29/12/2026, à tester par Ced)
- Ced (21h12), après essai de l'étape 44b : les arbres s'affichent bien ; les traverser ne le dérange pas forcément. Il veut quand même essayer de percuter les troncs, le feuillage restant traversable.
- Fait : des capsules suivent chaque tronc. Percuter un tronc compte comme n'importe quel obstacle (rebond, un sixième de la vie) et les troncs arrêtent aussi les missiles. Facile à retirer : `SOLID = False` dans `Outils/Maps/troncs.py`, puis relancer le script.
- Appliqué au niveau : 4 439 palmiers, 11 189 arbres ronds, 3 152 sapins, aucun déplacé. Contrôlé après rechargement sur 150 arbres par espèce : le tronc arrête toujours une sphère de 2,5 m, les capsules suivent le tronc visible (palmier courbé compris) et le feuillage loin du tronc se traverse. Montagne, aiguilles et arches bloquent toujours.
- En jeu, un palmier et un arbre rond percutés : 47 de dégâts et rebond ; les mêmes passages avec les arbres traversables ne font aucun dégât.
- Vol de 60 s sans erreur, avant / après : processeur (Game) 2,0 / 2,1 ms, carte graphique 5,0 / 5,1 ms, mémoire 2 370 / 2 470 Mo, chargement de la carte 0,17 / 0,30 s (un seul essai de chaque). Pas essayé : missiles contre un tronc, à deux, release.
- Ced (21h42), après essai : « j'aime bien ». Les troncs restent solides.

## Montagnes au-delà du bord de l'archipel (29/12/2026, à tester par Ced)
- Ced (21h43) : la map « s'arrête net », c'est « très, très moche ». Il choisit de continuer les montagnes au loin, et de les faire se perdre dans la brume. Sa remarque (21h46) : on exploite la map jusqu'au bord, il ne faudrait peut-être pas. Règle retenue : toujours du relief au-delà de la limite de vol.
- Fait : un seul maillage de décor (environ 96 000 triangles, sans collision) prolonge le continent sur 8 km à l'ouest, au nord et au sud, puis redescend dans la mer. Points du bord identiques à ceux du relief. Environ 3 800 arbres en plus, de plus en plus clairsemés. Zone de vol inchangée.
- Posé dans le niveau. Brume mise dans la matière du décor (`M_Lointain`) et de la mer, avec la même formule (`MIST`, `ikki_materiaux.py`) : elle commence derrière la limite, remplit d'abord les vallées, puis cache tout. L'acteur « Brume » n'a pas changé : le lagon reste aussi clair qu'avant.
- Vérifié : bord du maillage à la hauteur exacte du relief, aucune fente vue de près ni de loin, décor sans collision, les 18 780 arbres d'avant en place, 3 792 arbres ajoutés derrière la limite. Vues en jeu à l'ouest, au nord, au sud et de haut.
- Mesuré avant / après, face aux montagnes : carte graphique 4,5 / 5,0 ms, processeur (Game) 1,6 / 1,6 ms ; environ 50 Mo de mémoire en plus. Vol de 60 s sans erreur. Pas essayé : à deux, release.
- Piège : à l'import d'un .glb, Unreal active Nanite et le jeu affiche sa version allégée (96 000 triangles devenus 6 000, d'où des fentes au raccord). Le couper pour un maillage qui doit coller à un autre. Les aiguilles et les arches sont affichées avec environ la moitié ou le tiers de leurs triangles, pour la même raison.
- Ced (22h10), après essai : « oui j'aime bien ».

## Étape 44c : textures du sol et nuages de l'archipel (29/12/2026, à tester par Ced)
- Accord de Ced (22h10).
- Sol et rochers : vraies textures d'herbe, de sable, de roche et de lave (CC0, voir `CREDITS.md`), avec leur relief. La teinte reste celle de la map. Deux tailles de motif, qui s'effacent au loin pour ne pas voir la répétition ; les falaises sont texturées de côté.
- Nuages : dessinés dans le ciel par un seul matériau, à 5200 m, au-dessus du plafond de vol (4500 m) ; pas les nuages volumétriques d'Unreal, plus lourds. Ils avancent, et leur ombre passe sur le sol, les arbres, les avions et la mer. Chaque joueur calcule les siens : rien sur le réseau.
- Posé dans le niveau, sans erreur de shader. Réglage des nuages après les images du jeu : 32 pas au lieu de 10 et décalage qui change à chaque image (les bords étaient hachurés), détail différent tous les 220 m de hauteur (il faisait des traînées), bases plus grises.
- Carte graphique (2080 Ti, 1920x1080, sans limite d'images) avant puis après : départ 3,65 → 3,99 ms, face aux montagnes 3,71 → 4,03, plafond de vol 3,22 → 3,54, lagon 4,19 → 4,61. Processeur inchangé.
- Vérifié : 60 s de jeu sans erreur, compilation en version finale (Shipping), Vallée verte s'ouvre comme avant.
- Pas vérifié : l'ombre des nuages qui avance au sol, le jeu à deux, une release empaquetée.
- Ced (22h49), après essai : il aime beaucoup la map. Les nuages ont « des petits pics sur le dessus », pas très important, à revoir plus tard.

## Guide des maps (29/12/2026)
- Demandé par Ced (22h53) : la méthode de l'archipel par écrit, pour que d'autres maps soient faites de la même façon. `Outils/Maps/GUIDE_MAPS.md`, et l'aperçu hors d'Unreal rangé dans `Outils/Maps/apercu/`.

## Étape 44d : premiers mobs de l'archipel (29/12/2026, à tester par Ced)
- Demandé par Ced (22h58, 23h03) : pour la première map, n'utiliser que le pack de vaisseaux de Quaternius (CC0, 11 vaisseaux), et commencer par lui.
- Fait : un mob volant peut avoir un modèle 3D (colonne Modele de `Mobs.csv`, qui nomme une ligne d'`Avions.csv`). Trois vaisseaux d'abord : Luciole (Bob, niveau 1, en essaim, fuit), Vautour (Spitfire, niveau 3, riposte), Galion (Imperial, niveau 8, environ 36 m, riposte au missile).
- Choix de Claude, provisoires : noms, niveaux et nombres ; personne n'attaque en premier sur cette map ; groupes placés au hasard, pas encore par coin ; flammes des réacteurs fixes, ajoutées au modèle. Pour les retirer de la map : enlever les lignes `3;` de `Data/Peuplement.csv`.
- Vérifié : l'éditeur et la version finale (Shipping) compilent ; 60 s de jeu sans erreur ; 80 mobs (55 Lucioles, 22 Vautours, 3 Galions), tous avec leur modèle ; nez dans le sens du vol, flammes à l'arrière ; Galion bien plus gros qu'un avion de joueur ; Vallée verte s'ouvre avec ses 247 mobs en blocs.
- Corrigé : les flammes ne brillaient pas. Le matériau glTF d'Unreal garde `EmissiveStrength` mais ne s'en sert pas ; `importer_avions.py` met maintenant l'intensité dans la couleur émise. Pas besoin de refaire les .glb.
- Mesuré sans mobs puis avec (éditeur en mode jeu, 1920x1080, hors écran, sans limite d'images, deux passages) : carte graphique inchangée (4,3 à 4,4 / 4,2 à 4,4 ms), mais processeur (Game) 2,0 / 6,1 ms. Les modèles 3D n'y sont presque pour rien : les mêmes 80 mobs en blocs prennent 5,8 ms. C'est le coût de chaque mob, déjà là avant : Vallée verte est à 15,6 ms avec 247 mobs. À alléger avant d'en ajouter ; pas mesuré en version finale.
- À juger par Ced : les Lucioles d'un groupe sont étalées sur 100 à 200 m (Rayon 250 dans `Peuplement.csv`), on n'en voit que quelques-unes à la fois, plutôt qu'un essaim serré.
- Pas essayé : combat contre ces mobs (fuite, riposte, butin), jeu à deux, release empaquetée.

## Étape 44e : flammes des réacteurs (29/12/2026, à tester par Ced)
- Demandé par Ced (23h08) : des réacteurs aussi aux vaisseaux des joueurs.
- Fait : une seule flamme pour les avions et les mobs (`UIkkiEngineFlameComponent`). Chez les joueurs elle s'allonge avec la vitesse, et bien plus avec le boost ; on la voit aussi sur les avions des autres, sans rien envoyer sur le réseau. Couleurs et places : `Data/Reacteurs.csv`.
- Place des réacteurs : calculée depuis les pièces « Thruster » du kit, sans Blender (pas installé sur ce PC), avec le code de `reacteurs.py` et `hybrides.py` ; l'assemblage recalculé tombe exactement sur les avions déjà montés. tank_1, d'un seul morceau : trois sorties repérées sur le modèle, lignes écrites à la main. Les trois mobs ont perdu leurs flammes moulées ; les anciens fichiers sont dans `import/montes_avant_44e/` (hors dépôt).
- Réglé après les images : flamme moins blanche, bords fondus, disque de la sortie atténué. Avant, vue de derrière, elle faisait un phare blanc.
- Vérifié en jeu : dix avions de joueur, de derrière et de trois quarts, en vitesse normale, rapide et boost ; la flamme part de la tuyère, suit l'inclinaison en virage, s'allonge (chasseur : 1 m, 1,5 m, puis 3,6 m au boost), reste courte posé sur un pad (36 cm), disparaît quand l'avion est abattu. Les trois mobs aussi. 60 s sans erreur. Éditeur et version finale compilés.
- Pas essayé : la flamme sur l'avion d'un autre joueur (à deux), une release. L'avion « tank » (ancien, plus piloté) a ses réacteurs mais n'a pas été photographié.

## Étape 44f : mobs plus légers pour le processeur (29/12/2026, à tester par Ced)
- Avant d'ajouter des mobs par zones : un mob se déplace et tourne en une seule fois par image au lieu de deux, et ses blocs ne cherchent plus ce qu'ils touchent (rien dans le jeu ne s'en servait). Même comportement en jeu. Gain à mesurer sur l'archipel (6,1 ms) et Vallée verte (15,6 ms).
- Le profil a montré un autre gaspillage : à chaque image, chaque bloc de mob prévenait la navigation d'Unreal qu'il avait bougé. Le jeu ne s'en sert pas : coupé aussi.
- Mesuré comme à l'étape 44d (éditeur en mode jeu, 1920x1080, hors écran, sans limite d'images), processeur (Game) : archipel 6,1 → 4,3 ms (2,1 sans mobs), Vallée verte 15,6 → 7,5 ms. Carte graphique inchangée sur l'archipel, flammes comprises (4,5 ms). Une image de l'archipel prend maintenant le même temps avec ou sans les 80 mobs (5,2 à 5,4 ms) : c'est l'affichage qui limite, plus les mobs.
- Ce qui reste, d'après le profil de Vallée verte : surtout le déplacement des corps physiques des blocs (trois par mob, environ 1,6 ms pour 247 mobs). Piste si on veut beaucoup plus de mobs : une seule forme de collision par mob volant.
- Pas essayé : tirer sur les mobs après ces changements, à deux, version finale (compilée, pas mesurée).

## Étape 44g : les mobs de l'archipel par coins de niveau (30/12/2026, à tester par Ced)
- Demandé par Ced (23h14, 23h15) : pas mal de mobs de niveaux différents, le joueur avance sur la map selon son niveau, assez vite ; la plupart ne se défendent que si on les attaque, quelques-uns agressifs ; le volcan est le coin le plus fort et presque tous y sont agressifs ; plusieurs sortes mélangées dans chaque coin.
- Fait : colonnes X;Y;Etendue dans `Data/Peuplement.csv` (coin où naissent les groupes, vide = toute la zone). Les 8 autres vaisseaux du pack Quaternius et l'Imperial orange entrent en jeu, un par sorte de mob.
- Choix de Claude, provisoires : plage 1 à 2, lagon 1 à 3, aiguilles 3 à 6, île du canyon 5 à 8, épave 7 à 9, volcan 10 à 12 ; 156 mobs, dont 37 agressifs, 26 au volcan ; noms, vies, tailles et couleurs des flammes.
- Vérifié : les neuf vaisseaux faits sans Blender et importés, nez en avant, flammes dans les tuyères ; éditeur et version finale compilés ; 60 s sans erreur. Les 156 mobs ont leur modèle et sont dans leur coin, aussi après réapparition ; sur 24 relevés pendant 100 s de jeu, aucun dans le décor ni coincé. Agressif le plus proche : 4 km du pad, 3,6 km du portail de la ville, 2,5 km de celui de la Vallée verte. Vallée verte : 247 mobs comme avant ; Canyon rouge : 268, en blocs.
- Combat vérifié avec les vraies armes (le premier depuis l'étape 44f) : canon et missile font perdre de la vie ; le mob meurt, lâche sa caisse, l'avion la ramasse, il revient avec toute sa vie. La Libellule et le Brasier ne tirent qu'une fois touchés ; la Comète et le Rapace attaquent d'eux-mêmes.
- Mesuré comme à l'étape 44f, archipel : processeur 4,3 → 6,8 ms (156 mobs au lieu de 80), carte graphique 4,4 ms, inchangée.
- Pas essayé : à deux, une release, si les coins et les niveaux sont agréables à jouer.

## Étape 44h : petits points gris pour les mobs lointains (30/12/2026, à tester par Ced)
- Demandé par Ced (01h07) : au loin, le même petit point gris pour tous les mobs, sans couleur, et nettement plus petit.
- Fait : 1 pixel au lieu de 1 à 3 (`MobDotSize` dans `IkkiHUD.h`), gris (`MarkerColor` dans `IkkiTargetableComponent.h`). Les points des joueurs et les noms vus de près ne changent pas.
- Vérifié sur des images à taille réelle : un pixel gris par mob lointain. Repérable sur le ciel, discret sur la mer, presque invisible sur la forêt et la roche brune. Si c'est trop peu : `MobDotSize`, ou un gris plus clair ou plus foncé (`MarkerColor`). Carrés, flèches et noms s'affichent toujours. Point d'un autre joueur pas revu (à deux) : son code n'a pas changé.

## Essai : boost moins brutal (30/12/2026, à tester par Ced)
- Ced (01h20) : le haut-bas paraît mou, l'avion réagit moins vite que la caméra (ne pas toucher à la caméra) ; il soupçonne le boost, qui réduit beaucoup le virage ; idée à tester : un strafe un peu plus fort.
- Constat (calcul) : la maniabilité suit la vitesse ; avec des vitesses rapprochées dans `Moteurs.csv`, elle chute d'un tiers en 0,1 s environ.
- Fait, chiffres de Claude : elle baisse sur 0,5 s (`TurnRateDropTime`) et remonte tout de suite ; pendant le boost seulement, strafe 30 % plus fort (`BoostStrafeFactor`). Pour revenir en arrière : 0 et 1.
- Ced (01h23) : en piqué, souris vers le haut, le nez et la caméra bougent mais l'avion continue tout droit ; il se demande si la douceur au centre en est la cause ; ne pas accélérer le visuel. Calcul : à mi-cercle, l'avion tourne un tiers de moins qu'avant cette douceur (31 % du virage au lieu de 46 %). Fait, chiffre de Claude : le haut-bas tourne 30 % plus vite (`PitchRateFactor`, 1 = comme avant), visuel et gauche-droite inchangés.
- Cause trouvée dans le code pour la remontée après un piqué : sous 80 m, le bonus de rase-mottes (jusqu'à 144 km/h) faisait tomber le virage au niveau du boost, même sans boost (Chasseur niveau 1 : 73 → 44 °/s environ). Corrigé, à tester : le bonus accélère toujours l'avion mais ne réduit plus son virage.

## Release 0.27 (30/12/2026)
- Accord de Ced (01h34). Faite depuis 684c205, 329 Mo : la 0.26, plus l'archipel, ses mobs par coins de niveau, les flammes des réacteurs, les points gris au loin, le pilotage (boost moins brutal, remontée plus franche) et les moteurs de niveau 1 réglés par Ced.
- L'archipel est le premier vrai niveau Unreal mis dans une release. Contrôlé avec un exe Development à part, sur le même contenu cuit : chargé en 0,4 s, sans objet introuvable ni shader manquant, images bonnes. Shipping ne permet pas d'ouvrir une map en ligne de commande.
- Lancée 40 s sur l'accueil, sans affichage, Steam ni son : pas de plantage, mémoire stable, sauvegardes inchangées (copiées avant). Fichiers du paquet contrôlés, crédits compris.
- Pas essayé : entrer dans l'archipel depuis l'accueil de la release, combat, à deux. Ced l'envoie lui-même sur itch.io.
- À deux, il faut la 0.27 des deux côtés.

## Étape 44i : flammes des réacteurs bien plus longues (30/12/2026, à tester par Ced)
- Demandé par Ced (01h38) : réacteurs « excellents », mais au moins 2 fois plus longs.
- Fait : 2,5 fois plus longues environ, à toutes les vitesses, sur les vaisseaux des joueurs et sur les mobs (`IkkiEngineFlameSettings.h`).
- Vérifié en jeu, sur images : Chasseur, Tank et Chasseur-Bombardier en vitesse normale, rapide et boost, de derrière avec la caméra du joueur et de trois quarts (Tank au boost aussi de près) ; posés sur un pad ; Luciole, Galion, Forteresse. Flammes fondues sur toute la longueur, viseur dégagé, pad non touché. Rien à régler. 60 s sans erreur ; éditeur et version finale compilés.
- Longueurs sur le Chasseur : normale 1,3 → 3,1 m (avant : calculé pour ses moteurs actuels), rapide 1,5 → 3,7 m, boost 3,6 → 9 m, posé 0,4 → 0,9 m.
- À savoir : la longueur suit la largeur du réacteur. Le Tank en a de petits, entre ses ailes : 1 m environ en vol normal, 2,7 à 3,8 m au boost. Pour l'allonger lui seul : largeurs de `tank_1` dans `Data/Reacteurs.csv`.
- Pas essayé : flammes d'un autre joueur (à deux), les autres hybrides, une release.

## Étape 45 : maîtrises, les niveaux de compétence du pilote (30/12/2026, à tester par Ced)
- Demandé par Ced (02h18) : coder les niveaux de compétence écrits ensemble cette nuit, réglés dans Excel, avec un onglet de plus dans la fenêtre I. Appelés « maîtrises » dans le jeu pour ne pas les confondre avec le niveau acheté d'une compétence.
- Règles de Ced : ça monte en s'en servant, 100 niveaux, vite au début puis très long ; environ 10 % au niveau 100 (tonneau : 20 % de recharge) ; tout s'additionne ; gardé avec le pilote dans tous ses avions ; les quatre soins partagent une maîtrise, selon ce qui est vraiment rendu ; une maîtrise par sorte d'arme, cinq en tout.
- `Data/Maitrises.csv` : une ligne par maîtrise. XP = ce que rapporte une unité (une balle, une seconde, un point rendu…). Combat = OUI : ne monte qu'en combat. Bonus au niveau 100 : Puissance (points ajoutés à la Puissance de `Competences.csv`), PuissancePourcent, Degats, Duree, Recharge et Flux (en moins). `Data/NiveauxMaitrise.csv` : l'XP de chaque niveau.
- Chiffres de Claude, à régler : 235 XP jusqu'au niveau 10, 12 900 jusqu'au 50, 100 000 jusqu'au 100 (le boost rapporte 1 XP par seconde, donc 28 h de boost).
- Choix de Claude : en combat = visé, touché, ou un ennemi touché depuis moins de 10 s ; un tonneau compte une fois, quel que soit le nombre de missiles évités ; une salve de bombardement compte une fois et ne monte pas la maîtrise du missile ; l'onglet éteint les maîtrises qui ne servent pas à l'avion piloté ; bouton « Test : +10 maîtrises » dans Niveau et stats.
- À savoir : la marche arrière coûte 8 Flux/s et le Support de niveau 1 en regagne 8 : sa réduction ne se verra que si son coût monte dans `Competences.csv`.
- Pas encore : les compétences marquées Bientot, l'invisibilité et le scan, la perforation.

## Équilibre : l'évasion ne vient plus que du vaisseau (30/12/2026, à tester par Ced)
- Ced (10h14), en regardant jusqu'où montent les stats : plus d'évasion sur le moteur ni le radar, seulement sur le vaisseau, comme la défense.
- Fait dans les tableaux, sans code : lignes Évasion du moteur et de l'électronique retirées d'`Enchantements.csv` ; les 8 préfixes et suffixes d'évasion d'`Affixes.csv` ne sortent plus que sur un vaisseau.
- Effet calculé, tout en évasion au niveau 100 avec les pièces de niveau 10 : le Chasseur passe de 96 à 78 %, sous le maximum de 80.
- Un moteur ou un radar déjà enchanté en évasion perd ce bonus. Pas essayé en jeu.
- Mobs (Ced, 10h12) : ils auront une défense et une évasion réglables dans `Mobs.csv`, à 0 pour tous au départ. Pas encore codé.

## Étape 46 : écart de niveau, buff Attaque complet, défense et évasion des mobs (30/12/2026, à tester par Ced)
- Demandé et validé par Ced (10h10-10h25), chiffres à rééquilibrer plus tard dans les tableaux.
- Écart de niveau : un mob plus haut que le pilote perd moins de vie et esquive plus. `Data/EcartNiveau.csv` : 10 % à 2 niveaux, 25 % à 4, 45 % à 6, 70 % à 8, intouchable à 10. La précision réduit cette esquive. Seulement quand un joueur tire sur un mob.
- Buff Attaque : dégâts comme avant, plus précision (5 à 15 %, colonne Precision) et pénétration (3 à 8 %, nouvelle colonne Penetration de `Competences.csv`). Renfort en profite aussi. La pénétration se retire de la défense de la cible, au moment de l'impact.
- `Mobs.csv` : colonnes Defense et Evasion, à 0 pour tous (Ced).
- Choix de Claude : la défense d'un mob et l'écart de niveau se multiplient au lieu de s'additionner, pour ne pas le rendre invincible sans le vouloir ; sur un mob intouchable, le cercle de visée du canon ne change pas de couleur ; la précision du buff ne sert pas aux bombardements, qui touchent déjà à 100 %.
- À deux, la même version des deux côtés.

## Inertie quand on relâche Z ou le boost (30/12/2026, à tester par Ced)
- Demandé par Ced (10h42) : en relâchant Z ou le boost, l'avion ralentit doucement au lieu de revenir tout de suite à la vitesse normale ; avec S, il ralentit vraiment.
- Fait : 4 s pour redescendre du boost à la vitesse normale, quel que soit le moteur (réglage `CoastTime`, `IkkiFlightSettings.h`). Moteur nerveux de niveau 1, calculé : boost vers normale 4 s au lieu de 0,7 s ; rapide vers normale 2 s au lieu de 0,35 s.
- S freine comme avant. Réserve de boost vidée avec Z maintenu : il redescend aussi en douceur vers la vitesse rapide.
- Inchangé : accélérations, marche arrière, et le bonus de rase-mottes qui se perd aussi vite qu'avant.
- À savoir : la maniabilité suit la vitesse réelle, donc elle revient aussi en douceur après un boost.

## Fiche au survol : d'où viennent les points (30/12/2026, à tester par Ced)
- Demandé par Ced (10h57) : en survolant une pièce, une grande fiche avec ses stats et leur provenance ; défense et évasion sur le vaisseau, dégâts et probabilité de toucher sur chaque arme.
- Fait : une colonne à droite de la fiche, comme l'onglet « Mon joueur » du classeur : le total, puis avion, points du pilote x avion, enchantements, préfixe, suffixe, autres pièces, maîtrise de l'arme ; en dessous, le total avec les buffs achetés, tous lancés ensemble. Une ligne à zéro n'est pas montrée ; ce qui dépasse le plafond est écrit en rouge.
- Une pièce du sac est comptée comme si elle était montée sur l'avion piloté. Une arme qui ne va pas à l'avion n'a pas cette colonne.
- Demandé par Ced (10h58) : le niveau d'enchantement juste après le nom, partout : « Missile standard +3 redoutable du Faucon ».
- Pas encore : les buffs d'équipe du Support (pas codés en vol) ; moteur et radar n'ont pas la colonne d'additions.
- Demandé par Ced (11h01), pour que ce soit bien parlant : à côté des dégâts de base, les dégâts réels en vert entre parenthèses, puis le bonus total : « 120 (138) (+15 %) ». Les mêmes points ne donnent pas la même chose en Support et en Chasseur.
- Fait sur chaque ligne qui peut changer (Ced, 11h02) : armes, vaisseau, moteur (vitesses, angles, boost) et radar ; rien à côté d'une stat sans bonus ; en rouge si l'avion y perd.
- Signalé par Ced (11h02) : pas de fiche au survol dans la boutique des moteurs. Elle manquait dans toutes les boutiques à liste, à l'atelier et chez l'enchanteur ; ajoutée dans leur liste commune (`SIkkiItemBrowser`). Le hangar garde sa comparaison au survol, la boutique des compétences n'a pas de fiche.
- Ced (11h10) : « pas mal », un peu large mais ça passe ; police et taille gardées. Il veut garder cette fiche et seulement retoucher ce qui y est écrit.
- Ced (11h13), posé sur un pad : lancer son buff d'attaque ou de défense ne changeait rien. Fait : les buffs en cours, les siens ou ceux d'un autre joueur, comptent dans les valeurs réelles et les totaux, avec leur ligne « en cours » ; la fiche ouverte se met à jour quand un buff démarre ou finit.
- Ced (11h14) : dans les stats de l'avion, retirer ce qui n'est pas à l'armure (vitesses, maniabilité, dégâts, radar) : c'est dans la fiche au survol de chaque pièce. Fait dans le panneau de l'onglet Mon avion, qui garde les huit stats et gagne une colonne « Buffs », à jour en direct ; le total s'arrête au plafond.

## Maîtrises : le bonus au survol (30/12/2026, à tester par Ced)
- Ced (11h34) : l'étape 45 marche bien. Demandé : en passant la souris sur une maîtrise, une fiche avec le bonus apporté.
- Fait : la fiche des objets, avec le bonus au niveau du pilote en vert (0 % tant que rien n'est gagné), puis celui du niveau 100. Une réduction (recharge, Flux) s'écrit avec un moins.

## Boutique des vaisseaux : les stats à nu (30/12/2026, à tester par Ced)
- Signalé par Ced (11h43) : la boutique affichait réact 0 et à côté « -2,4 % », qui était l'effet de 10 points : trompeur.
- Précisé par Ced (11h45) : il veut le vaisseau vierge, sans ses points, comparé à son vaisseau vierge, en vert avec l'écart quand c'est mieux.
- Fait, à la boutique et au hangar : la colonne « 10 points » est remplacée par le coefficient de l'avion (x1,2), en vert s'il est meilleur que celui de son vaisseau, en rouge s'il est moins bon. Les valeurs restent celles de l'avion seul.

## Page Niveau et stats présentée comme les maîtrises (30/12/2026, à tester par Ced)
- Demandé par Ced (11h53) : la stat à gauche, le nombre de points à droite entre « - » et « + », sans le détail du calcul ; le bonus dans une fiche au survol ; le bouton Restat reste en bas.
- Fait : chaque ligne a aussi une icône et une courte phrase, réglables dans `Data/Stats.csv` (nouvelles colonnes Icone, Couleur, Description). La fiche au survol montre le bonus des points en vert, l'avion à nu, le total sans les pièces et le coefficient de l'avion ; elle suit les clics.
- Inchangé : « - » ne marche que quand Restat est enfoncé.
- Ced (12h01) : « c'est excellent, j'aime beaucoup ».

## Boutique des compétences : filtres (30/12/2026, à tester par Ced)
- Demandé par Ced (12h01) : « Tous » ne montre que les compétences communes à tous les avions ; l'onglet d'un avion, seulement les siennes. Remplace son choix du 28/12 (les communes dans chaque filtre).
- Une compétence partagée par deux avions (Volte-face, Saut arrière) sort dans les deux onglets. Celles d'un autre avion que le sien ne sont plus grisées ; restent grisées celles dont il n'a pas le niveau et les « Bientôt ».

## Release 0.28 (30/12/2026)
- Demandée par Ced (12h08), faite depuis 826e5e8. `ProjectIkki-0.28-Windows.zip`, 329 Mo.
- En plus de la 0.27 : flammes plus longues (44i), maîtrises (45), écart de niveau et buff Attaque complet (46), évasion sur le vaisseau seulement, inertie, fiche au survol des pièces, pages Mon avion et Niveau et stats, boutiques des vaisseaux et des compétences.
- Vérifié : fabrication sans erreur du jeu, 102 fichiers de `Data/` identiques au dépôt, crédits présents, zip identique au paquet, 40 s sur l'accueil sans plantage, sauvegardes inchangées, archipel chargé en 0,4 s dans un exe Development au même contenu, sans objet ni shader manquant.
- Pas essayé dans la release : entrer dans l'archipel depuis l'accueil, le combat, les nouvelles fiches et boutiques à l'écran, le son, Steam, le jeu à deux.
- Les tableaux jusqu'au niveau 100 (branche claude/project-thread-eqbkpn) n'y sont pas. À deux, il faut la 0.28 des deux côtés.

## Tableaux jusqu'au niveau 100 (30/12/2026, à tester par Ced)
- Demandé par Ced (12h07), chiffres de départ de Claude acceptés (12h14) : les 100 vaisseaux (purs jusqu'au niveau 90, hybrides jusqu'au 95) et les canons, missiles, moteurs et radars jusqu'au niveau 100. Rien n'a changé pour les objets des niveaux 1, 5 et 10.
- Un point de pilote en défense ou en évasion donne 0,1 % au lieu de 0,2 (`Stats.csv`), pour rester vers 80 tout compris : au niveau 90, buffs d'équipe comptés et sans le dôme, évasion du Chasseur 81, défense du Support 82, du Tank 86.
- Les courbes se règlent dans le classeur `tableaux-niveau-100.xlsx` du dossier partagé. Prix provisoires, jusqu'à 367 000 crédits : les gains des mobs ne suivent pas encore.

## Étape 47a : les trois buffs d'équipe du Support (30/12/2026, à tester par Ced)
- Demandé par Ced (30/12) : coder les neuf compétences qui restent, en commençant par celles-ci.
- Attaque, Défense et Évasion d'équipe sont en vente. Leur touche les lance tout de suite sur soi et toute la formation, où qu'elle soit sur la map ; seul, sur soi. Puissances du tableau inchangées.
- Ils s'ajoutent aux buffs personnels, dans le plafond de `Stats.csv`. Le même buff relancé repart pour 30 s, il ne se cumule pas. Ils comptent dans la fiche au survol et dans « Mon avion ».
- HUD : les buffs reçus d'un autre joueur sont montrés à gauche de la barre, avec leur temps restant.
- Nouvelle maîtrise « Buffs d'équipe » : monte à chaque lancement en combat, +10 % de puissance au niveau 100 (chiffres de Claude).

## Étape 47b : Recharge de Flux du Support (30/12/2026, à tester par Ced)
- Se lance comme un soin : sur soi ou sur un joueur choisi. Rend 100 à 200 de Flux selon le rang, coûte 40, recharge de 180 à 140 s (tableau inchangé). Lancée sur soi, elle rend donc 60 net au premier rang.
- Nouvelle maîtrise : -10 % de recharge au niveau 100 (chiffre de Claude).

## Étape 47c : Tourelle de défense du Tank (30/12/2026, à tester par Ced)
- Le Tank s'arrête sur place (en l'air ou posé), 15 à 20 s selon le rang ; -10 à -20 % de dégâts reçus pour lui et les membres de sa formation à moins de 300 m (colonne Nombre). La protection s'arrête dès qu'on sort du dôme.
- Choix de Claude : il peut encore tourner et tirer, et l'utiliser avec le mode tourelle ; un deuxième appui l'arrête (la recharge continue). Boost, tonneau, glissade et vol en formation coupés. Deux dômes ne se cumulent pas.
- Le dôme se voit chez tous (trois cercles au HUD, `IkkiHUDAreas.cpp`).
- Nouvelle maîtrise : +10 % de durée au niveau 100 (chiffre de Claude).

## Étape 47d : Provocation du Tank (30/12/2026, à tester par Ced)
- Au lancement, tous les mobs à moins de 300 à 500 m (selon le rang) prennent le Tank pour cible pendant 8 à 12 s, même s'ils visaient un allié, et ne le lâchent pas s'il s'éloigne. Ensuite, ils reprennent leurs habitudes.
- Sans effet sur les mobs pacifiques et fuyards. Un tir déjà parti continue vers celui qu'il visait.
- Nouvelle maîtrise : +10 % de durée au niveau 100 (chiffre de Claude).

## Étape 47e : Tonneaux infinis du Chasseur (30/12/2026, à tester par Ced)
- S'active et se désactive avec sa touche, 10 à 6 de Flux par seconde. Tant qu'elle est active, aucun tonneau n'a de recharge ; un double appui fait pendant un tonneau lance le suivant dès la fin du premier. Désactivée, la recharge normale revient.
- Pas de maîtrise à elle : ses tonneaux font monter celle du tonneau.

## Étape 47f : Rafale du Chasseur (30/12/2026, à tester par Ced)
- Pendant 10 à 15 s, le canon tire 1,5 à 2 fois plus vite selon le rang. Les missiles ne changent pas.
- Dans le tableau, Puissance est maintenant du réact, comme partout ailleurs (33 à 50 % de temps en moins entre deux balles) ; l'effet est le même qu'avec les anciens chiffres (50 à 100 % plus vite).
- Question posée à Ced : compter la Rafale dans le plafond de 50 de réact ? En attendant, elle s'ajoute en plus.
- Nouvelle maîtrise : +10 % de durée au niveau 100 (chiffre de Claude).

## Étape 47g : Mines du Bombardier (30/12/2026, à tester par Ced)
- 2 à 6 mines lâchées d'un coup derrière l'avion, une tous les 30 m, un peu à droite puis un peu à gauche. Chacune explose quand un ennemi passe à moins de 40 m et blesse tous ceux à moins de 60 m ; elle disparaît au bout de 20 s.
- Dégâts du tableau (120 à 180) plus l'attaque de l'avion et des buffs. Ni le poseur ni sa formation ne les déclenchent ; un tonneau passe au travers.
- Ne marche pas posé. Boule rouge en forme provisoire. Réglages : `FIkkiMineSettings`.
- Nouvelle maîtrise : +10 % de dégâts au niveau 100 (chiffre de Claude).
- Plus aucune compétence du tableau n'est marquée Bientot : les 26 sont codées.
