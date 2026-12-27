// jeu style New Super Mario Bros DS "Wanted!"
// But : Retrouver le personnage recherche dans la foule avant la fin du minuteur.
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
#endif

// ---------------------------------------------------------------- Reglages
#define LARG_VIRT              1280     // resolution virtuelle, mise a l'echelle de la fenetre
#define HAUT_VIRT              720
#define LARG_PANNEAU           320      // largeur du panneau de gauche (affiche + etoiles)
#define LARG_JEU               (LARG_VIRT - LARG_PANNEAU) // zone de jeu
#define HAUT_JEU               HAUT_VIRT
#define MAX_VISAGES            256
#define TEMPS_DEPART           10.0f
#define TEMPS_MAX              60.0f
#define TEMPS_BONUS            5.0f
#define TEMPS_MALUS            10.0f

#define NIVEAU_TROLLS          30       // des ce niveau, le recherche peut etre un troll (casquette d'un autre joueur)
#define NIVEAU_COULEUR         60       // des ce niveau, toute la foule peut avoir la couleur du recherche
#define NIVEAU_COULEUR_TROLL   100      // des ce niveau, les deux peuvent arriver en meme temps
#define CHANCE_PAS             10       // % de chance au depart, puis ajoutes tous les 10 niveaux...
#define CHANCE_MAX             40       // ...jusqu'a ce maximum
#define CHANCE_WALTER          1000     // a chaque niveau, 1 chance sur 1000 que le recherche soit Walter White

typedef enum {
    MARIO, LUIGI, WARIO, YOSHI, NB_PERSOS,      // NB_PERSOS = nombre de personnages normaux
    MARIO_VERT = NB_PERSOS, MARIO_JAUNE,
    LUIGI_ROUGE, LUIGI_JAUNE,
    WARIO_ROUGE, WARIO_VERT,
    YOSHI_ROUGE, YOSHI_JAUNE,
    FIN_TROLLS,                                 // les trolls vont de NB_PERSOS a FIN_TROLLS - 1
    WALTER = FIN_TROLLS,                        // personnage secret, jamais dans la foule
    NB_PERSOS_TOTAL                             // normaux + trolls + secret
} Perso;

typedef enum { M_IMMOBILE, M_CACHE, M_LIGNES, M_CHAOS, NB_MODES } Mode;

typedef enum { E_TITRE, E_ROULEMENT, E_JEU, E_TROUVE, E_FIN } Etat;

#define ROULEMENT_MIN          1.0f     // roulement de tambour : 1 s (arrivee directe) ou 3 s (un aller-retour de plus)
#define ROULEMENT_MAX          3.0f
#define RAYON_PROJ             134.0f   // un peu plus grand que l'affiche (128) : ne rogne jamais son bord
// Vitesse constante des projecteurs, en unites par seconde. C'est aussi leur distance maximale :
// 1 s du bord au centre, 1 s du centre au bord. Doit depasser 128 + RAYON_PROJ = 262 (noir complet au loin).
#define VITESSE_PROJ           268.0f
#define DUREE_TROUVE           1.35f
#define EXTRA_TROUVE           0.50f    // ecran jaune prolonge apres une reussite
#define CLIGNOTE_PERIODE       0.34f
#define CLIGNOTE_ALLUME        0.20f
#define CLIGNOTE_ETEINT        (CLIGNOTE_PERIODE - CLIGNOTE_ALLUME)
#define DUREE_CLIGNOTE_ERREUR  (CLIGNOTE_PERIODE * 6.0f)
#define FIN_IRIS_FERMETURE     0.65f
#define FIN_IRIS_MAINTIEN      0.35f
#define FIN_IRIS_CLOTURE       0.25f
#define FIN_NOIR_MAINTIEN      0.20f
#define FIN_DUREE_TOTALE       (DUREE_TROUVE + FIN_IRIS_FERMETURE + FIN_IRIS_MAINTIEN + FIN_IRIS_CLOTURE + FIN_NOIR_MAINTIEN)

typedef struct { float x, y, vx, vy, r, tempsClignote; Perso perso; } Visage;

static Visage visages[MAX_VISAGES]; // l'ordre du tableau = ordre d'affichage
static int nbVisages, cible;
static Perso recherche = NB_PERSOS_TOTAL;   // aucun
static Mode mode;
static int niveau, score, record;
static float tempsRestant;
static float tempsEmpilage;     // > 0 pendant l'animation d'empilage des 5 etoiles
static int empilageEnCours;     // 1 si la victoire actuelle declenche un empilage de 5
static Vector2 posTrouvee;
static float dureeRoulement;    // duree du roulement en cours

// Ressources chargees depuis Assets/
static Texture2D texPlanche;
static Texture2D texWalter;     // visage seul, hors de la planche
static Texture2D texAffiches[NB_PERSOS_TOTAL];
static RenderTexture2D rtProjecteurs;
static Font policeMario, policeSupeDS;
static int aPoliceMario, aPoliceSupe;
static Music musique;
static unsigned char *tamponMusiqueWav;
static int aMusique, musiqueEnLecture, musiqueEnPause;

// Coordonnees exactes dans Assets/DS DSi - New Super Mario Bros - Wanted.png (519x593)
static const Rectangle RECTS_VISAGES[NB_PERSOS_TOTAL] = {
    {   1, 452, 28, 32 },   // Mario
    {  34, 452, 25, 32 },   // Luigi
    {  64, 452, 30, 32 },   // Wario
    { 100, 452, 23, 32 },   // Yoshi
    // Trolls : rangees rouge (487), verte (522) et jaune (557)
    {   1, 522, 28, 32 },   // Mario vert
    {   1, 557, 28, 32 },   // Mario jaune
    {  34, 487, 25, 32 },   // Luigi rouge
    {  34, 557, 25, 32 },   // Luigi jaune
    {  64, 487, 30, 32 },   // Wario rouge
    {  64, 522, 30, 32 },   // Wario vert
    { 100, 487, 23, 32 },   // Yoshi rouge
    { 100, 557, 23, 32 },   // Yoshi jaune
    {   0,   0, 22, 32 },   // Walter White : dans Walter.png, pas dans la planche
};
static const Rectangle RECTS_AFFICHES[NB_PERSOS] = {
    {  33,  58, 192, 192 }, // Affiche de Mario, carre centre (192x192)
    { 294,  58, 192, 192 }, // Affiche de Luigi, carre centre
    {  33, 255, 192, 192 }, // Affiche de Wario, carre centre
    { 294, 255, 192, 192 }, // Affiche de Yoshi, carre centre
};
// Affiches des trolls et de Walter : un PNG de 256x192 chacune, dans l'ordre de Perso a partir de NB_PERSOS
static const char *FICHIERS_TROLLS[NB_PERSOS_TOTAL - NB_PERSOS] = {
    "Wanted_Mario_Vert.png",  "Wanted_Mario_Jaune.png",
    "Wanted_Luigi_Rouge.png", "Wanted_Luigi_Jaune.png",
    "Wanted_Wario_Rouge.png", "Wanted_Wario_Vert.png",
    "Wanted_Yoshi_Rouge.png", "Wanted_Yoshi_Jaune.png",
    "Wanted_Walter.png",
};
static const Rectangle RECT_AFFICHE_TROLL = { 32, 0, 192, 192 };    // carre centre

// Boutons style DS : une face de 80x24 pixels (elargie au besoin) et une ombre de 3 pixels a droite et en bas.
// Assets/Bouton_Vierge.png contient les 3 couleurs l'une sous l'autre, dans l'ordre de CouleurBouton.
typedef enum { B_ROUGE, B_VERT, B_BLEU } CouleurBouton;
#define BOUTON_HAUT            24
#define BOUTON_OMBRE           3
#define TAILLE_POLICE_BOUTON   15       // taille ou SupeDS tombe exactement sur sa grille de pixels
#define BOUTON_ENFONCE         2        // descente du bouton pendant le clic, en pixels du bouton
typedef struct { Texture2D normal, actif; } Bouton;     // actif : le meme avec le texte jaune
static Bouton boutonCommencer, boutonRegles, boutonReprendre, boutonMenu;

// Zones cliquables (faces des boutons, sans l'ombre) : largeur en pixels x agrandissement
static const Rectangle RECT_BOUTON_COMMENCER = { 280, 560, 240 * 3, BOUTON_HAUT * 3 };
static const Rectangle RECT_BOUTON_REGLES    = {  80, 590,  80 * 2, BOUTON_HAUT * 2 };
static const Rectangle RECT_BOUTON_REPRENDRE = { 672, 380, 128 * 2, BOUTON_HAUT * 2 };
static const Rectangle RECT_BOUTON_MENU      = { 672, 440, 128 * 2, BOUTON_HAUT * 2 };
static const Rectangle RECT_BOUTON_FERMER    = { 672, 600, 128 * 2, BOUTON_HAUT * 2 };  // "Reprendre" des regles
static const Rectangle *zoneAppuyee;    // bouton sur lequel le clic en cours a commence

static float aleatoire(float a, float b) {
    return a + (b - a) * (float)GetRandomValue(0, 10000) / 10000.0f;
}
static float boucler(float v, float m) { v = fmodf(v, m); return v < 0 ? v + m : v; }
static float borner01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// Cherche un fichier dans Assets/ depuis le dossier courant, le binaire ou ../Assets
static const char *cheminRessource(const char *fichier) {
    static char tampons[4][1024];
    static int emplacement = 0;
    emplacement = (emplacement + 1) & 3;
    snprintf(tampons[emplacement], sizeof(tampons[emplacement]), "Assets/%s", fichier);
    if (FileExists(tampons[emplacement])) return tampons[emplacement];
    const char *dossierApp = GetApplicationDirectory();
    snprintf(tampons[emplacement], sizeof(tampons[emplacement]), "%sAssets/%s", dossierApp, fichier);
    if (FileExists(tampons[emplacement])) return tampons[emplacement];
    snprintf(tampons[emplacement], sizeof(tampons[emplacement]), "%s../Assets/%s", dossierApp, fichier);
    if (FileExists(tampons[emplacement])) return tampons[emplacement];
    snprintf(tampons[emplacement], sizeof(tampons[emplacement]), "Assets/%s", fichier);
    return tampons[emplacement];
}

