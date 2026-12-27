# Wanted / Avis de recherche

Recréation en C99 du mini-jeu « Wanted! » de la DS, avec raylib 5.5 : trouver le
personnage de l'affiche dans la foule avant la fin du chrono. Dépôt public, pour
montrer le code. Règles, touches et compilation par plateforme : voir `README.md`.

## Commandes

```
cmake -B build && cmake --build build   # Internet requis la première fois (raylib)
./Wanted-Mac                            # ou Wanted-Windows.exe, Wanted-Linux
```

La compilation crée le lanceur à la racine. `Wanted-Mac` (Intel + Apple) et
`Wanted-Windows.exe` sont versionnés : les recompiler tous les deux après un
changement du code (commande Windows depuis un Mac : voir `README.md`).

Pas de tests automatiques : vérifier en compilant puis en jouant.

## Code

Tout est dans `src/main.c` (environ 1 300 lignes), dans cet ordre : réglages
(`#define`), état global, ressources et dessin, sons, tableaux, interface et
record, `main`.

- **États** (`Etat`) : `E_TITRE` → `E_ROULEMENT` (affiche révélée) → `E_JEU` →
  `E_TROUVE` (niveau suivant) ou `E_FIN`. Pause et règles sont des drapeaux à
  part (`enPause`, `reglesOuvertes`) qui figent le jeu.
- **Niveaux** (`construireNiveau`) : 1 à 4 = grilles fixes ; ensuite, un `Mode`
  au hasard, jamais deux fois de suite le même. Trolls (mauvaise couleur) dès le
  niveau 30, foule d'une seule couleur dès 60, les deux ensemble dès 100.
  À chaque niveau, 1 chance sur 1000 (`CHANCE_WALTER`) que la cible soit `WALTER`,
  personnage secret jamais présent dans la foule.
- **Coordonnées** : écran virtuel de 1280x720 mis à l'échelle. Les visages sont
  en coordonnées de zone de jeu : ajouter `LARG_PANNEAU` à x pour l'écran.
- **Le monde boucle** : utiliser `boucler`, `distanceTorique` et
  `dessinerVisageBoucle`.
- **Ordre de `visages[]`** = ordre d'affichage. La cible est remontée dans la
  pile jusqu'à être assez visible.
- **Sons** : effets synthétisés dans `chargerSons` ; seule la musique est un fichier.
- **Record** : `record.txt`, à côté du programme.

## À respecter

- Noms et commentaires en français, sans accents dans les commentaires du code.
  Textes affichés avec accents (fichier en UTF-8).
- L'ordre de `Perso` doit suivre `RECTS_VISAGES`, `RECTS_AFFICHES` et `FICHIERS_TROLLS`.
- Un fichier manquant dans `Assets/` ne doit jamais faire planter le jeu.
- Garder la compatibilité Mac, Windows (MinGW et MSVC, OpenGL 2.1) et Linux.

- Aucun chemin absolu ni personnel dans les fichiers publiés, lanceurs compris :
  les ressources se cherchent avec `cheminRessource`.

## Publication

`Assets/` contient des éléments de Nintendo et des polices de tiers, publiés par
choix de l'auteur et crédités dans `README.md` (mentions légales, à garder à jour).
N'y mettre que des fichiers utiles. Aucun secret dans le code : `.env` est
ignoré, et le jeu ne le lit pas.
