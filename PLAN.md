# Plan du projet — CIRCUIT : course automobile & IA en C

Ce projet a deux objectifs :

1. **Progresser en C** en construisant un programme complet : simulation physique,
   fichiers, mémoire dynamique, performances, threads.
2. **Apprendre le machine learning en partant de zéro** : aucune bibliothèque de ML,
   chaque neurone, chaque poids et chaque gradient est écrit à la main en C.

Le plan est découpé en **étapes courtes**, chacune avec :
- un **objectif** concret (ce qui marche à la fin) ;
- les **notions** (C, physique ou ML) que l'étape fait pratiquer ;
- une **checklist** à cocher au fur et à mesure.

> Règle d'or : à la fin de chaque étape, le programme **compile sans warning** et **tourne**.
> Fais un commit git à chaque case cochée importante.

---

## Le cahier des charges

- **Plusieurs circuits** : un ovale, un circuit avec des virages, puis des circuits
  complexes avec des chicanes.
- **Une voiture à la physique assez réaliste** : accélération, décélération, freinage,
  dérapage, **sous-virage**, **survirage**.
- **Un terrain encadré** (des murs tout autour) avec le circuit au milieu, de l'**herbe**
  et des bacs à **sable** autour de la piste, qui ralentissent et font glisser.
- **Deux modes** :
  - 🎮 **Mode Jouer** : on pilote au clavier et on fait des tours chronométrés ;
  - 🧠 **Mode IA** : on entraîne une IA qui apprend à piloter toute seule… jusqu'à
    battre l'humain.

---

## Vue d'ensemble

| Étape | Résultat visible | Notions principales |
|-------|------------------|---------------------|
| **Partie 1 — Le jeu** | | |
| 0 | `make run` ouvre une fenêtre raylib | Makefile, bibliothèque externe, git |
| 1 | Un rectangle se déplace au clavier | boucle de jeu, pas de temps fixe, `struct` |
| 2 | La voiture accélère, freine et tourne de façon crédible | maths 2D, `<math.h>`, forces, intégration |
| 3 | La voiture dérape, sous-vire, survire, drifte | adhérence des pneus, angles de dérive |
| 4 | Un circuit chargé depuis un fichier s'affiche | fichiers, `malloc`/`realloc`, splines |
| 5 | Herbe, sable, vibreurs et murs changent le comportement | grilles 2D, `enum`, collisions |
| 6 | **Mode Jouer complet** : menu, tours, chronos | machine à états, architecture, sauvegarde |
| **Partie 2 — L'IA** | | |
| 7 | La simulation tourne sans fenêtre, la voiture « voit » | découplage, raycasts, déterminisme |
| 8 | Un réseau de neurones pilote (mal) la voiture | **ML** : neurone, couche, propagation avant |
| 9 | Les voitures apprennent par évolution | **ML** : algorithme génétique, fitness |
| 10 | L'IA pilote sur des circuits jamais vus | **ML** : généralisation ; **C** : `pthread` |
| 11 | L'IA apprend en imitant tes tours | **ML** : rétropropagation, descente de gradient |
| 12 (bonus) | IA surpuissante, course humain vs IA | **ML** : apprentissage par renforcement |

---

## Architecture proposée

```
CIRCUIT/
├── Makefile
├── README.md
├── PLAN.md
├── include/            # fichiers .h (déclarations)
│   ├── vec2.h          # maths 2D (vecteurs)
│   ├── rng.h           # générateur aléatoire reproductible (étape 8)
│   ├── car.h           # état, paramètres et physique de la voiture
│   ├── track.h         # circuit : ligne centrale, largeur, bacs à sable
│   ├── terrain.h       # grille des surfaces : asphalte, vibreur, herbe, sable, mur
│   ├── race.h          # checkpoints, tours, chronos
│   ├── sensors.h       # capteurs de l'IA (raycasts)
│   ├── nn.h            # réseau de neurones
│   ├── genetic.h       # algorithme génétique
│   └── render.h        # affichage
├── src/                # fichiers .c (implémentations)
│   ├── main.c          # menu principal, choix du mode
│   ├── vec2.c
│   ├── rng.c
│   ├── car.c
│   ├── track.c
│   ├── terrain.c
│   ├── race.c
│   ├── sensors.c
│   ├── nn.c
│   ├── genetic.c
│   ├── mode_play.c     # 🎮 mode Jouer (clavier → commandes de la voiture)
│   ├── mode_train.c    # 🧠 mode IA (entraînement, visualisation)
│   └── render.c        # TOUT le dessin raylib est ici
├── circuits/           # circuits au format texte (étape 4)
├── brains/             # cerveaux entraînés sauvegardés (étape 8)
├── logs/               # courbes d'apprentissage .csv (non versionné)
├── recordings/         # tours enregistrés du joueur (non versionné)
└── tests/              # petits programmes de test
```

