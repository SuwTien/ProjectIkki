# Architecture du code

À mettre à jour à chaque étape.

## Module `ProjectIkki` (Source/ProjectIkki)
| Fichier | Rôle |
|---|---|
| `ProjectIkki.Build.cs` | Dépendances : Core, CoreUObject, Engine, InputCore, EnhancedInput. Le dossier du module est dans le chemin d'inclusion (`#include "Core/..."`). |
| `ProjectIkki.cpp/.h` | Déclaration du module principal. |
| `Core/IkkiGameMode` | Mode de jeu par défaut (vide pour l'instant). |

## Configuration
- `Config/DefaultEngine.ini` : `AIkkiGameMode` est le mode de jeu par défaut.
- `Config/DefaultInput.ini` : Enhanced Input activé.

## À venir (étape 1)
- `Flight/IkkiAircraftPawn` et `Flight/IkkiFlightComponent`, `Core/IkkiPlayerController`.