// ---------------------------------------------------------------- Dessins & Texte
static void dessinerTexteContour(Font police, int aPolice, const char *texte, float x, float y,
                                 float taille, Color remplissage, Color contour, float epaisseur, int centrer) {
    Font policeActive = aPolice ? police : GetFontDefault();
    float espacement = aPolice ? (taille * 0.04f) : (taille * 0.1f);
    Vector2 dimensions = MeasureTextEx(policeActive, texte, taille, espacement);
    Vector2 pos = { centrer ? (x - dimensions.x * 0.5f) : x, y };
    if (epaisseur > 0.0f) {
        static const float directions[8][2] = {
            {-1, 0}, {1, 0}, {0, -1}, {0, 1},
            {-0.707f, -0.707f}, {0.707f, -0.707f}, {-0.707f, 0.707f}, {0.707f, 0.707f}
        };
        for (int i = 0; i < 8; i++) {
            Vector2 posContour = { pos.x + directions[i][0] * epaisseur, pos.y + directions[i][1] * epaisseur };
            DrawTextEx(policeActive, texte, posContour, taille, espacement, contour);
        }
    }
    DrawTextEx(policeActive, texte, pos, taille, espacement, remplissage);
}

// Fabrique l'image d'un bouton : modele vierge elargi a "largeur" pixels (80 au minimum), texte centre avec contour
static Image creerImageBouton(Image modele, const GlyphInfo *glyphes, const char *texte,
                              CouleurBouton couleur, int largeur, Color coulTexte) {
    const int hautTotal = BOUTON_HAUT + BOUTON_OMBRE;
    if (largeur < 80) largeur = 80;
    Image image = GenImageColor(largeur + BOUTON_OMBRE, hautTotal, BLANK);
    for (int y = 0; y < hautTotal; y++) for (int x = 0; x < image.width; x++) {
        // Les bords gardent leur taille, seule la colonne 8 est repetee
        int source = x < 8 ? x : (x >= image.width - 11 ? x - image.width + modele.width : 8);
        ImageDrawPixel(&image, x, y, GetImageColor(modele, source, couleur * hautTotal + y));
    }

    int largeurTexte = 0, octets = 0;
    for (const char *c = texte; *c; c += octets) {
        int code = GetCodepointNext(c, &octets);
        if (code >= 32 && code < 256) largeurTexte += glyphes[code - 32].advanceX;
    }
    for (int passe = 0; passe < 2; passe++) {   // 0 : contour noir, 1 : lettres
        int curseur = (largeur - largeurTexte) / 2;
        for (const char *c = texte; *c; c += octets) {
            int code = GetCodepointNext(c, &octets);
            if (code < 32 || code >= 256) continue;
            GlyphInfo g = glyphes[code - 32];
            for (int y = 0; code != ' ' && g.image.data && y < g.image.height; y++) for (int x = 0; x < g.image.width; x++) {
                if (((unsigned char *)g.image.data)[y * g.image.width + x] < 128) continue;
                int px = curseur + g.offsetX + x, py = 4 + g.offsetY + y;
                if (passe) ImageDrawPixel(&image, px, py, coulTexte);
                else {
                    ImageDrawRectangle(&image, px - 1, py - 1, 3, 3, BLACK);
                    ImageDrawRectangle(&image, px, py, 3, 3, BLACK);     // contour plus epais en bas a droite
                }
            }
            curseur += g.advanceX;
        }
    }
    return image;
}

static Bouton creerBouton(Image modele, const GlyphInfo *glyphes, const char *texte, CouleurBouton couleur, Rectangle zone) {
    Bouton bouton;
    int largeur = (int)(zone.width * BOUTON_HAUT / zone.height);
    Image image = creerImageBouton(modele, glyphes, texte, couleur, largeur, WHITE);
    bouton.normal = LoadTextureFromImage(image);
    UnloadImage(image);
    image = creerImageBouton(modele, glyphes, texte, couleur, largeur, (Color){ 255, 232, 56, 255 });
    bouton.actif = LoadTextureFromImage(image);
    UnloadImage(image);
    return bouton;
}

static void chargerBoutons(void) {
    int taille = 0;
    Image modele = LoadImage(cheminRessource("Bouton_Vierge.png"));
    unsigned char *police = LoadFileData(cheminRessource("SupeDS.ttf"), &taille);
    GlyphInfo *glyphes = police ? LoadFontData(police, taille, TAILLE_POLICE_BOUTON, NULL, 224, FONT_BITMAP) : NULL;
    if (modele.data && glyphes) {
        boutonCommencer = creerBouton(modele, glyphes, "Commencer la partie", B_ROUGE, RECT_BOUTON_COMMENCER);
        boutonRegles    = creerBouton(modele, glyphes, "Règles", B_VERT, RECT_BOUTON_REGLES);
        boutonReprendre = creerBouton(modele, glyphes, "Reprendre", B_VERT, RECT_BOUTON_REPRENDRE);
        boutonMenu      = creerBouton(modele, glyphes, "Menu principal", B_BLEU, RECT_BOUTON_MENU);
    }
    if (glyphes) UnloadFontData(glyphes, 224);
    if (police) UnloadFileData(police);
    if (modele.data) UnloadImage(modele);
}

static void libererBouton(Bouton bouton) {
    if (bouton.normal.id > 0) UnloadTexture(bouton.normal);
    if (bouton.actif.id > 0) UnloadTexture(bouton.actif);
}

// Vrai quand la souris est relachee sur le bouton ou elle avait ete enfoncee : on a le temps de le voir descendre
static int boutonClique(const Rectangle *zone, Vector2 souris) {
    int survol = CheckCollisionPointRec(souris, *zone);
    if (survol && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) zoneAppuyee = zone;
    return survol && zoneAppuyee == zone && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

// Assombri en entier au survol, descendu pendant le clic, texte jaune si "actif".
// "texteSecours" est affiche seul si l'image du bouton manque.
static void dessinerBouton(Bouton bouton, const Rectangle *zone, int survol, int actif, const char *texteSecours) {
    Texture2D texture = actif ? bouton.actif : bouton.normal;
    Color teinte = survol ? (Color){ 205, 205, 205, 255 } : WHITE;
    float agrandi = zone->height / BOUTON_HAUT;
    float y = zone->y;
    if (survol && zoneAppuyee == zone && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) y += BOUTON_ENFONCE * agrandi;
    if (texture.id == 0) {
        Color coulTexte = actif ? (Color){ 255, 232, 56, 255 } : WHITE;
        dessinerTexteContour(policeSupeDS, aPoliceSupe, texteSecours, zone->x + zone->width * 0.5f, y + zone->height * 0.2f,
                             zone->height * 0.6f, ColorTint(coulTexte, teinte), BLACK, 3.0f, 1);
        return;
    }
    DrawTexturePro(texture, (Rectangle){ 0, 0, (float)texture.width, (float)texture.height },
                   (Rectangle){ zone->x, y, texture.width * agrandi, texture.height * agrandi },
                   (Vector2){ 0, 0 }, 0.0f, teinte);
}

static void dessinerPolyEtoile(float cx, float cy, float r, Color couleur) {
    Vector2 points[10];
    float rayonInterne = r * 0.45f;
    for (int i = 0; i < 10; i++) {
        float angle = -PI / 2.0f + i * (PI / 5.0f);
        float rayon = (i % 2 == 0) ? r : rayonInterne;
        points[i] = (Vector2){ cx + cosf(angle) * rayon, cy + sinf(angle) * rayon };
    }
    Vector2 centre = { cx, cy };
    for (int i = 0; i < 10; i++) {
        Vector2 a = points[i], b = points[(i + 1) % 10];
        DrawTriangle(centre, a, b, couleur);
        DrawTriangle(centre, b, a, couleur);
    }
}

static void dessinerEtoileMario(float cx, float cy, float r, float alpha, int terne) {
    Color coulContour = Fade(BLACK, alpha);
    Color coulCorps = terne ? Fade((Color){ 105, 92, 46, 255 }, alpha)
                        : Fade((Color){ 255, 206, 28, 255 }, alpha);
    Color coulReflet = terne ? Fade((Color){ 130, 114, 58, 255 }, alpha)
                         : Fade((Color){ 255, 242, 110, 255 }, alpha);
    dessinerPolyEtoile(cx, cy, r + fmaxf(2.2f, r * 0.14f), coulContour);
    dessinerPolyEtoile(cx, cy, r, coulCorps);
    dessinerPolyEtoile(cx - r * 0.04f, cy - r * 0.04f, r * 0.66f, coulReflet);
}

static void ecrireU32LE(unsigned char *p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFF); p[1] = (unsigned char)((v >> 8) & 0xFF);
    p[2] = (unsigned char)((v >> 16) & 0xFF); p[3] = (unsigned char)((v >> 24) & 0xFF);
}
static void ecrireU16LE(unsigned char *p, unsigned short v) {
    p[0] = (unsigned char)(v & 0xFF); p[1] = (unsigned char)((v >> 8) & 0xFF);
}

