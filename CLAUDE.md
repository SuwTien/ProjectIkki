# Project Ikki : règles pour Claude

Jeu d'avion arcade en Unreal Engine 5.9, C++. Le design du jeu est dans `CONCEPTION.md`, la carte du code dans `ARCHITECTURE.md`, l'historique des étapes dans `JOURNAL.md`. Les relire au début de chaque séance.

## Règles de code (consigne de Ced)
- Très modulaire : une classe = une responsabilité, fichiers courts (~300 lignes max), préfixe `Ikki`.
- Jamais deux fois la même fonction : chercher dans le code avant d'en écrire une. Les calculs communs vont dans les bibliothèques partagées de `Core/`.
- Chaque comportement de l'avion est un `UActorComponent` ; le Pawn ne fait qu'assembler.
- Réglages (vitesses, délais, stats des classes C/B/S/T) dans des Data Assets, pas en dur.
- Penser réplication dès le départ (serveur qui fait autorité). **Priorité n°1 : un jeu en ligne fluide**, avant les graphismes. L'esquive vue sur l'écran du joueur doit compter (voir CONCEPTION.md section 9).
- C++ d'abord ; Blueprints seulement pour brancher des assets et régler des valeurs.
- Noms et univers originaux : le jeu s'inspire d'AirRivals mais n'en reprend aucun nom.
- Avancer par petites étapes (plan dans `CONCEPTION.md`, section 8). Ne pas coder une étape sans l'accord de Ced. Il teste chaque étape.

## Arborescence
- `Source/ProjectIkki/Core/` : Game Mode, Player Controller, bibliothèques partagées
- `Source/ProjectIkki/Flight/`, `Camera/`, `Combat/`, `World/`, `Network/`, `Data/`, `UI/` : voir `ARCHITECTURE.md`
- `Outils/Maps/` : scripts qui fabriquent les maps. **Avant toute nouvelle map, lire `Outils/Maps/GUIDE_MAPS.md`** (méthode, règles, pièges).

## Compiler (Windows, PC de Ced)
```
"<UE_5.9>\Engine\Build\BatchFiles\Build.bat" ProjectIkkiEditor Win64 Development -Project="J:\DEV\CLAUDE\ProjectIkki\ProjectIkki.uproject" -WaitMutex
```
Fermer l'éditeur avant de compiler, sinon Live Coding bloque la compilation.

## Git
- Dépôt GitHub public `ProjectIkki` : ne jamais commiter de secret.
- Un commit par étape validée par Ced. `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` sont ignorés.

## Crédits (règle de Ced, 27/12/2026)
- Pas de release sans les crédits : tout modèle, image, police ou son d'un autre auteur présent dans le jeu est cité dans `CREDITS.md` (auteur, lien, licence, modifications), copié à côté de l'exe dans la release, et sur la ligne de crédits de l'accueil (`SIkkiHomePage`).

## Pièges connus
- Compilation « unity » : plusieurs .cpp sont collés ensemble. Deux constantes de même nom dans des namespaces anonymes de fichiers différents entrent en collision : leur donner un nom propre au fichier (ex. `WarpGameMap`, `InventorySlotName`).
- Unreal 5.9 est installé dans `J:\UNREAL\UE_5.9` ; seul 5.6 est inscrit dans le registre Windows.
- Compiler échoue avec « Live Coding is active » si l'éditeur est ouvert : demander à Ced de fermer Unreal.
- Le dépôt local du PC est la référence ; Claude travaille depuis une copie cloud et pousse une branche `etape-N`, que le PC récupère.
- Steam (appli test 480) : en Shipping, mettre un `steam_appid.txt` contenant `480` à côté de l'exe (`ProjectIkki\Binaries\Win64\`) dans la release, sinon Steam relance l'appli 480 (Spacewar). Steam ne marche pas dans l'éditeur : tester à plusieurs dans l'éditeur passe par le réseau IP.
- Le plugin AndroidFileServer est désactivé dans le .uproject : sinon l'éditeur écrit un SecurityToken dans `Config/DefaultEngine.ini`, à ne jamais pousser sur le dépôt public.
- Maillage construit par le code (`UProceduralMeshComponent`) avec collision : redéfinir `GetMeshId` avec une empreinte du contenu, comme `UIkkiTerrainComponent`. Sinon l'éditeur ressert depuis son cache (DDC) la collision d'un ancien maillage, sans aucune erreur.
- Le HUD est redessiné à chaque image affichée : ne rien y créer ni charger (texture, matériau, objet) sans le garder. Une image de `Data/` passe par `IkkiIconLibrary::LoadDataTexture`, qui ne la charge qu'une fois.
