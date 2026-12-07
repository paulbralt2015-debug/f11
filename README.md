# Classic Video Player

Lecteur vidéo Windows avec rendu composite NTSC en temps réel, comparaison original/filtré, modes de ratio et export MP4.

## Commandes
- **TAB** : activer/désactiver le rendu Classic
- **Espace** : lecture/pause
- **F11** : basculer le plein écran
- **Échap** : quitter le plein écran
- **Comparer** : original à gauche, rendu Classic à droite

## Rendu Classic
Le shader reconstruit un signal composite à partir des composantes YIQ sur un voisinage horizontal, puis le démodule. Il ajoute une légère réponse de lignes, du grain de signal et un contraste analogique modéré. C'est une interprétation vidéo NTSC inspirée du rendu composite du projet pRizz/Iron-Sights, pas une émulation matérielle exacte du N64/VI.

## Ratio d'image
- **Auto** : conserve le rapport d'image de la vidéo
- **4:3** : affiche la vidéo dans un cadre 4:3
- **16:9** : affiche la vidéo dans un cadre 16:9
- **Étendu** : remplit toute la zone, avec déformation éventuelle

## Restauration audio analogique (inversion spectrale 12,8 kHz)

Le lecteur inclut un traitement audio hors ligne pour les enregistrements dont le son a été brouillé par inversion spectrale autour d'une porteuse proche de 12,8 kHz.

Réglages disponibles :
- **Fréquence porteuse** : 10 à 16 kHz (défaut 12 800 Hz)
- **Phase** : -180° à +180° pour ajuster la démodulation à l'enregistrement
- **Passe-bas** : filtre activable/désactivable, coupure réglable de 3 à 12 kHz (défaut 10 kHz)

Le traitement multiplie chaque canal par une porteuse sinusoïdale régénérée, puis applique un filtre passe-bas pour récupérer la bande audio. Un limiteur évite les crêtes excessives.

- **Exporter audio restauré** : crée un fichier WAV PCM 48 kHz.
- **Appliquer à l'export vidéo** : active la restauration audio lors de l'export MP4 (audio réencodé en AAC). Si la case est décochée, la piste audio originale est copiée sans modification.

FFmpeg doit être installé et accessible dans le PATH, ou son exécutable ffmpeg.exe peut être sélectionné. Ce traitement est un désembrouillage hors ligne : la lecture en temps réel n'est pas modifiée. Il convient aux enregistrements utilisant effectivement une inversion spectrale compatible avec une démodulation autour de 12,8 kHz ; tous les brouillages audio analogiques ne sont pas identiques.

## Format et taille d'image à l'export

Les menus d'export permettent de choisir le cadrage **Original, 4:3, 16:9 ou 1:1**, ainsi que la hauteur de sortie **Source, 480p, 720p, 1080p, 1440p ou 2160p**. Le cadrage fixe recadre l'image sans l'étirer ; la taille choisie conserve le rapport du cadrage et utilise une largeur paire compatible avec H.264. Le choix Source conserve la définition d'origine.

## Export MP4
Le bouton **Exporter la vidéo** crée un fichier MP4 avec un traitement NTSC analogique hors ligne (adoucir/décaler légèrement la chrominance, contraste/saturation et bruit subtil). L'audio d'origine est copié sans réencodage.

FFmpeg doit être installé et accessible dans le PATH, ou son exécutable `ffmpeg.exe` peut être sélectionné lorsque le lecteur le demande. Le rendu d'export est une approximation FFmpeg du look Classic en temps réel : il n'exécute pas le shader OpenGL pixel pour pixel.

## Compilation (Windows 10/11 x64)
Dépendances : Qt 6.8.3 MSVC 2022 64-bit, CMake 3.21+, Visual Studio 2022 C++ et pilote OpenGL 3.3 Core.

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build build --config Release
```

Le binaire se trouve dans `build\Release\ClassicVideoPlayer.exe`. Le workflow GitHub Actions Windows publie le ZIP compilé dans les artefacts.


## Rotation réelle de la vidéo

Le menu **Rotation** propose 0°, 90°, 180° et 270°. Cette rotation est appliquée aux pixels des images pendant l'export MP4 via les filtres FFmpeg `transpose`, `hflip` et `vflip` : elle est donc permanente dans le fichier exporté et ne dépend pas de l'orientation de l'écran ou de la fenêtre du lecteur. Les rotations de 90° et 270° inversent la largeur et la hauteur. La rotation ne modifie pas le fichier source.