// Decode un MP3 en WAV en memoire en supprimant le delai et le remplissage LAME pour une boucle sans coupure
static Music chargerMusiqueMp3SansCoupure(const char *chemin, unsigned char **sortieWav) {
    Music resultat = { 0 };
    int tailleFichier = 0;
    unsigned char *brut = LoadFileData(chemin, &tailleFichier);
    if (!brut || tailleFichier <= 0) return resultat;

    Wave onde = LoadWaveFromMemory(".mp3", brut, tailleFichier);
    if (onde.data && onde.frameCount > 0 && onde.sampleSize == 32 && onde.channels > 0) {
        unsigned int coupeDebut = 0, coupeFin = 0;
        int lameTrouve = 0;
        int limiteAnalyse = tailleFichier < 32768 ? tailleFichier : 32768;
        for (int i = 0; i + 16 < limiteAnalyse; i++) {
            if ((memcmp(brut + i, "Info", 4) == 0 || memcmp(brut + i, "Xing", 4) == 0)) {
                unsigned int drapeaux = ((unsigned int)brut[i + 4] << 24) | ((unsigned int)brut[i + 5] << 16) |
                                     ((unsigned int)brut[i + 6] << 8) | brut[i + 7];
                unsigned int tramesXing = 0;
                if (drapeaux & 1u) {
                    tramesXing = ((unsigned int)brut[i + 8] << 24) | ((unsigned int)brut[i + 9] << 16) |
                                 ((unsigned int)brut[i + 10] << 8) | brut[i + 11];
                }
                int fin = i + 256 < limiteAnalyse ? i + 256 : limiteAnalyse;
                for (int j = i + 8; j + 24 <= fin; j++) {
                    if (memcmp(brut + j, "LAME", 4) == 0 || memcmp(brut + j, "Lavc", 4) == 0 ||
                        memcmp(brut + j, "Lavf", 4) == 0) {
                        unsigned int delaiEncodeur = ((unsigned int)brut[j + 21] << 4) | (brut[j + 22] >> 4);
                        unsigned int remplissageEncodeur = (((unsigned int)brut[j + 22] & 0x0Fu) << 8) | brut[j + 23];
                        unsigned int sautXing = (tramesXing > 0 && onde.frameCount >= (tramesXing + 1u) * 1152u) ? 1152u : 0u;
                        coupeDebut = sautXing + 529u + delaiEncodeur;
                        coupeFin = (remplissageEncodeur > 529u) ? (remplissageEncodeur - 529u) : 0u;
                        lameTrouve = 1;
                        break;
                    }
                }
                if (lameTrouve) break;
            }
        }

        const float *pcm = (const float *)onde.data;
        unsigned int total = onde.frameCount;
        unsigned int nbCanaux = onde.channels;
        if (!lameTrouve || coupeDebut + coupeFin >= total) {
            coupeDebut = 0;
            coupeFin = 0;
            while (coupeDebut < total) {
                float crete = 0.0f;
                for (unsigned int canal = 0; canal < nbCanaux; canal++) crete = fmaxf(crete, fabsf(pcm[coupeDebut * nbCanaux + canal]));
                if (crete > 0.0005f) break;
                coupeDebut++;
            }
            while (coupeFin + coupeDebut < total) {
                unsigned int indice = total - 1 - coupeFin;
                float crete = 0.0f;
                for (unsigned int canal = 0; canal < nbCanaux; canal++) crete = fmaxf(crete, fabsf(pcm[indice * nbCanaux + canal]));
                if (crete > 0.0005f) break;
                coupeFin++;
            }
        }

        unsigned int tramesSortie = (coupeDebut + coupeFin < total) ? (total - coupeDebut - coupeFin) : total;
        unsigned int octetsDonnees = tramesSortie * nbCanaux * 2u;
        unsigned int tailleWav = 44u + octetsDonnees;
        unsigned char *wav = (unsigned char *)malloc(tailleWav);
        if (wav) {
            memcpy(wav, "RIFF", 4);
            ecrireU32LE(wav + 4, tailleWav - 8u);
            memcpy(wav + 8, "WAVEfmt ", 8);
            ecrireU32LE(wav + 16, 16u);
            ecrireU16LE(wav + 20, 1u);
            ecrireU16LE(wav + 22, (unsigned short)nbCanaux);
            ecrireU32LE(wav + 24, onde.sampleRate);
            ecrireU32LE(wav + 28, onde.sampleRate * nbCanaux * 2u);
            ecrireU16LE(wav + 32, (unsigned short)(nbCanaux * 2u));
            ecrireU16LE(wav + 34, 16u);
            memcpy(wav + 36, "data", 4);
            ecrireU32LE(wav + 40, octetsDonnees);

            short *destination = (short *)(wav + 44);
            const float *source = pcm + coupeDebut * nbCanaux;
            for (unsigned int i = 0; i < tramesSortie * nbCanaux; i++) {
                float v = source[i];
                if (v > 1.0f) v = 1.0f; else if (v < -1.0f) v = -1.0f;
                destination[i] = (short)lrintf(v * 32767.0f);
            }
            resultat = LoadMusicStreamFromMemory(".wav", wav, (int)tailleWav);
            if (resultat.ctxType != 0) *sortieWav = wav; else free(wav);
        }
    }
    if (onde.data) UnloadWave(onde);
    UnloadFileData(brut);
    return resultat;
}