**Règle importante : la simulation ne dessine jamais.**

```
   main.c · mode_play.c · mode_train.c · render.c        ← raylib : fenêtre, clavier, dessin
 ──────────────────────────────────────────────────────
   car · track · terrain · race · sensors · nn · genetic  ← simulation : C standard uniquement
```

Les fichiers de simulation n'incluent **jamais** `raylib.h`. Pourquoi ? À partir de
l'étape 7, l'entraînement de l'IA fera rouler **des centaines de voitures sans fenêtre**,
des centaines de fois plus vite que le temps réel. Si la physique dépend de l'affichage,
c'est impossible. En prime, ça t'apprend les **headers**, les **include guards**
(`#ifndef CAR_H`) et la **compilation séparée**.

### Unités

Tout est en unités réelles : **mètres**, **secondes**, **kilogrammes**, **radians**.
La conversion en pixels se fait **uniquement** dans `render.c`
(ex : `#define PIXELS_PER_METER 8.0f`).
Ordres de grandeur : une voiture fait 4,5 m × 1,9 m et ~1200 kg, une piste ~12 m de large.

### Structures de données de départ (suggestion)

```c
typedef struct { float x, y; } Vec2;

typedef enum { SURF_ASPHALT, SURF_CURB, SURF_GRASS, SURF_SAND, SURF_WALL } Surface;

typedef struct {
    float throttle;   // accélérateur : 0..1
    float brake;      // frein        : 0..1
    float steer;      // direction    : -1 (gauche) .. +1 (droite)
    bool  handbrake;  // frein à main (pour drifter)
} CarInput;

typedef struct {
    float mass;            // kg
    float inertia;         // moment d'inertie, kg·m²
    float cg_to_front;     // centre de gravité → essieu avant, m
    float cg_to_rear;      // centre de gravité → essieu arrière, m
    float max_steer;       // angle de braquage max, rad
    float engine_force;    // N
    float brake_force;     // N
    float drag;            // résistance de l'air
    float rolling;         // résistance au roulement
    float cornering_front; // rigidité de dérive des pneus avant (étape 3)
    float cornering_rear;  // rigidité de dérive des pneus arrière (étape 3)
} CarParams;

typedef struct {
    Vec2  pos;        // position du centre de gravité, m
    float heading;    // orientation, rad
    Vec2  vel;        // vitesse dans le repère du monde, m/s
    float yaw_rate;   // vitesse de rotation, rad/s
    float steer;      // angle réel des roues (suit l'input progressivement), rad
} Car;
```

> ⚠️ **Conflits de noms avec raylib** : raylib définit déjà `Vector2`, `Color`,
> `Rectangle`, `PI`… N'utilise pas ces noms pour tes propres types ou macros (d'où
> `Vec2`). Et `M_PI` n'est pas garanti en `-std=c11` : définis ta propre constante
> (`#define CIRCUIT_PI 3.14159265f`) dans `vec2.h`.

---

# Partie 1 — Le jeu

## Étape 0 — Mise en place

**Objectif :** `make run` ouvre une fenêtre avec écrit « CIRCUIT », et le projet est sur GitHub.

- [x] Comprendre le `Makefile` fourni : cibles `all`, `run`, `debug`, `clean`, et
      comment raylib est trouvé (`-isystem`, `-L`, `-lraylib`)
