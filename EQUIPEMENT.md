# Stats, équipement et progression : la mécanique

Discussion avec Ced du 27/12/2026, à partir de ses deux fiches d'exemple (chasseur et support de niveau 10). Ici, on décrit **comment ça marche** ; les chiffres sont des exemples, à régler en jouant. **Rien n'est encore codé.**

Chaque règle porte son état : **Décidé** (dit par Ced, ou proposé puis accepté), **Fiche** (écrit dans ses fiches, pas rediscuté), **À confirmer** (proposition de Claude, ou désaccord avec `CONCEPTION.md`).

## 1. L'idée

- **Décidé** : le joueur va chercher des petits bonus un peu partout pour arriver à une grosse évasion, une grosse attaque ou une grosse défense.
- **Fiche** : c'est l'avion qui fait la puissance ; les points du pilote ne donnent qu'un petit bonus.

## 2. Le calcul : tout s'additionne

- **Décidé** : les bonus s'additionnent, ils ne se multiplient jamais entre eux.
- Stat en points (évasion, défense, vie, bouclier, Flux) : vaisseau + pilote + pièces. Exemple : 30 + 20 = 50 d'évasion.
- Bonus en % : on additionne tous les %, puis on les applique une fois à la valeur de base. Exemple : missile à 150, +10 % et +10 % = 180 (et non 181,5).
- Sources : vaisseau, bonus de classe, points du pilote, maîtrises, bonus de chaque pièce, buffs des compétences.
- **À confirmer** : garder les plafonds de `CONCEPTION.md` (90 % d'évasion, 85 % de dégâts en moins).
- **À confirmer** : l'attaque, la vitesse et la maniabilité du vaisseau s'écrivent en % et s'ajoutent au reste (1,3 devient +30 %, 0,7 devient -30 %). L'attaque du vaisseau joue sur les dégâts des armes, même sans point placé.

## 3. Le vaisseau (l'armure)

- **Fiche** : il donne la classe, un bonus de classe, la vie, les boucliers, le Flux et sa recharge, l'évasion, la défense, la vitesse, la maniabilité, et un coefficient pour chacune des 8 stats à points.
- **Décidé** : les vaisseaux de chasseur ont une meilleure attaque que ceux de support.
- **À confirmer** : le poids, cité par Ced, joue sur l'accélération et le freinage.
- **À confirmer** : nombre de cases. Les fiches en ont 5 (moteur, radar, canon, missile, module bouclier/vie) ; l'étape 31c en prévoit 6 (bouclier et blindage séparés).

## 4. Les pièces

| Pièce | Qui peut la monter | État |
|---|---|---|
| Canon | Tank : les siens seulement. Autres classes : catalogue commun | Décidé pour le tank, Fiche pour les autres |
| Missile | Tank : les siens. Bombardier : les siens. Chasseur et support : les mêmes | Décidé |
| Moteur | Les mêmes pour toutes les classes, plus quelques moteurs réservés (exemple : un moteur de support avec la vitesse zéro) | Décidé |
| Radar | Radars de la classe | Fiche |
| Module | Bouclier, vie, ou un mélange des deux | Fiche |

- Chasseur et support ont les mêmes missiles ; le chasseur frappe plus fort grâce à son vaisseau et à ses bonus, comme Frenzy (**Décidé**).
- **Fiche** : un moteur a quatre vitesses (lente, normale, maximale, boost), chacune avec sa maniabilité. On tourne le mieux à vitesse normale. Il a aussi une accélération et une jauge de boost (réserve, vidage, recharge).
- **À confirmer** : vitesse zéro = l'avion reste sur place en l'air, sans caler, avec une contrepartie (vitesse maximale plus basse).
- **À confirmer** : les « missiles spéciaux » ouverts à tous le sont-ils aussi pour le tank et le bombardier ?

Stats d'une arme (**Fiche**) : tirs et munitions par tir, dégâts, probabilité de toucher, cadence (canon) ou temps de recharge (missile), portée, angle de ciblage. En plus pour le missile : vitesse et angle de braquage. Radar : portée d'apparition du carré, portée de ciblage.

## 5. Préfixe, suffixe et enchantes

- **Décidé** : chaque item peut avoir un préfixe, un suffixe et des enchantes. L'armure s'enchante aussi.
- **À confirmer** : préfixe et suffixe sont tirés au hasard quand l'objet tombe (0 ou 1 de chaque) ; préfixe plutôt offensif, suffixe plutôt défensif ou utilitaire.
- **Décidé** : à chaque enchante, le joueur choisit la stat.

| Item | Stats qu'on peut enchanter | État |
|---|---|---|
| Armure (vaisseau) | vie, évasion, défense, bouclier | Décidé |
| Canon, missile | attaque (dégâts), cadence (« réact »), précision, angle de ciblage | Décidé |
| Moteur | vitesse, maniabilité, accélération, boost | À confirmer |
| Radar | portée de ciblage, portée d'apparition du carré | À confirmer |
| Module | vie, bouclier | À confirmer |

- **Décidé** : une enchante ratée ne fait perdre ni l'item, ni un niveau ; elle coûte les matériaux et les crédits de l'essai. Un réglage « niveaux perdus », à 0 au départ, permettra de durcir plus tard.
- **À confirmer** : on peut mélanger les stats sur un même item, dans la limite d'un nombre d'enchantes (par exemple 10).

## 6. Le pilote

- **Fiche** : 1 point par niveau, à placer dans 8 stats : attaque, précision, cadence, défense, évasion, vie, bouclier, Flux.
- **À confirmer** : le point passe par le coefficient du vaisseau quand on le place (20 points d'évasion = +30 dans le Falcon, +16 dans l'Aegis), puis tout s'additionne. L'autre choix : +20 partout.
- **À confirmer** : `CONCEPTION.md` dit 5 points par niveau, et l'étape 31b prévoit des multiplicateurs « à la place des points ». Les fiches gardent les deux.
- **À confirmer** : les fiches ont un niveau global du pilote, qui débloque les avions ; `CONCEPTION.md` dit que chaque avion monte séparément, sans niveau de joueur.

### Maîtrises à l'usage

- **Fiche** : elles montent en se servant de l'action, vite au début, lentement à la fin, jusqu'à un plafond. Elles suivent le pilote d'un avion à l'autre.

| Maîtrise | Plafond (exemple) |
|---|---|
| Canon, missiles | +15 % dégâts et précision |
| Tonneau (roulade) | -30 % de temps de recharge |
| Frenzy | +10 % dégâts |
| Soin | +20 % de soin |
| Bouclier d'équipe, recharge de Flux | +15 % d'effet |
| Marche arrière | +25 % de vitesse de recul, -20 % de recharge, -20 % de Flux |

- **À confirmer** : ce qui compte comme un usage (un tonneau dans le vide, ou seulement un tir esquivé ?), pour qu'on ne monte pas en répétant l'action sans jouer.

## 7. Encore à décrire

- L'ordre du calcul d'un tir : probabilité de toucher de l'arme, précision, évasion de la cible ; un seul tirage au hasard ou deux. Le tonneau fait à temps évite toujours le missile (`CONCEPTION.md`, section 4).
- Le module et Frenzy : stats, effet, durée, coût en Flux.
- Des noms originaux : « Sidewinder » est le nom d'un vrai missile.

## 8. Ordre proposé pour le code (à valider par Ced, rien n'est commencé)

1. Chaque item garde ses propres bonus, jusque dans les sauvegardes. Aujourd'hui, le sac ne retient que le type et la quantité.
2. Une seule fonction qui additionne tous les bonus, dans `Core/`.
3. Armes par classe et moteurs communs.
4. Préfixes et suffixes, puis enchantes.
5. Maîtrises à l'usage.
