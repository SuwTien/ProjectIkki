# Project Ikki : règles pour Claude

Jeu d'avion arcade en Unreal Engine 5.9, C++. Le design du jeu est dans `CONCEPTION.md`, la carte du code dans `ARCHITECTURE.md`, l'historique des étapes dans `JOURNAL.md`. Les relire au début de chaque séance.

## Règles de code (consigne de Ced)
- Très modulaire : une classe = une responsabilité, fichiers courts (~300 lignes max), préfixe `Ikki`.
- Jamais deux fois la même fonction : chercher dans le code avant d'en écrire une. Les calculs communs vont dans les bibliothèques partagées de `Core/`.
- Chaque comportement de l'avion est un `UActorComponent` ; le Pawn ne fait qu'assembler.
- Réglages (vitesses, délais, stats des classes C/B/S/T) dans des Data Assets, pas en dur.
- Penser réplication dès le départ (serveur qui fait autorité).
- C++ d'abord ; Blueprints seulement pour brancher des assets et régler des valeurs.
- Noms et univers originaux : le jeu s'inspire d'AirRivals mais n'en reprend aucun nom.
- Avancer par petites étapes (plan dans `CONCEPTION.md`, section 8). Ne pas coder une étape sans l'accord de Ced. Il teste chaque étape.

## Arborescence
- `Source/ProjectIkki/Core/` : Game Mode, Player Controller, bibliothèques partagées
- `Source/ProjectIkki/Flight/`, `Camera/`, `Weapons/`, `Data/`, `UI/` : voir `ARCHITECTURE.md`

## Compiler (Windows, PC de Ced)
```
"<UE_5.9>\Engine\Build\BatchFiles\Build.bat" ProjectIkkiEditor Win64 Development -Project="J:\DEV\CLAUDE\ProjectIkki\ProjectIkki.uproject" -WaitMutex
```
Fermer l'éditeur avant de compiler, sinon Live Coding bloque la compilation.

## Git
- Dépôt GitHub public `ProjectIkki` : ne jamais commiter de secret.
- Un commit par étape validée par Ced. `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` sont ignorés.

## Pièges connus
- (à compléter au fil des étapes)
