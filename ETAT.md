# État du projet (point de reprise, 21/12/2026)

Fichier à lire en premier dans un nouveau fil, avec `CLAUDE.md`, `CONCEPTION.md` (plan section 8), `ARCHITECTURE.md` et `JOURNAL.md`.

## Où on en est
- Branche `main` = tout ce qui est validé par Ced (étapes 0 à 13). Dernière release : **0.6** (`J:\DEV\CLAUDE\ProjectIkki_Release\ProjectIkki-0.6-Windows.zip`, et dézippée dans `ProjectIkki_Release\0.6\Windows`).
- Fait et validé : vol arcade (vitesses, boost à réserve, tonneau, mode libre, retour à l'horizon), caméra (R), viseur, verrouillage, canon, missiles, anneaux de course, relief généré par le code (montagnes jusqu'à 2000 m).
- Réseau : 9a (se voir voler à deux) validé. 9b (combat en ligne : vie, canon, réapparition) intégré mais **mal testé** (avion sous le terrain en ligne).
- Étape 10 : menu d'accueil (Héberger, Rejoindre, Jouer seul, Réglages, Quitter), charte graphique `UI/Kit`, Steam (liste d'amis, rejoindre un ami, appli test 480), réglages en onglets Graphismes / Gameplay / Touches.
- Étape 11 : page Hangar (vaisseau au centre, équipement, boutiques).
- Étape 12 : portails. Deux zones (Vallée verte, Canyon rouge), portail violet vers l'autre zone, doré vers la ville (= le menu pour l'instant). Validé le 20/12.
- Étape 13 : inventaire (touche I, 5 cases d'équipement + sac de 30, glisser-déposer, sauvegardé sur le PC). Objets dans des fichiers Excel `Data/Objets/*.csv` (racine du projet, pas `Content/`, sinon l'éditeur propose de les importer). Chaque boutique liste son type. Validé le 20/12.

## Reste à tester
- Vrai test Steam à deux PC avec la release (0.5 ou 0.6), quand le frère de Ced est dispo.
- Combat en ligne (9b) une fois l'avion sous le terrain corrigé.

## Prochaines étapes possibles (à choisir avec Ced, une à la fois)
- Corriger « avion sous le terrain » en ligne, puis missiles en ligne ; 9c (deux PC), 9d (contrôles du serveur).
- Objets : effet sur l'avion (Valeur), achat en boutique, restriction par classe C/B/S/T, plusieurs niveaux, copier-coller dans l'inventaire. Un objet ajouté au CSV apparaît en boutique mais pas dans le sac déjà sauvegardé.
- Hub : vraie ville simple où l'on marche, avec boutiques.
- Touches modifiables, réglages (réserve de boost, portée de verrouillage).
- Vrais modèles 3D, classes d'avions.

## Façon de travailler
- Claude code dans le cloud, pousse une branche `etape-N` ; une session Remote Control sur le PC de Ced récupère et compile (Ced ferme Unreal avant). Ced teste, puis Claude avance `main`.
- Release : RunUAT BuildCookRun Shipping vers `ProjectIkki_Release\<version>`, `steam_appid.txt` (480) à côté de l'exe, vérifier qu'il n'y a ni secret ni le fichier de notes de Ced.
