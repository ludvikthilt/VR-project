# CREDITS

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

## Qui a fait quoi — part de TETKA Ludovic Thibaud (23P003)
Demandé par le formateur le 21 décembre 2026.

| Fait par Ludovic | Produit par Claude (Anthropic) à sa demande | Calculé par un programme |
|---|---|---|
| Relevé des cotes au mètre ruban ; choix (sujet, décor gardé ou rejeté, comportement attendu) ; essais dans le simulateur et retours ; construction du kit et mesures sur THILT | Le code de `src/interaction/`, `src/rendu/`, `src/son/Synthese`, `src/son/Effets`, `tests/`, `mesurer.ps1`, les deux générateurs Python et une première rédaction des documents | Les `.obj` et `.mtl` (`generer_meubles.py`) et les 24 images (`generer_textures.py`) |

L'essentiel des plus de 24 000 lignes arrivées au jalon 3 sont ces modèles calculés, pas du code écrit à la main.

## Moteur et outils
| Élément | Source | Usage |
|---|---|---|
| Moteur Nkentseu (NKXR, NKRenderer, NKRHI, NKAudio, NKWindow, etc.) | Dépôt Rihen-Universe/Nkentseu | Moteur, rendu, simulateur XR |
| Kit « VR » (29 modules) | Construit par l'équipe le 6 décembre 2026 à 21 h 30 avec `jenga kit`, à partir du dépôt ci-dessus | Édition de liens du projet |
| Jenga 2.8.4 | Rihen | Build |
| Kit « VR » de la machine de Ludovic (29 modules) | Reconstruit par Ludovic (23P003) le 19 décembre 2026 avec `jenga kit`, à partir de son clone local du dépôt Rihen-Universe/Nkentseu (commit `465b791`, sans mise à jour), avec le clang de MSYS2 | Édition de liens du projet sur sa machine |
| Shaders (`Resources/NKRenderer/Shaders/`) et tables LTC (`Resources/NKRenderer/LUT/`) | Copiés depuis le dépôt Rihen-Universe/Nkentseu ; trois fichiers modifiés avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) : `pbr.frag.nksl`, `NkShadowAtlas.glsli`, `NkVoxelAO.glsli` (passages `[VR-10, D24]`) | Rendu |

Les kits R3D (14 octobre 2026), NKXR et NKCanvas (7 novembre 2026), fournis par le cours, ont été examinés mais ne sont
pas utilisés (compilés avec libc++, voir D2).

## Code
| Fichier | Source | Ce que nous avons changé |
|---|---|---|
| `src/piece/piece.cpp` | Adapté de `Applications/NKXRDemo/src/NKXRDemo/main.cpp` (dépôt Rihen-Universe/Nkentseu) ; rédigé avec l'aide de Claude (Anthropic) | Simulateur, chambre aux cotes mesurées, meubles, IPD réglable, mesures de temps d'image, backend `VR_BACKEND`, composition OpenGL ; intégration des modules |
| `src/interaction/Interaction.hpp`, `Interaction.cpp`, `tests/test_interaction.cpp` | Écrits avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) | Saisie, pose, téléportation (S3) ; marche retenue par les murs et les meubles, tests (S4, D22) |
| `src/son/Synthese.*`, `src/son/Effets.*` | Écrits avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) | Sons calculés des gestes (D23) ; le tic-tac de `Son.cpp` (Siméon) utilise maintenant `Synthese` |
| `src/trajet/Trajet.*`, `src/piece/Amenagements.*`, `src/piece/Exercice.hpp`, `tests/test_trajet.cpp`, `tests/test_amenagements.cpp` | Écrits avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) ; les aménagements s'appuient sur `src/piece/Sauvegarde.*` de Siméon (23P001) | Trajet et veilleuse (D27, D28), trois aménagements (D25) ; le mouvement des objets portés est dans `src/interaction/` (D26) |
| `src/panneau/Panneau.hpp`, `Panneau.cpp` | Développés par NOUHOUM NZOUPE Siméon (23P001) | Panneau d'aide ancré dans la pièce et projeté séparément pour chaque œil ; mesures de hauteur de police à l'écran |
| `src/son/Son.hpp`, `Son.cpp` | Développés par NOUHOUM NZOUPE Siméon (23P001) | Tic-tac synthétisé et placé dans la pièce ; la source suit la table de chevet et l'écouteur suit la tête |
| `generer_textures.py` et `VR-project/Resources/Textures/*.png` | Programme écrit par Claude (Anthropic) à la demande de l'équipe ; les images sont CALCULÉES (bruit filtré, sinus), aucune image externe | Textures de détail : bois, tissu, coton, laine, plâtre, métal, papier peint (D14), façade de l'aplat d'horizon (D15) |
| `src/rendu/Materiaux.hpp`, `Materiaux.cpp` | Écrits pour le projet avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) ; l'usage de `NkMaterial` suit `Applications/Sandbox/src/Demo/Demo4_Materials.cpp` du dépôt Nkentseu | Un matériau PBR texturé par matière et par œil (D14) |
| `src/rendu/Decor.hpp`, `Decor.cpp` | Écrits pour le projet avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) | Module entier (S3) : parquet, plinthes, porte, couloir, fenêtre, jardin, lumières, matières des meubles et accessoires ; intégration des ombres, matériaux, objets saisissables, murs texturés et réglages de rendu (D10 à D15) |

## Modèles 3D (S2)
| Fichier | Source | Remarque |
|---|---|---|
| `lit.obj`, `table_chevet.obj`, `armoire.obj`, `chaise.obj`, `tapis.obj` et leurs `.mtl` | Produits par Claude (Anthropic), à la demande de l'équipe, au moyen d'un programme Python (`generer_meubles.py`). Le choix des cinq meubles et leur intégration au projet sont faits par l'équipe. Régénérés le 19 décembre 2026 avec plus de détails (D12), plus `lampe_chevet.obj`, `livre.obj` et `plaid.obj` (D13), par `generer_meubles.py`, réécrit par Claude à la demande de Ludovic (23P003) et versionné à la racine du dépôt | Mis à l'échelle dans le code aux dimensions de la chambre (lit 1,50 × 0,95 × 1,90 m ; armoire 2,00 × 2,00 × 0,55 m ; autres meubles : valeurs par défaut) |


