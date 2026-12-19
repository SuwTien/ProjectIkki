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