static void chargerRessources(void) {
#ifndef __APPLE__   // sur Mac, les fenetres n'ont pas d'icone
    // Icone de fenetre
    const char *fichierIcone = cheminRessource("Icon.png");
    if (FileExists(fichierIcone)) {
        Image icone = LoadImage(fichierIcone);
        if (icone.data) {
            ImageFormat(&icone, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);     // seul format accepte par SetWindowIcon
            SetWindowIcon(icone);
            UnloadImage(icone);
        }
    }
#endif

    // Planche de sprites principale & masque circulaire
    const char *fichierPlanche = cheminRessource("DS DSi - New Super Mario Bros - Wanted.png");
    const char *fichierCercle = cheminRessource("Circle.png");
    Image imgPlanche = LoadImage(fichierPlanche);
    if (imgPlanche.data) {
        texPlanche = LoadTextureFromImage(imgPlanche);
        SetTextureFilter(texPlanche, TEXTURE_FILTER_POINT);

        Image imgMasque = { 0 };
        if (FileExists(fichierCercle)) {
            imgMasque = LoadImage(fichierCercle);
            if (imgMasque.data) {
                ImageFormat(&imgMasque, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                ImageResize(&imgMasque, 192, 192);
            }
        }
        Color *pixelsMasque = imgMasque.data ? LoadImageColors(imgMasque) : NULL;

        for (int k = 0; k < NB_PERSOS_TOTAL; k++) {
            Image sousImage;
            if (k < NB_PERSOS) {
                sousImage = ImageFromImage(imgPlanche, RECTS_AFFICHES[k]);
            } else {
                Image imgTroll = LoadImage(cheminRessource(FICHIERS_TROLLS[k - NB_PERSOS]));
                if (!imgTroll.data) continue;   // dessinerPanneau affiche alors le visage a la place
                sousImage = ImageFromImage(imgTroll, RECT_AFFICHE_TROLL);
                UnloadImage(imgTroll);
            }
            ImageFormat(&sousImage, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            if (pixelsMasque) {
                Color *pixels = LoadImageColors(sousImage);
                for (int i = 0; i < 192 * 192; i++) {
                    pixels[i].a = (unsigned char)((pixels[i].a * pixelsMasque[i].a) / 255);
                }
                Image imgMasquee = {
                    .data = pixels,
                    .width = 192,
                    .height = 192,
                    .mipmaps = 1,
                    .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
                };
                texAffiches[k] = LoadTextureFromImage(imgMasquee);
                UnloadImageColors(pixels);
            } else {
                texAffiches[k] = LoadTextureFromImage(sousImage);
            }
            SetTextureFilter(texAffiches[k], TEXTURE_FILTER_BILINEAR);
            UnloadImage(sousImage);
        }

        if (pixelsMasque) UnloadImageColors(pixelsMasque);
        if (imgMasque.data) UnloadImage(imgMasque);
        UnloadImage(imgPlanche);
    }

    // Sans ce fichier, Walter n'est simplement jamais recherche
    Image imgWalter = LoadImage(cheminRessource("Walter.png"));
    if (imgWalter.data) {
        texWalter = LoadTextureFromImage(imgWalter);
        SetTextureFilter(texWalter, TEXTURE_FILTER_POINT);
        UnloadImage(imgWalter);
    }

    // Polices du dossier Assets
    const char *fichierMario = cheminRessource("MarioFont.ttf");
    if (FileExists(fichierMario)) {
        policeMario = LoadFontEx(fichierMario, 96, NULL, 95);
        SetTextureFilter(policeMario.texture, TEXTURE_FILTER_BILINEAR);
        aPoliceMario = (policeMario.texture.id > 0);
    }
    const char *fichierSupe = cheminRessource("SupeDS.ttf");
    if (FileExists(fichierSupe)) {
        // 224 caracteres (32..255) pour inclure tous les accents francais
        // Sauf '$', jamais affiche : il depasse la taille de la police et raylib s'en plaint
        int caracteres[223], nombre = 0;
        for (int c = 32; c < 256; c++) if (c != '$') caracteres[nombre++] = c;
        policeSupeDS = LoadFontEx(fichierSupe, 64, caracteres, nombre);
        SetTextureFilter(policeSupeDS.texture, TEXTURE_FILTER_BILINEAR);
        aPoliceSupe = (policeSupeDS.texture.id > 0);
    }

    chargerBoutons();

    rtProjecteurs = LoadRenderTexture(256, 256);
    if (rtProjecteurs.id > 0) SetTextureFilter(rtProjecteurs.texture, TEXTURE_FILTER_BILINEAR);

    // Musique de fond en boucle (sans blanc MP3 en fin/debut de boucle)
    const char *cheminMp3 = cheminRessource("BGM.mp3");
    if (FileExists(cheminMp3)) {
        musique = chargerMusiqueMp3SansCoupure(cheminMp3, &tamponMusiqueWav);
        if (musique.ctxType == 0) musique = LoadMusicStream(cheminMp3);
    }
    if (musique.ctxType != 0) {
        musique.looping = true;
        SetMusicVolume(musique, 0.55f);
        aMusique = 1;
    }
}

static void libererRessources(void) {
    if (texPlanche.id > 0) UnloadTexture(texPlanche);
    if (texWalter.id > 0) UnloadTexture(texWalter);
    for (int k = 0; k < NB_PERSOS_TOTAL; k++) {
        if (texAffiches[k].id > 0) UnloadTexture(texAffiches[k]);
    }
    if (aPoliceMario) UnloadFont(policeMario);
    if (aPoliceSupe) UnloadFont(policeSupeDS);
    libererBouton(boutonCommencer); libererBouton(boutonRegles);
    libererBouton(boutonReprendre); libererBouton(boutonMenu);
    if (rtProjecteurs.id > 0) UnloadRenderTexture(rtProjecteurs);
    if (aMusique) UnloadMusicStream(musique);
    if (tamponMusiqueWav) { free(tamponMusiqueWav); tamponMusiqueWav = NULL; }
}

static void dessinerVisage(Perso perso, float x, float y, float r, float alpha) {
    Texture2D texture = perso == WALTER ? texWalter : texPlanche;
    if (texture.id == 0) return;
    Rectangle source = RECTS_VISAGES[perso];
    float hauteur = r * 2.18f;
    float largeur = hauteur * (source.width / source.height);
    Rectangle destination = { x - largeur * 0.5f, y - hauteur * 0.5f, largeur, hauteur };
    DrawTexturePro(texture, source, destination, (Vector2){ 0, 0 }, 0.0f, Fade(WHITE, alpha));
}

// ---------------------------------------------------------------- Effets sonores
#define FREQ_ECHANT            22050
enum { ONDE_CLOCHE, ONDE_CARREE, ONDE_BASSE };

static void note(short *tampon, int n, float debut, float duree, float frequence, float volume, int type) {
    int premier = (int)(debut * FREQ_ECHANT), nombre = (int)(duree * FREQ_ECHANT);
    for (int i = 0; i < nombre && premier + i < n; i++) {
        float t = (float)i / FREQ_ECHANT, phase = 2 * PI * frequence * t, enveloppe = 1 - (float)i / nombre, v;
        if (type == ONDE_CLOCHE) v = (sinf(phase) + .4f * sinf(3 * phase) * enveloppe) * enveloppe * enveloppe;
        else if (type == ONDE_CARREE) v = (sinf(phase) > 0 ? .5f : -.5f) * enveloppe;
        else v = (sinf(phase) + .3f * sinf(2 * phase)) * enveloppe;
        if (i < 60) v *= i / 60.0f;
        float melange = tampon[premier + i] + v * volume * 32000;
        tampon[premier + i] = (short)(melange > 32000 ? 32000 : melange < -32000 ? -32000 : melange);
    }
}
static short *nouveauTampon(float duree, int *n) {
    *n = (int)(duree * FREQ_ECHANT);
    return MemAlloc(*n * sizeof(short));
}
static Sound versSon(short *tampon, int n) {
    Wave onde = { (unsigned)n, FREQ_ECHANT, 16, 1, tampon };
    Sound son = LoadSoundFromWave(onde);
    MemFree(tampon);
    return son;
}
static float frequenceMidi(int noteMidi) { return 440 * powf(2, (noteMidi - 69) / 12.0f); }

static Sound sonTrouve, sonErreur, sonTic, sonFin, sonEmpilage, sonRoulement, sonFrappe;

static unsigned int aleaSuivant(unsigned int *etatAlea) {
    *etatAlea ^= *etatAlea << 13;
    *etatAlea ^= *etatAlea >> 17;
    *etatAlea ^= *etatAlea << 5;
    return *etatAlea;
}

static void frappeTambour(short *tampon, int n, float debut, float duree, float volume, float declin, unsigned int *graine) {
    int premier = (int)(debut * FREQ_ECHANT), nombre = (int)(duree * FREQ_ECHANT);
    float bruitPrecedent = 0.0f, passeHaut = 0.0f;
    for (int i = 0; i < nombre && premier + i < n; i++) {
        float t = (float)i / FREQ_ECHANT;
        float freqCorps = 190.0f - 65.0f * fminf(1.0f, t / 0.03f);
        float corps = sinf(2 * PI * freqCorps * t) * expf(-t * 60.0f) * 0.45f;
        float bruit = ((float)(aleaSuivant(graine) & 0xFFFF) / 32768.0f) - 1.0f;
        passeHaut = bruit - bruitPrecedent + 0.68f * passeHaut;
        bruitPrecedent = bruit;
        float v = (passeHaut * 0.72f + corps) * expf(-t * declin);
        if (i < 30) v *= i / 30.0f;
        float melange = tampon[premier + i] + v * volume * 32000;
        tampon[premier + i] = (short)(melange > 32000 ? 32000 : melange < -32000 ? -32000 : melange);
    }
}

static void chargerSons(void) {
    int n; short *tampon;
    tampon = nouveauTampon(.6f, &n);
    note(tampon, n, 0, .2f, frequenceMidi(74), .4f, ONDE_CLOCHE); note(tampon, n, .09f, .2f, frequenceMidi(78), .4f, ONDE_CLOCHE);
    note(tampon, n, .18f, .4f, frequenceMidi(85), .4f, ONDE_CLOCHE); sonTrouve = versSon(tampon, n);
    tampon = nouveauTampon(.4f, &n);
    note(tampon, n, 0, .16f, 155, .4f, ONDE_CARREE); note(tampon, n, .15f, .24f, 98, .4f, ONDE_CARREE);
    sonErreur = versSon(tampon, n);
    tampon = nouveauTampon(.07f, &n); note(tampon, n, 0, .06f, 1200, .3f, ONDE_CLOCHE); sonTic = versSon(tampon, n);
    tampon = nouveauTampon(1.6f, &n);
    for (int i = 0; i < 5; i++) note(tampon, n, i * .22f, .5f, frequenceMidi(65 - i * 3), .35f, ONDE_CLOCHE);
    sonFin = versSon(tampon, n);
    tampon = nouveauTampon(.7f, &n);
    for (int i = 0; i < 5; i++) note(tampon, n, i * .07f, .22f, frequenceMidi(72 + i * 3), .32f, ONDE_CLOCHE);
    sonEmpilage = versSon(tampon, n);

    // Roulement assez long pour ROULEMENT_MAX (le crescendo se fait au volume), et frappe finale a part
    unsigned int graine = 0x13579BDFu;
    tampon = nouveauTampon(ROULEMENT_MAX + 0.4f, &n);
    for (float instant = 0; instant < ROULEMENT_MAX + 0.3f; instant += 0.04f) frappeTambour(tampon, n, instant, 0.065f, 0.37f, 48.0f, &graine);
    sonRoulement = versSon(tampon, n);
    tampon = nouveauTampon(0.2f, &n);
    frappeTambour(tampon, n, 0, 0.18f, 0.45f, 22.0f, &graine);
    sonFrappe = versSon(tampon, n);
}

// ---------------------------------------------------------------- Tableaux
static float distanceTorique(float d, float m) { d = fabsf(d); return d > m / 2 ? m - d : d; }

// Fraction du visage i qui n'est pas cachee par les visages au-dessus [i+1, fin)
static float fractionVisible(int i, int fin) {
    int vus = 0, total = 0;
    Visage *visage = &visages[i];
    for (float dy = -.8f; dy <= .81f; dy += .2f) for (float dx = -.8f; dx <= .81f; dx += .2f) {
        if (dx * dx + dy * dy > .7f) continue;
        total++;
        int cache = 0;
        for (int j = i + 1; j < fin && !cache; j++) {
            float ecartX = distanceTorique(visage->x + dx * visage->r - visages[j].x, LARG_JEU), ecartY = distanceTorique(visage->y + dy * visage->r - visages[j].y, HAUT_JEU);
            float rayonDessus = visages[j].r * 1.1f;
            cache = ecartX * ecartX + ecartY * ecartY < rayonDessus * rayonDessus;
        }
        vus += !cache;
    }
    return (float)vus / total;
}

static Visage *ajouterVisage(float x, float y, float r) {
    if (nbVisages >= MAX_VISAGES) return NULL;
    visages[nbVisages] = (Visage){ x, y, 0, 0, r, 0.0f, MARIO };
    return &visages[nbVisages++];
}
// Place des visages au hasard en gardant un ecart minimal entre eux
static void disperser(int nombre, float r, float ecart) {
    int premier = nbVisages;
    for (int essais = 0; essais < nombre * 60 && nbVisages - premier < nombre; essais++) {
        float x = aleatoire(r * 1.3f, LARG_JEU - r * 1.3f), y = aleatoire(r * 1.4f, HAUT_JEU - r * 1.3f);
        int ok = 1;
        for (int j = premier; j < nbVisages && ok; j++) {
            float dx = x - visages[j].x, dy = y - visages[j].y;
            ok = dx * dx + dy * dy > ecart * ecart;
        }
        if (ok) ajouterVisage(x, y, r);
    }
}

// Les 4 personnages dans chaque couleur : rouge, vert, jaune
static const Perso PERSOS_PAR_COULEUR[3][NB_PERSOS] = {
    { MARIO,       LUIGI_ROUGE, WARIO_ROUGE, YOSHI_ROUGE },
    { MARIO_VERT,  LUIGI,       WARIO_VERT,  YOSHI       },
    { MARIO_JAUNE, LUIGI_JAUNE, WARIO,       YOSHI_JAUNE },
};
static int couleurDe(Perso perso) {
    for (int c = 0; c < 3; c++) for (int i = 0; i < NB_PERSOS; i++)
        if (PERSOS_PAR_COULEUR[c][i] == perso) return c;
    return 0;
}

// 0 avant le niveau debut, puis 10 %, 20 %, 30 % et 40 % par tranches de 10 niveaux
static int chanceParPalier(int debut) {
    if (niveau < debut) return 0;
    int chance = CHANCE_PAS * (1 + (niveau - debut) / 10);
    return chance < CHANCE_MAX ? chance : CHANCE_MAX;
}

static void construireNiveau(void) {
    // Niveaux 1 a 4 : grilles de plus en plus grandes. Ensuite : au hasard.
    static const int grille[4][2] = { { 2, 2 }, { 4, 3 }, { 7, 5 }, { 11, 8 } };
    float difficulte = fminf(1, (niveau - 1) / 25.0f);
    float r = 46 - 13 * difficulte;
    if (niveau <= 4) r = niveau == 1 ? 78 : niveau == 2 ? 60 : niveau == 3 ? 46 : 34;

    if (niveau <= 4) mode = M_IMMOBILE;
    else { Mode ancien = mode; do mode = (Mode)GetRandomValue(0, NB_MODES - 1); while (mode == ancien); }

    Perso ancien = recherche;
    int chanceTroll = chanceParPalier(NIVEAU_TROLLS), chanceCouleur = chanceParPalier(NIVEAU_COULEUR);
    int tirage = GetRandomValue(1, 100);
    int memeCouleur = tirage <= chanceCouleur;
    // Avant NIVEAU_COULEUR_TROLL, un seul tirage pour les deux : jamais ensemble, et chacun garde son % exact
    int troll = niveau >= NIVEAU_COULEUR_TROLL ? GetRandomValue(1, 100) <= chanceTroll
                                               : !memeCouleur && tirage <= chanceCouleur + chanceTroll;
    do recherche = (Perso)(troll ? GetRandomValue(NB_PERSOS, FIN_TROLLS - 1) : GetRandomValue(0, NB_PERSOS - 1));
    while (recherche == ancien);
    // Walter White remplace le recherche, dans une foule normale
    if (texWalter.id > 0 && GetRandomValue(1, CHANCE_WALTER) == 1) {
        recherche = WALTER;
        troll = memeCouleur = 0;
    }

    // Foule normale, ou entierement de la couleur du recherche
    int couleur = couleurDe(recherche);

    nbVisages = 0;
    int base;   // les visages [0, base) peuvent etre la cible
    switch (mode) {
    case M_IMMOBILE:
        if (niveau <= 4) {
            int colonnes = grille[niveau - 1][0], lignes = grille[niveau - 1][1];
            float pas = fminf(fminf(LARG_JEU / (float)colonnes, HAUT_JEU / (float)lignes), r * 3);
            for (int j = 0; j < lignes; j++) for (int i = 0; i < colonnes; i++)
                ajouterVisage(LARG_JEU / 2.0f + (i - (colonnes - 1) / 2.0f) * pas, HAUT_JEU / 2.0f + (j - (lignes - 1) / 2.0f) * pas, r);
        } else disperser(50 + (int)(90 * difficulte), r, r * 1.25f);
        base = nbVisages;
        break;
    case M_CACHE: {
        disperser(35 + (int)(45 * difficulte), r, r * 1.7f);
        base = nbVisages;
        float angle = aleatoire(0, 2 * PI);
        for (int i = 0, n = 14 + (int)(18 * difficulte); i < n; i++) {
            Visage *visage = ajouterVisage(aleatoire(0, LARG_JEU), aleatoire(0, HAUT_JEU), r * 1.2f);
            float vitesse = aleatoire(90, 170), direction = angle + aleatoire(-.3f, .3f);
            visage->vx = cosf(direction) * vitesse; visage->vy = sinf(direction) * vitesse;
        }
    } break;
    case M_LIGNES: {
        int vertical = GetRandomValue(0, 1);
        float longueur = vertical ? HAUT_JEU : LARG_JEU, largeur = vertical ? LARG_JEU : HAUT_JEU;
        int lignes = (int)(largeur / (r * 2.15f)), colonnes = (int)(longueur / (r * 2.15f));
        for (int j = 0; j < lignes; j++) {
            float vitesse = aleatoire(60, 110 + 110 * difficulte) * (j % 2 ? -1 : 1), decalage = aleatoire(0, longueur);
            for (int i = 0; i < colonnes; i++) {
                float leLong = boucler(decalage + longueur * i / colonnes, longueur), enTravers = largeur * (j + .5f) / lignes;
                Visage *visage = vertical ? ajouterVisage(enTravers, leLong, r) : ajouterVisage(leLong, enTravers, r);
                if (vertical) visage->vy = vitesse; else visage->vx = vitesse;
            }
        }
        base = nbVisages;
    } break;
    default:
        for (int i = 0, n = 40 + (int)(70 * difficulte); i < n; i++) {
            Visage *visage = ajouterVisage(aleatoire(0, LARG_JEU), aleatoire(0, HAUT_JEU), r);
            float angle = aleatoire(0, 2 * PI), vitesse = aleatoire(50, 120 + 130 * difficulte);
            visage->vx = cosf(angle) * vitesse; visage->vy = sinf(angle) * vitesse;
        }
        base = nbVisages;
    }

    for (int i = 0; i < nbVisages; i++)
        do {
            int k = GetRandomValue(0, NB_PERSOS - 1);
            visages[i].perso = memeCouleur ? PERSOS_PAR_COULEUR[couleur][k] : (Perso)k;
        } while (visages[i].perso == recherche);
    cible = GetRandomValue(0, base - 1);
    visages[cible].perso = recherche;
    // Garantie : on remonte la cible dans la pile tant qu'elle est trop cachee
    // (davantage pour un troll : il faut pouvoir distinguer la casquette)
    float visibleMin = (troll || memeCouleur) ? .75f : .5f;
    while (cible < base - 1 && fractionVisible(cible, base) < visibleMin) {
        Visage temp = visages[cible]; visages[cible] = visages[cible + 1]; visages[cible + 1] = temp;
        cible++;
    }
}

// Le monde boucle : ce qui sort d'un cote rentre aussitot de l'autre
static void deplacerVisages(float dt) {
    for (int i = 0; i < nbVisages; i++) {
        visages[i].x = boucler(visages[i].x + visages[i].vx * dt, LARG_JEU);
        visages[i].y = boucler(visages[i].y + visages[i].vy * dt, HAUT_JEU);
    }
}
static int visageSous(float x, float y) {   // visage le plus haut sous le curseur, ou -1
    for (int i = nbVisages - 1; i >= 0; i--) {
        float dx = distanceTorique(x - visages[i].x, LARG_JEU), dy = distanceTorique(y - visages[i].y, HAUT_JEU), rayon = visages[i].r * 1.08f;
        if (dx * dx + dy * dy < rayon * rayon) return i;
    }
    return -1;
}
static void dessinerVisageBoucle(const Visage *visage, float alpha) {
    float marge = visage->r * 1.5f;
    for (int tourY = -1; tourY <= 1; tourY++) for (int tourX = -1; tourX <= 1; tourX++) {
        float x = visage->x + tourX * LARG_JEU, y = visage->y + tourY * HAUT_JEU;
        if (x < -marge || x > LARG_JEU + marge || y < -marge || y > HAUT_JEU + marge) continue;
        dessinerVisage(visage->perso, LARG_PANNEAU + x, y, visage->r, alpha);
    }
}

// ---------------------------------------------------------------- Interface & Record
static const char *cheminRecord(void) { return TextFormat("%srecord.txt", GetApplicationDirectory()); }
static void chargerRecord(void) {
    FILE *fichier = fopen(cheminRecord(), "r");
    if (fichier) { if (fscanf(fichier, "%d", &record) != 1) record = 0; fclose(fichier); }
}
static void sauverRecord(void) {
    FILE *fichier = fopen(cheminRecord(), "w");
    if (fichier) { fprintf(fichier, "%d\n", record); fclose(fichier); }
}
// Enregistre le score s'il bat le record (fin du temps, retour au menu ou fermeture du jeu)
static void majRecord(void) {
    if (score > record) { record = score; sauverRecord(); }
}

static void dessinerEtoiles(Etat etat, float t) {
    // Grosse etoile tout en bas a droite, petites etoiles empilees vers le haut
    const float grandeX = LARG_VIRT - 46.0f;
    const float grandeY = HAUT_VIRT - 42.0f;
    const float rayonGrandeBase = 28.0f;
    const float rayonPetite = 11.5f;
    float emplacementsY[5];
    for (int i = 0; i < 5; i++) emplacementsY[i] = grandeY - 41.0f - i * 21.5f;

    int etoilesRestantes = score % 5;
    int petitesAffichees = empilageEnCours ? 5 : etoilesRestantes;
    int grandeAffichee = empilageEnCours ? ((score / 5) - 1) * 5 : (score / 5) * 5;

    float rebondGrande = 0.0f;
    float alphaPlus5 = 0.0f;
    float decalagePlus5Y = 0.0f;

    if (empilageEnCours) {
        // Phase 1 : les 5 etoiles clignotent un moment, puis se regroupent sur la grosse
        const float dureeClignotement = 0.72f;
        const float dureeDeplacement = 0.48f;
        const float instantFusion = dureeClignotement + dureeDeplacement;
        if (tempsEmpilage >= instantFusion) {
            grandeAffichee = (score / 5) * 5;
            float progressionRebond = borner01((tempsEmpilage - instantFusion) / 0.35f);
            rebondGrande = sinf(progressionRebond * PI) * 0.32f;
            alphaPlus5 = 1.0f - borner01((tempsEmpilage - instantFusion - 0.04f) / 0.42f);
            decalagePlus5Y = (tempsEmpilage - instantFusion) * 28.0f;
        }
        if (tempsEmpilage < dureeClignotement) {
            if (fmodf(tempsEmpilage, 0.32f) < 0.18f) {
                for (int i = 0; i < 5; i++) {
                    dessinerEtoileMario(grandeX, emplacementsY[i], rayonPetite, 1.0f, 0);
                }
            }
        } else {
            float progression = borner01((tempsEmpilage - dureeClignotement) / dureeDeplacement);
            float lissage = progression * progression;
            float r = rayonPetite * (1.0f - 0.30f * lissage);
            float alpha = 1.0f - borner01((progression - 0.84f) / 0.16f);
            if (alpha > 0.01f) {
                for (int i = 0; i < 5; i++) {
                    float y = emplacementsY[i] + (grandeY - emplacementsY[i]) * lissage;
                    dessinerEtoileMario(grandeX, y, r, alpha, 0);
                }
            }
        }
    } else {
        for (int i = 0; i < petitesAffichees; i++) {
            int estNouvelle = (etat == E_TROUVE && i == petitesAffichees - 1);
            if (estNouvelle && fmodf(t, 0.38f) >= 0.22f) continue;
            dessinerEtoileMario(grandeX, emplacementsY[i], rayonPetite, 1.0f, 0);
        }
    }

    float rayonGrande = rayonGrandeBase * (1.0f + rebondGrande);
    dessinerEtoileMario(grandeX, grandeY, rayonGrande, 1.0f, grandeAffichee == 0);
    Color coulNombre = (Color){ 255, 112, 122, 255 };   // rouge pale, un peu rose
    const char *texteGrande = TextFormat("%d", grandeAffichee);
    float tailleNombre = (grandeAffichee >= 100) ? 20.0f : 24.0f;
    dessinerTexteContour(policeSupeDS, aPoliceSupe, texteGrande, grandeX, grandeY - tailleNombre * 0.50f, tailleNombre, coulNombre, BLACK, 2.5f, 1);

    if (alphaPlus5 > 0.01f) {
        dessinerTexteContour(policeSupeDS, aPoliceSupe, "+5", grandeX, grandeY - 50 - decalagePlus5Y,
                             26, Fade((Color){ 120, 245, 140, 255 }, alphaPlus5), Fade(BLACK, alphaPlus5), 3.0f, 1);
    }
}

static void dessinerIconeMuet(float x, float y, int muet) {
    // Symbole haut-parleur pixelise (grille 12x10, pixels 3x3) avec contour noir
    static const char *ICONE[10] = {
        ".....#......",
        "....##..w...",
        "...###...w.W",
        "######...w.W",
        "######...w.W",
        "######...w.W",
        "######...w.W",
        "...###...w.W",
        "....##..w...",
        ".....#......",
    };
    const float taillePixel = 3.0f;
    Color coulCorps = muet ? (Color){ 155, 155, 168, 255 } : (Color){ 245, 240, 220, 255 };
    Color coulOndes = (Color){ 255, 224, 64, 255 };
    for (int ligne = 0; ligne < 10; ligne++) {
        for (int colonne = 0; colonne < 12; colonne++) {
            char symbole = ICONE[ligne][colonne];
            if (symbole == '#' || (!muet && (symbole == 'w' || symbole == 'W'))) {
                DrawRectangle((int)(x + colonne * taillePixel) - 1, (int)(y + ligne * taillePixel) - 1, (int)taillePixel + 2, (int)taillePixel + 2, BLACK);
            }
        }
    }
    for (int ligne = 0; ligne < 10; ligne++) {
        for (int colonne = 0; colonne < 12; colonne++) {
            char symbole = ICONE[ligne][colonne];
            if (symbole == '#') {
                DrawRectangle((int)(x + colonne * taillePixel), (int)(y + ligne * taillePixel), (int)taillePixel, (int)taillePixel, coulCorps);
            } else if (!muet && (symbole == 'w' || symbole == 'W')) {
                DrawRectangle((int)(x + colonne * taillePixel), (int)(y + ligne * taillePixel), (int)taillePixel, (int)taillePixel, coulOndes);
            }
        }
    }
    if (muet) {
        // Barre diagonale pixelisee par-dessus le symbole
        for (int i = 0; i < 10; i++) {
            int barreX = (int)(x + (i + 1) * taillePixel);
            int barreY = (int)(y + i * taillePixel);
            DrawRectangle(barreX - 1, barreY - 1, (int)taillePixel + 2, (int)taillePixel + 2, BLACK);
            DrawRectangle(barreX, barreY, (int)taillePixel, (int)taillePixel, (Color){ 255, 76, 76, 255 });
        }
    }
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "M", x + 18, y + 33, 14,
                         muet ? (Color){ 255, 110, 110, 255 } : (Color){ 175, 175, 190, 255 }, BLACK, 2.0f, 1);
}

static void demarrerRoulement(void) {
    dureeRoulement = GetRandomValue(0, 1) ? ROULEMENT_MAX : ROULEMENT_MIN;
    SetSoundVolume(sonRoulement, 0.35f);
    PlaySound(sonRoulement);
}

// Ecart des projecteurs par rapport au centre de l'affiche (ils bougent en miroir).
// Bord (0 s), centre (1 s), bord oppose (2 s), centre (3 s), toujours a la meme vitesse.
static float ecartProjecteurs(float t) {
    return VITESSE_PROJ * (fabsf(t - 2.0f) - 1.0f);
}

// Un clic termine le roulement a 1 s, ou tout de suite si la premiere seconde est passee
static void passerRoulement(float t) {
    dureeRoulement = fminf(dureeRoulement, fmaxf(ROULEMENT_MIN, t));
}

static void majMasqueProjecteurs(float t) {
    if (rtProjecteurs.id == 0) return;
    float ecart = ecartProjecteurs(t);
    BeginTextureMode(rtProjecteurs);
    ClearBackground(BLACK);
    DrawCircleSector((Vector2){ 128.0f - ecart, 128.0f }, RAYON_PROJ, 0, 360, 128, WHITE);
    DrawCircleSector((Vector2){ 128.0f + ecart, 128.0f }, RAYON_PROJ, 0, 360, 128, WHITE);
    EndTextureMode();
}

// Regles du jeu, affichees par-dessus la zone de jeu (la foule reste cachee)
static void dessinerRegles(Vector2 souris) {
    const float cx = LARG_PANNEAU + LARG_JEU * 0.5f;
    const Color jaune = { 255, 220, 48, 255 };
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "RÈGLES", cx, 60, 64, jaune, BLACK, 4.0f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "L'affiche à gauche indique le personnage recherché.",
                         cx, 170, 24, RAYWHITE, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "Trouve-le dans la foule et clique dessus",
                         cx, 206, 24, RAYWHITE, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "avant la fin du temps !",
                         cx, 242, 24, RAYWHITE, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("Bon personnage : +%d secondes", (int)TEMPS_BONUS),
                         cx, 306, 26, (Color){ 90, 240, 125, 255 }, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("Mauvais personnage : -%d secondes", (int)TEMPS_MALUS),
                         cx, 344, 26, (Color){ 88, 190, 255, 255 }, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "Plus tu avances, plus c'est difficile...",
                         cx, 410, 24, RAYWHITE, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("À partir du niveau %d : une surprise !", NIVEAU_TROLLS),
                         cx, 464, 26, jaune, BLACK, 2.5f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("À partir du niveau %d : une GROSSE surprise !", NIVEAU_COULEUR),
                         cx, 508, 31, (Color){ 255, 78, 78, 255 }, BLACK, 3.0f, 1);
    dessinerBouton(boutonReprendre, &RECT_BOUTON_FERMER, CheckCollisionPointRec(souris, RECT_BOUTON_FERMER), 0, "Reprendre");
}