- [x] Remplacer le `printf` de `main.c` par une fenêtre : `InitWindow`,
      boucle `while (!WindowShouldClose())`, `BeginDrawing` / `EndDrawing`, `CloseWindow`
- [x] `SetTargetFPS(60)`
- [x] `git init`, premier commit, push sur GitHub
- [x] Lire : différence entre compilation (`.c` → `.o`) et édition de liens (`.o` + bibliothèques → exécutable)

**Notions :** compilation séparée, bibliothèque externe, boucle de jeu.

---

## Étape 1 — Une boîte qui roule

**Objectif :** un rectangle orienté (la future voiture) avance, recule et tourne avec
les flèches. Physique « arcade » volontairement simple.

- [x] `vec2.h` / `vec2.c` : `vec2_add`, `vec2_sub`, `vec2_scale`, `vec2_dot`,
      `vec2_len`, `vec2_normalize`, `vec2_rotate`, `vec2_from_angle`
- [x] Une première `struct Car` avec `pos`, `heading`, `speed`
- [x] `void car_update(Car *c, CarInput in, float dt)`
- [x] Lire le clavier dans `mode_play.c` et remplir un `CarInput` :
      **la voiture ne connaît pas le clavier** (plus tard, c'est l'IA qui remplira le `CarInput`)
- [x] Dessiner la voiture tournée avec `DrawRectanglePro`
- [x] **Pas de temps fixe** : la physique avance toujours de `DT = 1/120 s`, que l'écran
      tourne à 30, 60 ou 144 FPS :

```c
accumulator += GetFrameTime();
if (accumulator > 0.25f) accumulator = 0.25f;   // évite de « rattraper » à l'infini
while (accumulator >= DT) {
    car_update(&car, input, DT);
    accumulator -= DT;
}
```

> Pourquoi un pas fixe ? Pour que la simulation soit **déterministe** : mêmes entrées ⇒
> même trajectoire, au bit près. C'est indispensable pour entraîner l'IA (étapes 7+).

**Notions :** `struct` passée par pointeur, `float` vs `double` (`sinf`, `cosf`, suffixe `f`),
séparation entrée / logique / affichage.

---

## Étape 2 — Physique v1 : accélérer, freiner, braquer

**Objectif :** la voiture a de l'**inertie** : elle met du temps à accélérer, freine
sur une distance crédible, a une vitesse de pointe, et tourne comme une vraie voiture
(pas comme un tank qui pivote sur place).

- [x] Passer à l'état complet : `vel` (Vec2), `yaw_rate`, et une `CarParams`
- [x] **Repère local** de la voiture : `v_long = dot(vel, avant)`, `v_lat = dot(vel, droite)`
- [x] Forces longitudinales :
  - moteur : `throttle × engine_force`
  - freins : `brake × brake_force`, dans le sens opposé à la vitesse
  - air : `−drag × v × |v|` (domine à haute vitesse → donne la vitesse de pointe)
  - roulement : force constante `rolling`, opposée au mouvement (domine à basse vitesse,
    et arrête la voiture sans repartir en arrière)
- [x] Intégration d'**Euler semi-implicite** : `vel += (F / m) × dt` **puis** `pos += vel × dt`
- [x] Rotation par le **modèle bicyclette cinématique** :
      `yaw_rate = v_long / empattement × tanf(angle_roues)`
- [x] Les roues tournent progressivement vers l'angle demandé (pas de braquage instantané)
- [x] Braquage max réduit à haute vitesse (comme dans les jeux de course)
- [x] Marche arrière quand on freine à l'arrêt
- [x] HUD de debug : vitesse en km/h, et **les vecteurs vitesse et forces dessinés à l'écran**

**Notions :** vecteurs, repère monde vs repère local, intégration numérique,
paramètres regroupés dans une `struct` plutôt qu'éparpillés en `#define`.

---

## Étape 3 — Physique v2 : adhérence, dérapage, sous-virage, survirage

**Objectif :** la voiture peut **perdre l'adhérence**. Trop vite dans un virage :
elle tire tout droit (**sous-virage**) ou part en tête-à-queue (**survirage**).
Le frein à main fait **drifter**.

