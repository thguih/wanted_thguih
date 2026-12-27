# Wanted / Avis de recherche

Top 3 jeux de mon enfance pour la nintendo ds, je l'ai refait en c pour le fun.
Retrouve le personnage recherché dans la foule avant la fin du minuteur.
Jeu en C avec [raylib](https://www.raylib.com), par Théo Guindon.

## Lancer le jeu

Les lanceurs sont à la racine du dépôt, rien à installer :

- **Windows (64 bits) :** double-clic sur `Wanted-Windows.exe`.
- **Mac (macOS 11 ou plus, Intel et Apple) :** double-clic sur `Wanted-Mac`.
  Une fenêtre de Terminal s'ouvre en même temps, c'est normal.

Le dossier peut être placé n'importe où. Garde les lanceurs à côté du dossier
`Assets` (voir plus bas).

## Jouer

| Touche | Action |
|---|---|
| Clic gauche | Choisir un visage |
| Entrée ou Espace | Commencer / rejouer |
| P ou Échap | Pause |
| Q (pendant la pause) | Revenir au menu principal |
| Clic sur « Règles » | Afficher ou cacher les règles (le jeu est figé) |
| M | Couper le son |
| F ou F11 | Plein écran |

Le chrono commence à 10 s, avec un maximum de 60 s. Bon clic : +5 s. Erreur : -10 s.

## Important : le dossier `Assets`

Le programme cherche ses images, ses polices et sa musique dans un dossier
`Assets` placé **à côté du programme** ou dans le dossier juste au-dessus.
Sans lui, le jeu s'ouvre, mais les visages sont invisibles.

Le dépôt fournit les images, les polices et la musique du jeu, qui ne
m'appartiennent pas toutes (voir les mentions légales).

## Compiler

Il faut CMake (3.16 ou plus), un compilateur C et Internet la première fois :
raylib est téléchargé automatiquement. Lance les commandes à la racine du projet :
le lanceur y est créé ou remplacé.

### Mac (macOS 11 ou plus)

```
xcode-select --install
brew install cmake
cmake -B build
cmake --build build
./Wanted-Mac
```

Si macOS bloque le programme sur un autre Mac : clic droit > Ouvrir, ou
Réglages Système > Confidentialité et sécurité > Ouvrir quand même.

### Windows (10 ou 11, 64 bits)

Installe CMake et Visual Studio avec « Développement Desktop en C++ », puis :

```
cmake -B build
cmake --build build --config Release
Wanted-Windows.exe
```

Si SmartScreen affiche un avertissement (programme
non signé) : Informations complémentaires > Exécuter quand même.

### Créer le `.exe` Windows depuis un Mac

```
brew install mingw-w64
cmake -B build-windows -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres
cmake --build build-windows
```

### Linux (Debian / Ubuntu)

```
sudo apt install build-essential cmake libasound2-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev libwayland-dev libxkbcommon-dev
cmake -B build
cmake --build build
./Wanted-Linux
```

## Ce qui a été testé

- **Mac Apple Silicon :** oui.
- **Windows 8.1, 10 et 11 :** simulés avec Wine 11, pas encore sur un vrai PC.
- **Visual Studio et Linux :** pas encore.

## En cas de problème

- **Visages invisibles ou pas de musique :** le dossier `Assets` est mal placé.
- **La fenêtre ne s'ouvre pas :** mets à jour le pilote de la carte graphique.
- **Remettre le record à zéro :** supprime `record.txt`, à côté du programme.

## Mentions légales

Ce jeu est un projet de fan, fait pour le plaisir et pour apprendre. Il est
gratuit et sans but commercial : aucune vente, publicité ni don.

- **Aucun lien avec Nintendo.** Ce projet n'est ni affilié à Nintendo, ni
  approuvé ou commandité par Nintendo.
- **Les images et les sons ne m'appartiennent pas.** Les personnages, les images,
  la musique et les sons d'origine, ainsi que les noms et marques (Mario, Luigi,
  Wario, Yoshi, New Super Mario Bros., Nintendo DS), appartiennent à Nintendo et à
  leurs propriétaires respectifs.
- **Des images de Nintendo sont dans le dépôt** (dossier `Assets`) : la planche des
  têtes et des affiches, trouvée en ligne, l'icône, et les affiches `Wanted_*.png`,
  qui en sont des versions recolorées. Je n'en revendique aucun droit.
- **Walter White** (`walterwhite.png`, `Walter.png` et `Wanted_Walter.png` dans
  `Assets`) est un personnage de la série *Breaking Bad*, qui appartient à ses
  propriétaires respectifs. Son affiche reprend le décor de celles de Nintendo.
  Je n'en revendique aucun droit.
- **La musique** (`Assets/BGM.mp3`) n'est pas de moi non plus : elle appartient à
  Nintendo et je n'en revendique aucun droit.
- **Les polices ne sont pas de moi non plus :**
  - `SupeDS.ttf` : [Super Mario DS (Original)](https://fontstruct.com/fontstructions/show/1896900/super-mario-ds-original-1),
    © 2021 SonicFontsHD Monz, sous [Open Font License](https://openfontlicense.org)
    selon les informations du fichier.
  - `MarioFont.ttf` : « Super Mario 256 », police de fan. Le fichier n'indique
    aucune licence ; tous les droits restent à son auteur.
- **Mon code** est sous [licence MIT](LICENSE). Elle ne couvre que le code : ni les
  personnages, images, sons et marques de Nintendo, ni les polices, ni raylib.
- **raylib** est © 2013-2024 Ramon Santamaria (@raysan5), sous
  [licence zlib](https://github.com/raysan5/raylib/blob/5.5/LICENSE).
- Le jeu est fourni tel quel, sans aucune garantie.

**Titulaires de droits :** si un élément pose problème, ouvrez une « issue » sur
ce dépôt et il sera retiré rapidement.

*Unofficial, non-commercial fan project, not affiliated with or endorsed by
Nintendo. All related characters, images, music and trademarks belong to their
respective owners. The character images and music in `Assets` belong to Nintendo and the
fonts to their authors. They are not covered by the MIT license, and will be removed
on request.*
