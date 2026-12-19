# CREDITS

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

## Moteur et outils
| Élément | Source | Usage |
|---|---|---|
| Moteur Nkentseu (NKXR, NKRenderer, NKRHI, NKAudio, NKWindow, etc.) | Dépôt Rihen-Universe/Nkentseu | Moteur, rendu, simulateur XR |
| Kit « VR » (29 modules) | Construit par l'équipe le 6 décembre 2026 à 21 h 30 avec `jenga kit`, à partir du dépôt ci-dessus | Édition de liens du projet |
| Jenga 2.8.4 | Rihen | Build |
| Kit « VR » de la machine de Ludovic (29 modules) | Reconstruit par Ludovic (23P003) le 19 décembre 2026 avec `jenga kit`, à partir de son clone local du dépôt Rihen-Universe/Nkentseu (commit `465b791`, sans mise à jour), avec le clang de MSYS2 | Édition de liens du projet sur sa machine |
| Shaders (`Resources/NKRenderer/Shaders/`) et tables LTC (`Resources/NKRenderer/LUT/`) | Copiés depuis le dépôt Rihen-Universe/Nkentseu | Rendu |

Les kits R3D (14 octobre 2026), NKXR et NKCanvas (7 novembre 2026), fournis par le cours, ont été examinés mais ne sont
pas utilisés (compilés avec libc++, voir D2).

## Code
| Fichier | Source | Ce que nous avons changé |
|---|---|---|
| `VR-project/src/main.cpp` | Adapté de `Applications/NKXRDemo/src/NKXRDemo/main.cpp` (dépôt Rihen-Universe/Nkentseu) ; rédigé avec l'aide de Claude (Anthropic) | Seul le chemin « simulateur » est conservé. Ajouts : la chambre aux cotes mesurées (sol, plafond, murs, porte collée au mur, fenêtre), les cinq meubles chargés depuis `Resources/Models` (tableau `kMeubles`), l'écart des yeux réglable (PgUp / PgDn), la mesure du temps d'image (période et travail, 120 images d'échauffement puis 600 mesurées) avec la configuration lue dans le chemin de l'exécutable, le choix du backend par `VR_BACKEND` (OpenGL par défaut), le retournement de l'image des yeux sous OpenGL |



## Modèles 3D (S2)
| Fichier | Source | Remarque |
|---|---|---|
| `lit.obj`, `table_chevet.obj`, `armoire.obj`, `chaise.obj`, `tapis.obj` et leurs `.mtl` | Produits par Claude (Anthropic), à la demande de l'équipe, au moyen d'un programme Python (`generer_meubles.py`). Le choix des cinq meubles et leur intégration au projet sont faits par l'équipe | Mis à l'échelle dans le code aux dimensions de la chambre (lit 1,50 × 0,95 × 1,90 m ; armoire 2,00 × 2,00 × 0,55 m ; autres meubles : valeurs par défaut) |