On passe au **modèle bicyclette dynamique** : un pneu avant, un pneu arrière, et chaque
pneu produit une force latérale qui dépend de son **angle de dérive** (l'écart entre là où
le pneu pointe et là où il va vraiment).

```
a = distance centre de gravité → essieu avant      ω = yaw_rate
b = distance centre de gravité → essieu arrière    δ = angle des roues avant

angle de dérive avant      α_f = atan2(v_lat + a·ω, |v_long|) − δ
angle de dérive arrière    α_r = atan2(v_lat − b·ω, |v_long|)

force latérale d'un pneu   F = −C × α          (C = rigidité de dérive)
… limitée à                |F| ≤ μ × N         (μ = adhérence, N = poids sur l'essieu)

force latérale totale      F_lat = F_f·cos δ + F_r      (repère de la voiture)
couple                     τ     = a·F_f·cos δ − b·F_r

→ convertir (F_long, F_lat) dans le repère du monde, puis :
   vel      += F_monde / m × dt
   yaw_rate += τ / I × dt
```

- [x] Choisir une **convention de signes** (sens de rotation, axe y vers le bas à l'écran)
      et l'écrire en commentaire en haut de `car.c`. 90 % des bugs de physique sont des
      erreurs de signe.
- [x] Calculer les angles de dérive avant et arrière
- [x] Force latérale linéaire, puis **saturée** (`fminf` / `fmaxf`) :
      c'est la saturation qui crée la glisse
- [x] Répartition du poids sur les essieux, puis **transfert de charge** (en freinant,
      le poids passe à l'avant → plus d'adhérence avant, moins à l'arrière)
- [x] **Cercle de friction** : un pneu qui freine ou accélère fort a moins d'adhérence latérale
- [x] Constater le **sous-virage** : l'avant sature en premier → la voiture élargit sa trajectoire
- [x] Constater le **survirage** : l'arrière sature en premier → la voiture se met en travers
- [x] Frein à main : réduit fortement l'adhérence arrière → drift
- [x] Éviter la division par ~0 à très basse vitesse (vitesse minimale dans `atan2`,
      ou mélange avec le modèle de l'étape 2 en dessous de ~2 m/s)
- [x] Traces de pneus au sol quand ça glisse (joli **et** très utile pour comprendre)
- [x] Panneau de télémétrie : angles de dérive, forces par essieu, μ utilisé

**Notions :** `atan2f`, `fminf` / `fmaxf`, stabilité numérique, débogage visuel,
réglage de paramètres (un seul changement à la fois !).

---

## Étape 4 — Le circuit

**Objectif :** charger un circuit depuis un fichier texte et l'afficher avec des virages lisses.

Un circuit = une **ligne centrale** (quelques points de contrôle) + une **largeur**.
On lisse la ligne avec une **spline de Catmull-Rom** (une courbe qui passe par tous les points).

Format proposé :

```
# circuits/ovale.txt — les lignes qui commencent par # sont ignorées
name   Ovale
width  12            # largeur de la piste, en mètres
point  -80  -60      # points de contrôle de la ligne centrale (boucle fermée)
point   80  -60
point  120    0
point   80   60
point  -80   60
point -120    0
sand   135    0  15  # bac à sable : x y rayon (étape 5)
```

- [x] Lire le fichier ligne par ligne (`fopen`, `fgets`, `sscanf`), ignorer les commentaires
- [x] Gérer les erreurs : fichier absent, ligne invalide (afficher le numéro de ligne !)
- [x] Tableau dynamique de points qui grandit avec `realloc`
- [x] Échantillonner la spline fermée → une polyligne fine (un point tous les ~1 m)
- [x] Pour chaque point : la tangente, la normale, et l'**abscisse curviligne** `s`
      (la distance parcourue depuis la ligne de départ — elle servira à mesurer la
      progression de l'IA)
- [x] Dessiner la piste : bords = centre ± normale × largeur/2
- [x] Ligne de départ, voiture placée sur la grille
- [x] Caméra qui suit la voiture (`Camera2D`), zoom à la molette
- [x] Créer 3 circuits : `ovale.txt`, `virages.txt`, `chicanes.txt`
- [x] Tout libérer proprement (`track_free`) et vérifier avec `make debug`

**Notions :** fichiers texte, parsing robuste, `malloc` / `realloc` / `free`,
fuites mémoire (AddressSanitizer), interpolation.

---

## Étape 5 — Le terrain : herbe, sable, vibreurs, murs

**Objectif :** un terrain **encadré de murs** entoure le circuit. Sortir de la piste a des
conséquences : l'herbe glisse, le sable freine fort, les murs arrêtent.

On précalcule une **grille de surfaces** (ex : une case = 0,5 m) : pour chaque case, on
calcule sa distance à la ligne centrale une fois pour toutes. Ensuite, connaître la surface
sous une roue est instantané.

| Où | Surface | Adhérence μ | Résistance au roulement |
|----|---------|-------------|-------------------------|
| distance < largeur / 2 | asphalte | 1,0 | faible |
| bord de piste (~1 m) | vibreur | 0,9 | moyenne |
| au-delà | herbe | 0,5 | moyenne |
| zones `sand` du fichier | sable | 0,6 | **très forte** |
| bord du terrain | mur | — | collision |

*(valeurs de départ, à régler en jouant)*

- [x] Grille allouée dynamiquement dans **un seul tableau 1D** : `cells[y * w + x]`
- [x] Distance point ↔ segment pour trouver la distance à la ligne centrale
- [x] `Surface terrain_at(const Terrain *t, Vec2 pos)` en O(1)
- [x] Surface lue **sous chaque roue** (4 roues, moyenne par essieu) : une voiture
      à cheval sur l'herbe devient instable
- [x] μ et résistance au roulement dépendent de la surface
- [x] Bacs à sable déclarés dans le fichier du circuit
- [x] Murs : collision des 4 coins de la voiture avec le bord du terrain (rebond amorti)
- [x] Dessin du terrain **une seule fois** dans une `RenderTexture2D`, puis réaffiché
      chaque image (beaucoup plus rapide que redessiner chaque case)
- [x] Bonus : projections d'herbe et de sable (particules)

**Notions :** tableaux 2D aplatis, géométrie (distance point-segment), précalcul vs calcul
à la volée, performance.

---

## Étape 6 — Mode Jouer complet

**Objectif :** un vrai jeu : menu, choix du circuit, tours chronométrés, meilleurs temps sauvegardés.

- [x] **Checkpoints** le long de la piste : un tour ne compte que si on les passe tous
      dans l'ordre (pas de raccourci)
- [x] Chrono du tour en cours, meilleur tour, temps par secteur
- [x] Tour invalidé si les 4 roues quittent la piste (option)
- [x] **Machine à états** pour les écrans :
      `MENU → CHOIX_CIRCUIT → COURSE ⇄ PAUSE → RÉSULTATS`
- [x] Menu principal : « Jouer » / « Entraîner l'IA » / « Regarder l'IA » / « Quitter »
- [x] Meilleurs temps sauvegardés dans un fichier
- [ ] **Fantôme** : enregistrer la trajectoire du meilleur tour et la rejouer en transparence
- [x] Dossier `voitures/` : un fichier par voiture (nom, couleurs, réglages), choix dans le menu

**Notions :** machine à états (`enum` + `switch`), organisation d'un gros programme,
sauvegarde / chargement de données.

🎉 **Fin de la partie 1 : tu as un vrai jeu de course jouable.**

---

# Partie 2 — L'IA

### Comment l'IA va piloter

```
 capteurs                    réseau de neurones                commandes
 ┌────────────────────┐      ┌─────────────────────┐      ┌──────────────┐
 │ 9 rayons (distance │      │                     │      │ volant       │
 │ aux bords)         │ ───► │  13 → 16 → 16 → 2   │ ───► │ gaz / frein  │
 │ vitesse, glisse... │      │  (~530 « poids »)   │      │              │
 └────────────────────┘      └─────────────────────┘      └──────────────┘
```

Le « cerveau » de l'IA n'est qu'une liste d'environ 530 nombres (les **poids**).
**Apprendre = trouver les bons poids.** Le projet explore deux grandes familles de méthodes :

- **Évolution** (étapes 9–10) : on essaie plein de cerveaux, on garde les meilleurs,
  on les mélange et on les modifie un peu. Peu de maths, résultats rapides et spectaculaires.
- **Gradient** (étapes 11–12) : on calcule dans quelle direction modifier chaque poids pour
  réduire l'erreur (**rétropropagation**). C'est le moteur de tout le deep learning moderne.

---

## Étape 7 — Simulation sans écran & capteurs

**Objectif :** `./bin/circuit --headless` simule une minute de course en quelques
millisecondes, et la voiture « voit » la piste grâce à des capteurs.

- [ ] Vérifier qu'aucun fichier de simulation n'inclut `raylib.h`
      (bonus : une cible `make` qui compile la simulation **sans** `-lraylib` pour le prouver)
- [ ] Un `World` (circuit + terrain) partagé **en lecture seule** et des `Car` indépendantes
      → plusieurs voitures sur la même piste, sans collisions entre elles
- [ ] Lire les arguments de la ligne de commande (`argc` / `argv`)
- [ ] **Raycasts** : 9 rayons de −90° à +90° partant de la voiture ; on avance pas à pas
      jusqu'à sortir de l'asphalte → distance normalisée entre 0 et 1
- [ ] Autres entrées : vitesse, vitesse latérale (glisse), vitesse de rotation,
      angle entre la voiture et la direction de la piste
- [ ] **Progression** : projeter la position sur la ligne centrale → abscisse `s`
      (attention au passage de la ligne d'arrivée !)
- [ ] Dessiner les rayons en mode debug
- [ ] Test de **déterminisme** : deux simulations avec les mêmes entrées ⇒ positions finales
      strictement identiques (`==` sur les `float`)
- [ ] Mesurer la vitesse : combien de pas de simulation par seconde ? (`clock()`)

**Notions :** architecture découplée, `argc` / `argv`, `const` correctness, mesure de
performance, déterminisme des calculs flottants.

---

## Étape 8 — Un réseau de neurones fait main

**Objectif :** un **perceptron multicouche** (MLP) écrit à la main prend les capteurs en entrée
et sort les commandes. Avec des poids aléatoires, la voiture fait n'importe quoi : c'est normal !

Un neurone : `sortie = activation(Σ poids_i × entrée_i + biais)`.
Une couche = plusieurs neurones. Un réseau = plusieurs couches.

```
entrées (13) ──► cachée (16, tanh) ──► cachée (16, tanh) ──► sorties (2, tanh)
                                                              ├─ volant ∈ [−1, 1]
                                                              └─ accel  ∈ [−1, 1]  (> 0 gaz, < 0 frein)
```

```c
typedef struct {
    int    n_layers;   // nombre de couches, entrée comprise
    int   *sizes;      // sizes[0] = nb d'entrées … sizes[n_layers - 1] = nb de sorties
    float *params;     // TOUS les poids et biais, à la suite, dans un seul tableau
    int    n_params;
} NeuralNet;
```

> Pourquoi un seul tableau ? Pour l'algorithme génétique (étape 9), un cerveau devient un
> **génome** : une simple liste de `float` facile à copier, croiser et muter.

- [ ] `nn_create` / `nn_free` (tailles de couches quelconques)
- [ ] `nn_forward(const NeuralNet *nn, const float *in, float *out)` :
      produit matrice × vecteur + biais + activation
- [ ] Initialisation aléatoire (Xavier : uniforme dans ±1/√(nb d'entrées de la couche))
- [ ] Ton propre **générateur aléatoire** avec graine (`rng.c`, algorithme xorshift) :
      `rand()` n'est ni rapide ni reproductible d'une machine à l'autre
- [ ] `nn_save` / `nn_load` en binaire (`fwrite` / `fread`) dans `brains/`
- [ ] Test : un petit réseau aux poids choisis **à la main** calcule XOR (`tests/test_nn.c`)
- [ ] **Normaliser** toutes les entrées entre −1 et 1 (sinon la vitesse en m/s écrase tout le reste)
- [ ] Brancher : capteurs → `nn_forward` → `CarInput` → `car_update`

**Notions C :** arithmétique de pointeurs, allocation de tailles variables, fichiers binaires.
**Notions ML :** neurone, poids, biais, fonction d'activation, propagation avant,
normalisation des entrées.

---

## Étape 9 — Neuroévolution : les voitures apprennent

**Objectif :** une population de 200 voitures apprend à faire le tour de l'ovale, génération
après génération. Tu regardes l'IA progresser en direct.

```
1. Créer N cerveaux aléatoires
2. Faire rouler chaque voiture (sans écran) pendant T secondes maximum
3. Calculer sa fitness (son score)
4. Garder les meilleurs, fabriquer les autres par sélection + croisement + mutation
5. Retour en 2
```

- [ ] **Fitness** : distance parcourue le long de la piste (`s`) + bonus par tour complété
      − pénalités (temps dans l'herbe ou le sable, chocs contre les murs)
- [ ] Arrêter tôt une voiture coincée (aucun progrès pendant 3 s) ou qui roule à l'envers :
      l'entraînement va beaucoup plus vite
- [ ] Sélection par **tournoi** : on tire k cerveaux au hasard, le meilleur devient parent
- [ ] **Croisement** uniforme : chaque poids vient du parent A ou du parent B
- [ ] **Mutation** gaussienne : chaque poids a p % de chances de recevoir un bruit `N(0, σ)`
      (méthode de Box-Muller pour tirer une gaussienne)
- [ ] **Élitisme** : les 5 meilleurs passent tels quels à la génération suivante
- [ ] Mode visuel : toute la génération à l'écran (semi-transparente), la meilleure en couleur
- [ ] Contrôle du temps : ×1, ×10, max (headless pur)
- [ ] Sauvegarder le meilleur cerveau à chaque génération, et un journal `logs/train.csv`
      (génération, fitness max, fitness moyenne, graine, hyperparamètres)
- [ ] Afficher la **courbe d'apprentissage** dans le HUD
- [ ] Mode « Regarder l'IA » : charger un cerveau sauvegardé et le regarder piloter

**Notions C :** tableaux de `struct`, `qsort` et pointeurs de fonctions, `memcpy`.
**Notions ML :** fonction objectif, exploration vs exploitation, hyperparamètres
(taille de population, taux de mutation, σ), et ***reward hacking*** : l'IA trouvera une
faille dans ta fitness pour tricher. Ça arrivera, et c'est très instructif !

---

## Étape 10 — Généraliser et accélérer

**Objectif :** une IA entraînée sur certains circuits sait piloter sur un circuit
**qu'elle n'a jamais vu**. L'entraînement utilise tous les cœurs du processeur.

- [ ] Constater le **surapprentissage** : une IA entraînée sur un seul circuit l'apprend
      « par cœur » et échoue ailleurs
- [ ] Évaluer chaque cerveau sur plusieurs circuits (fitness = moyenne, ou minimum)
- [ ] **Circuits d'entraînement / circuits de test** : garder 1 ou 2 circuits jamais vus
      pendant l'entraînement pour mesurer la vraie performance
- [ ] **Curriculum** : commencer par l'ovale, ajouter les circuits difficiles quand l'IA progresse
- [ ] Un peu de bruit (position de départ, capteurs) pour rendre l'IA robuste
- [ ] **Multithreading** avec `pthread` : chaque thread évalue une partie de la population
      (les voitures sont indépendantes → parallélisme facile). Un générateur aléatoire **par thread** !
- [ ] Mesurer le gain : temps par génération avec 1, 2, 4, 8 threads
- [ ] Bonus : générateur de circuits aléatoires → une infinité de circuits d'entraînement

**Notions C :** threads, données partagées en lecture seule, *race conditions*, `-pthread`.
**Notions ML :** généralisation, surapprentissage, jeu de test, curriculum, augmentation de données.

---

## Étape 11 — Rétropropagation : l'IA t'imite

**Objectif :** comprendre et coder la **descente de gradient**, le cœur du deep learning.
Application : l'IA apprend à conduire en **imitant tes tours** (*behavior cloning*).

D'abord sur des problèmes jouets, ensuite sur la voiture :

- [ ] Fonction de perte : erreur quadratique moyenne (MSE)
- [ ] **Rétropropagation** : calculer `∂perte / ∂poids` pour chaque poids, couche par couche,
      en partant de la fin (dérivation en chaîne)
- [ ] **Vérification du gradient** : comparer avec la dérivée numérique
      `(f(w + ε) − f(w − ε)) / 2ε` — indispensable pour trouver les bugs
- [ ] Descente de gradient stochastique (SGD) par mini-lots, puis l'optimiseur **Adam**
- [ ] Test 1 : apprendre XOR (sans poids choisis à la main, cette fois)
- [ ] Test 2 : apprendre `sin(x)` et dessiner la courbe apprise par-dessus la vraie
- [ ] En mode Jouer, enregistrer à chaque pas `(capteurs, commandes)` dans `recordings/`
- [ ] Entraîner le réseau à prédire **tes** commandes à partir des capteurs → l'IA conduit « comme toi »
- [ ] Observer la limite : l'IA ne sait pas rattraper une erreur que tu n'as jamais faite
      (*distribution shift*)
- [ ] Combiner : partir du cerveau cloné et l'améliorer par neuroévolution →
      bien plus rapide qu'en partant de zéro

**Notions C :** buffers de gradients, gros fichiers binaires, précision des `float`.
**Notions ML :** perte, gradient, dérivation en chaîne, taux d'apprentissage, mini-lots,
époques, apprentissage supervisé vs évolution.

---

## Étape 12 (bonus) — L'IA surpuissante

Pistes pour aller plus loin, au choix :

- [ ] **Apprentissage par renforcement** : REINFORCE (*policy gradient*), puis PPO —
      l'IA apprend par essai-erreur en réutilisant la rétropropagation de l'étape 11
- [ ] **Objectif chrono** : fitness = temps au tour → l'IA découvre seule la trajectoire
      idéale (point de corde, freinage tardif)
- [ ] **Course humain vs IA** sur le même circuit
- [ ] Tableau des records : meilleur tour humain vs meilleur tour IA, par circuit
- [ ] Visualiser le cerveau : le réseau et l'activation de ses neurones en direct
- [ ] Éditeur de circuits à la souris (ajouter / déplacer des points, sauvegarder)
- [ ] Pluie : adhérence réduite partout, l'IA doit s'adapter
- [ ] Collisions entre voitures et vraie course à plusieurs IA

**Notions ML :** récompense, politique, fonction de valeur, avantage, variance.

---

## Conseils généraux

- **Physique** : dessine les vecteurs à l'écran. Un bug invisible devient évident quand on le voit.
- **Un réglage à la fois** : quand la voiture se comporte mal, ne change qu'une constante à la fois.
- **ML** : commence toujours petit (ovale, peu de capteurs, petite population) et vérifie que
  ça apprend **avant** de compliquer.
- **Reproductibilité** : note la graine aléatoire et les hyperparamètres de chaque entraînement.
- **Performance** : `make` compile en `-O2` ; `make debug` en `-O0` avec les sanitizers.
  Entraîne toujours avec la version optimisée.
- **Git** : un commit par avancée, un tag par étape (`git tag etape-3`) pour pouvoir revoir
  l'évolution du projet.

## Ressources

- [Cheatsheet raylib](https://www.raylib.com/cheatsheet/cheatsheet.html) — toutes les fonctions sur une page
- *Car Physics for Games*, Marco Monster — physique de voiture pour les jeux (modèle bicyclette, dérive)
- *Neural Networks: Zero to Hero*, Andrej Karpathy (vidéos) — la rétropropagation expliquée en codant
- *Neural networks*, 3Blue1Brown (vidéos) — l'intuition visuelle des réseaux de neurones
- *Reinforcement Learning: An Introduction*, Sutton & Barto — la référence pour l'étape 12
