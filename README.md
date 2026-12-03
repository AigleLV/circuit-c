# 🏎️ CIRCUIT — course automobile & IA en C

Un jeu de course vu de dessus, écrit en **C** (C11) avec [raylib](https://www.raylib.com/) :
une voiture à la physique réaliste sur des circuits entourés d'herbe et de sable…
et une **IA qui apprend à piloter toute seule**, codée de zéro, sans aucune bibliothèque
de machine learning.

Ce projet est avant tout un **projet d'apprentissage**, avec deux objectifs :

- **progresser en C** : simulation physique, fichiers, mémoire dynamique, performances, threads ;
- **apprendre le machine learning** en partant de zéro : réseaux de neurones, algorithmes
  génétiques, rétropropagation — chaque neurone et chaque gradient écrit à la main.

> 🚧 **Projet en cours de développement** — voir [PLAN.md](PLAN.md) pour la feuille de route.

---

## Fonctionnalités

### 🎮 Mode Jouer

- [ ] Physique de voiture réaliste : inertie, freinage, dérapage, sous-virage, survirage, drift au frein à main
- [ ] Plusieurs circuits chargés depuis des fichiers texte : ovale, virages, chicanes
- [ ] Terrain encadré de murs, avec herbe, bacs à sable et vibreurs qui changent l'adhérence
- [ ] Tours chronométrés, checkpoints anti-raccourci, meilleurs temps sauvegardés
- [ ] Fantôme du meilleur tour

### 🧠 Mode IA

- [ ] La voiture « voit » la piste grâce à des capteurs (raycasts)
- [ ] Réseau de neurones codé à la main en C
- [ ] Entraînement par neuroévolution (algorithme génétique) sur des centaines de voitures
- [ ] Simulation sans fenêtre et multi-thread, bien plus rapide que le temps réel
- [ ] Généralisation à des circuits jamais vus pendant l'entraînement
- [ ] Apprentissage par imitation des tours du joueur (rétropropagation)
- [ ] Course humain vs IA

## Comment l'IA apprend

```
 capteurs                    réseau de neurones                commandes
 ┌────────────────────┐      ┌─────────────────────┐      ┌──────────────┐
 │ 9 rayons (distance │      │                     │      │ volant       │
 │ aux bords)         │ ───► │  13 → 16 → 16 → 2   │ ───► │ gaz / frein  │
 │ vitesse, glisse... │      │  (~530 « poids »)   │      │              │
 └────────────────────┘      └─────────────────────┘      └──────────────┘
```

1. Une **population** de voitures démarre avec des cerveaux (des poids) aléatoires.
2. Chaque voiture roule ; son score (**fitness**) mesure la distance qu'elle parcourt sur la piste.
3. Les meilleures sont **sélectionnées**, **croisées** et **mutées** pour former la génération suivante.
4. Génération après génération, les voitures apprennent à suivre la piste… puis à aller vite.

---

## Prérequis

- Un compilateur C (`gcc` ou `clang`)
- `make`
- [raylib](https://www.raylib.com/)

Sur macOS : `xcode-select --install` puis `brew install raylib`.
Sur Debian/Ubuntu : `sudo apt install build-essential libraylib-dev` (ou compiler raylib depuis les sources).

## Installation et lancement

```bash
git clone https://github.com/AigleLV/circuit-c.git
```

```bash
cd circuit-c
```

```bash
make run
```

Autres commandes :

| Commande     | Effet                                          |
|--------------|------------------------------------------------|
| `make`       | Compile le jeu (optimisé) dans `bin/circuit`   |
| `make run`   | Compile puis lance le jeu                      |
| `make debug` | Compile avec symboles de debug + sanitizers    |
| `make clean` | Supprime les fichiers compilés                 |

## Contrôles (mode Jouer)

| Touche       | Action                     |
|--------------|----------------------------|
| `↑`          | Accélérer                  |
| `↓`          | Freiner / marche arrière   |
| `←` `→`      | Tourner                    |
| `Espace`     | Frein à main               |
| `R`          | Recommencer le tour        |
| `Échap`      | Pause / menu               |

---

## Structure du projet

```
.
├── include/      # Headers (.h) : déclarations des types et fonctions
├── src/          # Code source (.c)
├── circuits/     # Circuits au format texte
├── brains/       # Cerveaux d'IA entraînés
├── tests/        # Tests
├── Makefile
├── PLAN.md       # Feuille de route détaillée, étape par étape
└── README.md
```

La simulation (voiture, circuit, terrain, IA) est en C standard pur et **n'utilise jamais
raylib** : seul l'affichage en dépend. C'est ce qui permet d'entraîner l'IA sans fenêtre,
à pleine vitesse.

## Ce que ce projet m'apprend

**En C**

- Organisation d'un projet en plusieurs fichiers, headers et `Makefile`
- Séparation stricte entre la simulation et l'affichage
- `struct`, `enum`, pointeurs, `const`
- Allocation dynamique (`malloc` / `realloc` / `free`) et chasse aux fuites mémoire
- Lecture / écriture de fichiers texte et binaires
- Calcul flottant, intégration numérique, déterminisme
- Performance et multithreading (`pthread`)

**En machine learning**

- Réseau de neurones : neurones, couches, fonctions d'activation, propagation avant
- Neuroévolution : population, fitness, sélection, croisement, mutation
- Généralisation, surapprentissage, jeu d'entraînement / jeu de test
- Rétropropagation et descente de gradient (SGD, Adam)
- Apprentissage supervisé par imitation, puis apprentissage par renforcement

## Licence

Distribué sous licence MIT — voir [LICENSE](LICENSE).