static void dessinerPanneau(Etat etat, int survolRegles, int reglesOuvertes) {
    const float cx = LARG_PANNEAU * 0.5f;
    DrawRectangle(0, 0, LARG_PANNEAU, HAUT_VIRT, BLACK);
    // Separateur style brique/or DS entre le panneau gauche et l'ecran de jeu
    DrawRectangle(LARG_PANNEAU - 5, 0, 2, HAUT_VIRT, (Color){ 168, 128, 48, 255 });
    DrawRectangle(LARG_PANNEAU - 3, 0, 3, HAUT_VIRT, (Color){ 42, 34, 24, 255 });

    // Image circulaire de l'affiche du personnage cherche (place plus haut)
    const float tailleAffiche = 236.0f;
    const float afficheY = 178.0f;
    Rectangle destAffiche = { cx - tailleAffiche * 0.5f, afficheY - tailleAffiche * 0.5f, tailleAffiche, tailleAffiche };
    if (texAffiches[recherche].id > 0) {
        Rectangle source = { 0, 0, (float)texAffiches[recherche].width, (float)texAffiches[recherche].height };
        DrawTexturePro(texAffiches[recherche], source, destAffiche, (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawCircle((int)cx, (int)afficheY, tailleAffiche * 0.5f, (Color){ 40, 36, 32, 255 });
        dessinerVisage(recherche, cx, afficheY, 68, 1.0f);
    }

    if (etat == E_ROULEMENT && rtProjecteurs.id > 0) {
        BeginBlendMode(BLEND_MULTIPLIED);
        Rectangle sourceProjecteurs = { 0, 0, (float)rtProjecteurs.texture.width, -(float)rtProjecteurs.texture.height };
        DrawTexturePro(rtProjecteurs.texture, sourceProjecteurs, destAffiche, (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndBlendMode();
    }

    // TEMPS juste au-dessus du cercle de l'affiche, et le chiffre un peu par-dessus l'image
    int tempsFaible = tempsRestant < 5.0f;
    Color coulTemps = tempsFaible ? (Color){ 255, 78, 78, 255 } : (Color){ 255, 232, 56, 255 };
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "TEMPS", cx, 18, 25, (Color){ 255, 232, 56, 255 }, BLACK, 3.0f, 1);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("%d", (int)ceilf(tempsRestant)), cx, 44, 54, coulTemps, BLACK, 4.0f, 1);

    // Numero du niveau juste en dessous du cercle de l'affiche
    const char *texteNiveau = TextFormat("NIVEAU %d", niveau);
    dessinerTexteContour(policeSupeDS, aPoliceSupe, texteNiveau, cx, 312, 24,
                         (Color){ 245, 236, 200, 255 }, BLACK, 2.5f, 1);

    // Record en plus petit sous le niveau, raccourcis en bas du panneau
    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("Record : %d", record),
                         cx, 344, 17, (Color){ 255, 214, 72, 255 }, BLACK, 2.0f, 1);
    // Bouton des regles : texte jaune tant que les regles sont ouvertes
    dessinerBouton(boutonRegles, &RECT_BOUTON_REGLES, survolRegles, reglesOuvertes, "Règles");
    dessinerTexteContour(policeSupeDS, aPoliceSupe, "Esc : Pause   F : Plein écran",
                         cx, 694, 12, (Color){ 165, 165, 178, 255 }, BLACK, 1.0f, 1);
}

static void dessinerPause(Vector2 souris) {
    int survolMenu = CheckCollisionPointRec(souris, RECT_BOUTON_MENU);
    int survolReprendre = CheckCollisionPointRec(souris, RECT_BOUTON_REPRENDRE);
    dessinerTexteContour(policeMario, aPoliceMario, "PAUSE", LARG_PANNEAU + LARG_JEU * 0.5f, 250, 86,
                         (Color){ 255, 220, 48, 255 }, BLACK, 5.0f, 1);
    dessinerBouton(boutonReprendre, &RECT_BOUTON_REPRENDRE, survolReprendre, 0, "Reprendre");
    dessinerBouton(boutonMenu, &RECT_BOUTON_MENU, survolMenu, 0, "Menu principal");
}

static void dessinerEcranTitre(float t, Vector2 souris) {
    // Fond sombre avec les 4 visages DS animes en arriere-plan
    for (int i = 0; i < 4; i++) {
        float angle = t * 0.45f + i * (PI * 0.5f);
        float visageX = LARG_VIRT * 0.5f + cosf(angle) * 430.0f;
        float visageY = HAUT_VIRT * 0.5f + sinf(angle * 1.3f) * 210.0f;
        dessinerVisage((Perso)i, visageX, visageY, 52.0f, 0.28f);
    }

    dessinerTexteContour(policeMario, aPoliceMario, "WANTED!", LARG_VIRT * 0.5f, 46, 160,
                         (Color){ 255, 220, 48, 255 }, BLACK, 7.0f, 1);

    // Affiche centrale decorative
    Perso persoApercu = (Perso)(((int)(t / 1.8f)) % NB_PERSOS);
    if (texAffiches[persoApercu].id > 0) {
        float tailleAffiche = 250.0f;
        DrawTexturePro(texAffiches[persoApercu],
                       (Rectangle){ 0, 0, 192, 192 },
                       (Rectangle){ LARG_VIRT * 0.5f - tailleAffiche * 0.5f, 266, tailleAffiche, tailleAffiche },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    dessinerBouton(boutonCommencer, &RECT_BOUTON_COMMENCER,
                   CheckCollisionPointRec(souris, RECT_BOUTON_COMMENCER), 0, "Commencer la partie");

    dessinerTexteContour(policeSupeDS, aPoliceSupe,
                         "Recréation du jeu par Théo Guindon - Tous droits des images réservés à Nintendo",
                         LARG_VIRT * 0.5f, HAUT_VIRT - 34, 17, (Color){ 175, 175, 190, 255 }, BLACK, 1.5f, 1);
}

// Sur Mac, la fenetre sans bordure de raylib laisse la barre des menus et le Dock
// par-dessus le jeu : on demande le plein ecran du systeme ([fenetre toggleFullScreen:nil]).
static void basculerPleinEcran(void) {
#ifdef __APPLE__
    id fenetre = (id)GetWindowHandle();
    if (fenetre) ((void (*)(id, SEL, id))objc_msgSend)(fenetre, sel_registerName("toggleFullScreen:"), NULL);
#else
    ToggleBorderlessWindowed();
#endif
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Wanted! - Mario DS");
    SetWindowMinSize(640, 360);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    chargerRessources();
    chargerSons();
    chargerRecord();

    Etat etat = E_TITRE;
    float t = 0, tempsErreur = 0;
    Vector2 posErreur = { 0 };
    int enPause = 0, muet = 0, dernierTic = 0, reglesOuvertes = 0;

    if (aMusique) {
        PlayMusicStream(musique);
        musiqueEnLecture = 1;
        musiqueEnPause = 0;
    }

    while (!WindowShouldClose()) {
        float dt = fminf(GetFrameTime(), .05f);
        float echelle = fminf(GetScreenWidth() / (float)LARG_VIRT, GetScreenHeight() / (float)HAUT_VIRT);
        Vector2 decalage = { (GetScreenWidth() - LARG_VIRT * echelle) / 2, (GetScreenHeight() - HAUT_VIRT * echelle) / 2 };
        Vector2 souris = GetMousePosition();
        souris.x = (souris.x - decalage.x) / echelle; souris.y = (souris.y - decalage.y) / echelle;
        int clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        // Sur l'ecran titre, un clic ne compte que sur le bouton (voir clicCommencer)
        int valider = (clic && etat != E_TITRE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);

        int clicMuet = (etat != E_TITRE && clic && souris.x >= LARG_VIRT - 64 && souris.x <= LARG_VIRT && souris.y >= 0 && souris.y <= 64);
        // La cible peut se trouver sous l'icone du son : elle passe alors en priorite
        if (clicMuet && etat == E_JEU && !enPause && !reglesOuvertes &&
            visageSous(souris.x - LARG_PANNEAU, souris.y) == cible) clicMuet = 0;
        if (IsKeyPressed(KEY_M) || clicMuet) {
            muet = !muet;
            SetMasterVolume(muet ? 0.0f : 1.0f);
            if (clicMuet) valider = clic = 0;
        }
        if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11)) basculerPleinEcran();
        int enJeu = (etat == E_JEU || etat == E_ROULEMENT || etat == E_TROUVE);
        int survolRegles = enJeu && CheckCollisionPointRec(souris, RECT_BOUTON_REGLES);
        // Boutons visibles : ils agissent quand le clic est relache, et l'appui ne fait rien d'autre
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) zoneAppuyee = NULL;
        int clicCommencer = etat == E_TITRE && boutonClique(&RECT_BOUTON_COMMENCER, souris);
        int clicRegles    = enJeu && boutonClique(&RECT_BOUTON_REGLES, souris);
        int clicFermer    = reglesOuvertes && boutonClique(&RECT_BOUTON_FERMER, souris);
        int clicReprendre = enPause && !reglesOuvertes && boutonClique(&RECT_BOUTON_REPRENDRE, souris);
        int clicMenu      = enPause && !reglesOuvertes && boutonClique(&RECT_BOUTON_MENU, souris);
        if (clic && zoneAppuyee) valider = clic = 0;
        if (clicCommencer || clicReprendre) valider = 1;

        if (clicFermer) {   // "Reprendre" relance le jeu, meme si les regles ont ete ouvertes depuis la pause
            reglesOuvertes = enPause = 0;
            valider = clic = 0;
            if (etat == E_ROULEMENT) ResumeSound(sonRoulement);
        } else if (clicRegles || (reglesOuvertes && IsKeyPressed(KEY_ESCAPE))) {
            reglesOuvertes = !reglesOuvertes;
            valider = clic = 0;
            if (etat == E_ROULEMENT && !enPause) {
                if (reglesOuvertes) PauseSound(sonRoulement); else ResumeSound(sonRoulement);
            }
        } else if (reglesOuvertes) {
            valider = clic = 0;   // le jeu est fige : seuls les boutons ou Echap ferment les regles
        } else if (enJeu && (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())) {
            if (!enPause) {
                enPause = 1; valider = clic = 0;
                if (etat == E_ROULEMENT) PauseSound(sonRoulement);
            } else if (IsWindowFocused()) {
                enPause = 0;
                if (etat == E_ROULEMENT) ResumeSound(sonRoulement);
            }
        } else if (etat == E_FIN && IsKeyPressed(KEY_ESCAPE)) {
            StopSound(sonRoulement); StopSound(sonFin); etat = E_TITRE; t = 0;
            valider = clic = 0;
        }
        // Menu principal : touche Q ou bouton de l'ecran de pause
        if (clicMenu || (enPause && !reglesOuvertes && IsKeyPressed(KEY_Q))) {
            enPause = 0; StopSound(sonRoulement); majRecord(); etat = E_TITRE; valider = clic = 0;
        }

        // Gestion de la musique de fond en boucle
        if (aMusique) {
            SetMusicVolume(musique, (etat == E_ROULEMENT) ? 0.18f : 0.55f);
            if (etat == E_FIN) {
                if (musiqueEnLecture) { StopMusicStream(musique); musiqueEnLecture = 0; musiqueEnPause = 0; }
            } else if (enPause) {
                if (musiqueEnLecture && !musiqueEnPause) { PauseMusicStream(musique); musiqueEnPause = 1; }
            } else {
                if (!musiqueEnLecture) { PlayMusicStream(musique); musiqueEnLecture = 1; musiqueEnPause = 0; }
                else if (musiqueEnPause) { ResumeMusicStream(musique); musiqueEnPause = 0; }
                UpdateMusicStream(musique);
            }
        }

        if (enPause) {
            if (valider) {
                enPause = 0;
                if (etat == E_ROULEMENT) ResumeSound(sonRoulement);
            }
        } else if (!reglesOuvertes) {
            t += dt;
            if (tempsErreur > 0) tempsErreur -= dt;
            if (empilageEnCours) tempsEmpilage += dt;

            switch (etat) {
            case E_TITRE:
                if (valider) {
                    niveau = 1; score = 0; tempsRestant = TEMPS_DEPART;
                    tempsErreur = 0; empilageEnCours = 0; tempsEmpilage = 0;
                    construireNiveau(); etat = E_ROULEMENT; t = 0;
                    demarrerRoulement();
                    if (aMusique) {
                        StopMusicStream(musique);
                        PlayMusicStream(musique);
                        musiqueEnLecture = 1; musiqueEnPause = 0;
                    }
                }
                break;
            case E_FIN:
                if (t >= FIN_DUREE_TOTALE) {
                    etat = E_TITRE;
                    t = 0;
                }
                break;
            case E_ROULEMENT:
                if (valider) passerRoulement(t);
                SetSoundVolume(sonRoulement, 0.35f + 0.65f * borner01(t / dureeRoulement));
                if (t >= dureeRoulement) {
                    StopSound(sonRoulement); PlaySound(sonFrappe);
                    etat = E_JEU; t = 0; dernierTic = 99;
                }
                break;
            case E_JEU: {
                deplacerVisages(dt);
                for (int i = 0; i < nbVisages; i++) {
                    if (visages[i].tempsClignote > 0.0f) visages[i].tempsClignote = fmaxf(0.0f, visages[i].tempsClignote - dt);
                }
                tempsRestant -= dt;
                if (clic && souris.x >= LARG_PANNEAU && souris.x < LARG_VIRT && souris.y >= 0 && souris.y < HAUT_VIRT) {
                    int touche = visageSous(souris.x - LARG_PANNEAU, souris.y);
                    if (touche == cible) {
                        score++;
                        tempsRestant = fminf(TEMPS_MAX, fmaxf(tempsRestant, 0) + TEMPS_BONUS);
                        posTrouvee = (Vector2){ LARG_PANNEAU + visages[cible].x, visages[cible].y };
                        if (score % 5 == 0) {   // un seul son : celui de l'empilage remplace celui de l'etoile
                            empilageEnCours = 1;
                            tempsEmpilage = 0.0f;
                            PlaySound(sonEmpilage);
                        } else {
                            empilageEnCours = 0;
                            PlaySound(sonTrouve);
                        }
                        etat = E_TROUVE; t = 0;
                        break;
                    }
                    if (touche >= 0) {
                        tempsRestant -= TEMPS_MALUS;
                        tempsErreur = .7f;
                        posErreur = souris;
                        visages[touche].tempsClignote = DUREE_CLIGNOTE_ERREUR;
                        PlaySound(sonErreur);
                    }
                }
                int secondes = (int)ceilf(tempsRestant);
                if (secondes <= 5 && secondes > 0 && secondes < dernierTic) { PlaySound(sonTic); dernierTic = secondes; }
                if (tempsRestant <= 0) {
                    tempsRestant = 0; etat = E_FIN; t = 0; PlaySound(sonFin);
                    majRecord();
                }
            } break;
            case E_TROUVE: {
                float dureeTrouve = (empilageEnCours ? 1.68f : DUREE_TROUVE) + EXTRA_TROUVE;
                if (t > dureeTrouve) {
                    empilageEnCours = 0;
                    niveau++; construireNiveau(); etat = E_ROULEMENT; t = 0;
                    demarrerRoulement();
                }
            } break;
            }
        }

        if (etat == E_ROULEMENT) majMasqueProjecteurs(t);

        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D((Camera2D){ decalage, { 0, 0 }, 0, echelle });
        if (etat == E_TITRE) {
            dessinerEcranTitre(t, souris);
        } else {
            Color fondJeu = ((etat == E_TROUVE || etat == E_FIN) && !enPause && !reglesOuvertes) ? (Color){ 255, 224, 56, 255 } : BLACK;
            DrawRectangle(LARG_PANNEAU, 0, LARG_JEU, HAUT_JEU, fondJeu);
            if (reglesOuvertes) {
                dessinerRegles(souris);
            } else if (enPause) {   // foule masquee : la pause ne sert pas a tricher
                dessinerPause(souris);
            } else if (etat == E_ROULEMENT) {
                // Tout est noir pendant le roulement de tambour
            } else if (etat == E_TROUVE) {
                // Fond jaune, seul le personnage trouve clignote lentement quelques fois
                if (fmodf(t, CLIGNOTE_PERIODE) < CLIGNOTE_ALLUME) {
                    dessinerVisageBoucle(&visages[cible], 1.0f);
                }
                dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("+%d", (int)TEMPS_BONUS),
                                     posTrouvee.x, posTrouvee.y - 78 - t * 24, 46,
                                     (Color){ 90, 240, 125, 255 }, BLACK, 4.0f, 1);
            } else if (etat == E_FIN) {
                // Ecran jaune, puis la tete reste visible pour l'iris
                if (t >= DUREE_TROUVE || fmodf(t, CLIGNOTE_PERIODE) < CLIGNOTE_ALLUME) {
                    dessinerVisageBoucle(&visages[cible], 1.0f);
                }
            } else {
                for (int i = 0; i < nbVisages; i++) {
                    if (visages[i].tempsClignote > 0.0f) {
                        float ecoule = DUREE_CLIGNOTE_ERREUR - visages[i].tempsClignote;
                        if (fmodf(ecoule, CLIGNOTE_PERIODE) < CLIGNOTE_ETEINT) continue;
                    }
                    dessinerVisageBoucle(&visages[i], 1.0f);
                }
                if (tempsErreur > 0) {
                    dessinerTexteContour(policeSupeDS, aPoliceSupe, TextFormat("-%d", (int)TEMPS_MALUS),
                                         posErreur.x, posErreur.y - 60 + tempsErreur * 40, 44,
                                         (Color){ 88, 190, 255, 255 }, BLACK, 4.0f, 1);
                }
            }
            dessinerEtoiles(etat, t);
            dessinerIconeMuet(LARG_VIRT - 52.0f, 14.0f, muet);
            dessinerPanneau(etat, survolRegles, reglesOuvertes);

            if (etat == E_FIN && t >= DUREE_TROUVE) {
                // Cercle noir a la Looney Tunes centre sur la tete recherchee qui ferme tout l'ecran
                float irisX = LARG_PANNEAU + visages[cible].x;
                float irisY = visages[cible].y;
                float dx = fmaxf(irisX, LARG_VIRT - irisX);
                float dy = fmaxf(irisY, HAUT_VIRT - irisY);
                float rayonDepart = sqrtf(dx * dx + dy * dy) + 24.0f;
                float rayonMaintien = fmaxf(visages[cible].r * 1.95f, 76.0f);
                float tempsIris = t - DUREE_TROUVE;
                float r = 0.0f;
                if (tempsIris < FIN_IRIS_FERMETURE) {
                    float progression = borner01(tempsIris / FIN_IRIS_FERMETURE);
                    float lissage = 1.0f - powf(1.0f - progression, 2.4f);
                    r = rayonDepart + (rayonMaintien - rayonDepart) * lissage;
                } else if (tempsIris < FIN_IRIS_FERMETURE + FIN_IRIS_MAINTIEN) {
                    r = rayonMaintien;
                } else if (tempsIris < FIN_IRIS_FERMETURE + FIN_IRIS_MAINTIEN + FIN_IRIS_CLOTURE) {
                    float progression = borner01((tempsIris - FIN_IRIS_FERMETURE - FIN_IRIS_MAINTIEN) / FIN_IRIS_CLOTURE);
                    r = rayonMaintien * (1.0f - progression * progression);
                }
                if (r <= 0.5f) {
                    DrawRectangle(0, 0, LARG_VIRT, HAUT_VIRT, BLACK);
                } else {
                    DrawRing((Vector2){ irisX, irisY }, r, rayonDepart + 100.0f, 0.0f, 360.0f, 96, BLACK);
                }
            }
        }
        EndMode2D();
        // Bandes noires si la fenetre n'est pas en 16:9
        DrawRectangle(0, 0, (int)decalage.x, GetScreenHeight(), BLACK);
        DrawRectangle((int)(decalage.x + LARG_VIRT * echelle), 0, (int)decalage.x + 2, GetScreenHeight(), BLACK);
        DrawRectangle(0, 0, GetScreenWidth(), (int)decalage.y, BLACK);
        DrawRectangle(0, (int)(decalage.y + HAUT_VIRT * echelle), GetScreenWidth(), (int)decalage.y + 2, BLACK);
        EndDrawing();
    }

    majRecord();   // fenetre fermee en pleine partie
    libererRessources();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
