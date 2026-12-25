# État du projet (point de reprise, 22/12/2026 soir)

Fichier à lire en premier dans un nouveau fil, avec `CLAUDE.md`, `CONCEPTION.md` (plan section 8), `ARCHITECTURE.md` et `JOURNAL.md` (le détail de chaque étape).

## Où on en est
- Branche `main` = tout ce qui est validé par Ced : étapes 0 à 24, 25a (zones dans Zones.csv et Portails.csv), 26a et 26b (la ville, ses boutiques et le coffre commun), 27 (accueil et choix du personnage) et les correctifs du premier test à deux. Dernière release : **0.11** (`J:\DEV\CLAUDE\ProjectIkki_Release\ProjectIkki-0.11-Windows.zip`).
- Fait : vol arcade, caméra, viseur, verrouillage, canon, missiles, relief, réseau (héberger/rejoindre par Steam), menu, hangar, portails, inventaire, objets et boutiques, craft, mobs (fiches `Mobs.csv`, groupes, attaques BOULE/MISSILE/KAMIKAZE), compétences (touche K, barre 1 à 0).
- Étapes 23 (niveaux par avion, points, Restat payant, fenêtre à onglets) et 24 (jauge de Flux, compétences achetées par avion, groupes, icône commune game-icons.net avec lettres et LV.N) validées.

- Étape 25a (zones et portails dans `Data/Zones.csv` et `Data/Portails.csv` : relief, plateaux, couleurs, soleil, brume ; arrivée devant le portail du retour) validée le 22/12 à 23h25.
- Étapes 26a (la ville, on y marche avec Manny ou Quinn) et 27 (accueil, personnages, une progression chacun) fusionnées dans main le 23/12 à la demande de Ced.
- Étape 26b (boutiques encastrées et marchands dans `Data/Boutiques.csv`, coffre commun) validée le 23/12 à 0h24, dans main. Bouton Hangar de l'accueil et ancienne page retirés, portail bleu de la ville renommé « Accueil » : validé le 23/12 à 0h32, dans main. Ensuite, au feu vert de Ced : 26c, les départs (plan dans `CONCEPTION.md` section 8, point 26). 25b (décor des zones) mise de côté.
- Menu Échap (Reprendre, Retour à l'accueil, Quitter le jeu) et reprise là où on a quitté (`UIkkiPlaceMemory`) : validés le 25/12 à 17h00, dans main ; pas encore dans une release.

## Reste à tester
- Rejouer à deux (release 0.11) : bouton Rejoindre, points gris des joueurs, se voir marcher en ville, portails en groupe.

## Prochaines étapes possibles (à choisir avec Ced, une à la fois)
- Équilibrage (XP, stats, mobs), deux zones bien différentes, ville où l'on marche, compétences pour les mobs, vrais modèles 3D.

## Façon de travailler
- Claude code dans le cloud, pousse une branche `etape-N` ; une session Remote Control sur le PC de Ced récupère et compile (Ced ferme Unreal avant). Ced teste, puis Claude avance `main`.
- Release : RunUAT BuildCookRun Shipping vers `ProjectIkki_Release\<version>`, `steam_appid.txt` (480) à côté de l'exe, `CREDITS.md` ajouté à la main (licence des icônes), vérifier qu'il n'y a ni secret ni le fichier de notes de Ced.
