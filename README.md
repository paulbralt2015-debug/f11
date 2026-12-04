# Classic Video Player

Lecteur vidéo Windows autonome avec un filtre composite NTSC en temps réel,
adapté du passage de rendu composite du projet pRizz/Iron-Sights.

## Commandes

- **TAB** : activer/désactiver le filtre Classic
- **Espace** : lecture/pause
- **F11** : plein écran
- **Comparer** : image originale à gauche, image filtrée à droite

## Dépendances

- Windows 10/11 x64
- Qt 6.8.3 avec le kit MSVC 2022 64-bit
- CMake 3.21 ou plus récent
- Visual Studio 2022 avec les outils C++ x64
- GPU/pilote compatible OpenGL 3.3 Core

## Compilation locale (Visual Studio 2022, sans Ninja)

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build build --config Release
```

L'exécutable se trouve dans `build\Release\ClassicVideoPlayer.exe`.

## Formats vidéo

La lecture et les codecs disponibles dépendent du backend Qt Multimedia et de
la version de Qt installée. La compilation ne garantit pas que chaque conteneur
ou codec sera pris en charge sur chaque machine.

## Limites du filtre

Le shader est une adaptation destinée à appliquer l'effet aux pixels d'une
vidéo standard. Il ne reproduit pas bit à bit le pipeline N64/VI du jeu :
l'échelle de pixels, le suréchantillonnage, le MSAA et certains paramètres du
rendu original diffèrent.

## Build automatique

Chaque push sur `main` lance le workflow Windows de GitHub Actions. Le ZIP
compilé est publié dans les artefacts du workflow.

Voir le workflow dans `.github/workflows/windows-build.yml`.
