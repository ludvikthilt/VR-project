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
| `VR-project/src/main.cpp` | Adapté de `Applications/NKXRDemo/src/NKXRDemo/main.cpp` (dépôt Rihen-Universe/Nkentseu) ; rédigé avec l'aide de Claude (Anthropic) | Seul le chemin « simulateur » est conservé. Ajouts : la chambre aux cotes mesurées, les meubles, l'écart des yeux réglable, les mesures de temps d'image, le backend `VR_BACKEND` et le retournement OpenGL ; intégration des modules interaction, rendu, panneau et son |
| `VR-project/src/panneau/Panneau.hpp`, `Panneau.cpp` | Développés par NOUHOUM NZOUPE Siméon (23P001) | Panneau d'aide ancré dans la pièce et projeté séparément pour chaque œil |
| `VR-project/src/son/Son.hpp`, `Son.cpp` | Développés par NOUHOUM NZOUPE Siméon (23P001) | Tic-tac synthétisé et placé dans la pièce ; la source suit la table de chevet et l'écouteur suit la tête |



| `generer_textures.py` et `VR-project/Resources/Textures/*.png` | Programme écrit par Claude (Anthropic) à la demande de l'équipe ; les images sont CALCULÉES (bruit filtré, sinus), aucune image externe | Textures de détail : bois, tissu, coton, laine, plâtre, métal, papier peint (D14), façade de l'aplat d'horizon (D15) |
| `VR-project/src/rendu/Materiaux.hpp`, `Materiaux.cpp` | Écrits pour le projet avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) ; l'usage de `NkMaterial` suit `Applications/Sandbox/src/Demo/Demo4_Materials.cpp` du dépôt Nkentseu | Un matériau PBR texturé par matière et par œil (D14) |
| `VR-project/src/rendu/Decor.hpp`, `Decor.cpp` | Écrits pour le projet avec l'aide de Claude (Anthropic), à la demande de Ludovic (23P003) | Module entier (S3) : parquet, plinthes, porte, couloir et ses aplats (D15), fenêtre, jardin et aplat d'horizon, plafonnier, interrupteur, prise, lumières (D10) ; matières des meubles et accessoires (plaid, lampe de chevet, livre) (D11). Dans `main.cpp` : plafond qui porte ombre, vitre transparente, ciel en couleur de fond, réglages SSAO et bloom ; colonne `matieres` et nouvelles couleurs dans `kMeubles` ; petits objets (`dessus`, `petit`), contour de sélection, murs en papier peint, SSAO désactivé (D13, D14) |

## Modèles 3D (S2)
| Fichier | Source | Remarque |
|---|---|---|
| `lit.obj`, `table_chevet.obj`, `armoire.obj`, `chaise.obj`, `tapis.obj` et leurs `.mtl` | Produits par Claude (Anthropic), à la demande de l'équipe, au moyen d'un programme Python (`generer_meubles.py`). Le choix des cinq meubles et leur intégration au projet sont faits par l'équipe. Régénérés le 19 décembre 2026 avec plus de détails (D12), plus `lampe_chevet.obj`, `livre.obj` et `plaid.obj` (D13), par `generer_meubles.py`, réécrit par Claude à la demande de Ludovic (23P003) et versionné à la racine du dépôt | Mis à l'échelle dans le code aux dimensions de la chambre (lit 1,50 × 0,95 × 1,90 m ; armoire 2,00 × 2,00 × 0,55 m ; autres meubles : valeurs par défaut) |


