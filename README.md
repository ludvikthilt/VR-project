# VR-10 — La chambre d'une personne âgée, sans chute

## Le but (en trois lignes)
La chambre d'une personne âgée qui vit chez elle, reproduite à ses cotes réelles dans le simulateur NKXR.
On y réaménage les meubles pour dégager le trajet du lit à la porte, puis on vérifie ce trajet de nuit,
à la seule lumière d'une veilleuse. Le projet s'adresse à la famille de cette personne.

## Kit et outils
- **Jenga 2.8.4** (version installée sur la machine de mesure, SUNSET).
- **Kit « VR », construit par l'équipe le 6 décembre 2026 à 21 h 30** avec `jenga kit`, à partir du dépôt
  Rihen-Universe/Nkentseu : modules NKXR, NKRenderer, NKRHI, NKAudio, NKCanvas et NKGui.
  Windows x86_64, compilé avec le clang de MSYS2 (voir la décision D2 dans `DECISIONS.md`).
- Les kits fournis (R3D du 14 octobre, NKXR et NKCanvas du 7 novembre 2026) sont compilés avec libc++ et ne se lient
  pas avec notre compilateur : nous ne les utilisons pas.
- Le kit n'embarque pas les shaders : `Resources/NKRenderer/Shaders` et `Resources/NKRenderer/LUT` sont copiés depuis
  le dépôt Nkentseu dans le dossier du projet.

### Reconstruire le kit sur une autre machine
Le dossier `VR-project/Kits/` n'est pas versionné (`.gitignore`). Depuis un clone du dépôt Nkentseu, avec le clang de MSYS2 :

    jenga kit --target NKXR,NKRenderer,NKAudio,NKCanvas,NKGui --config Debug --config Release --platform Windows --name VR --output <dépôt>/VR-project/Kits/VR --build

Puis copier `Resources/NKRenderer/Shaders` et `Resources/NKRenderer/LUT` si le dossier du projet ne les a pas déjà.

## Construire et lancer

Le projet a été construit et lancé en **Debug** et en **Release**.
`jenga run` lance le dernier binaire construit : après une modification du code, reconstruisez la configuration avant de lancer.
Le seul arbre de code source est `src/` à la racine du dépôt ; la configuration Jenga le compile depuis le workspace.

Depuis le dossier `VR-project` du workspace Jenga :

    jenga info
    jenga build --config Debug
    jenga run --config Debug

Pour la configuration **Release**: 

    jenga info
    jenga build --config Release
    jenga run --config Release

Lancez toujours depuis ce dossier : NKRenderer cherche `Resources/NKRenderer/Shaders` relativement au dossier courant,
et le rapport `mesures_image.txt` s'y écrit. Les ressources de l'application (modèles et textures) restent dans
`VR-project/Resources/`.


### Choix du backend graphique
Le backend se choisit par la variable d'environnement `VR_BACKEND` (`opengl`, `vulkan`, `dx12`, `dx11` ou `auto`).
Par défaut : **OpenGL**, le seul qui rende la scène avec nos kits (voir D3).

    $env:VR_BACKEND = "opengl"
    jenga run

### Commandes dans le simulateur
La liste complète, avec les équivalents sur casque, est dans `docs/TOUCHES.md`.

| Touche | Action |
|---|---|
| Souris | Tourner la tête |
| ZQSD / WASD | Se déplacer |
| Espace / C | Monter / descendre |
| Maj | Sprint |
| PgUp / PgDn | Écart des yeux ±1 mm |
| Clic droit maintenu | Saisir le meuble ou l'objet visé (lampe, livre, plaid) ; relâcher le pose (grip sur casque) |
| Flèches haut / bas | Éloigner / rapprocher le meuble tenu (stick gauche) |
| J / L | Tourner le meuble tenu d'un quart de tour (stick droit) |
| Clic gauche, rayon sur le sol | Se téléporter au point visé (gâchette) |
| R | Remettre les meubles à leur place de départ |
| F1 / F2 / F3 | Passer à l'aménagement 1, 2 ou 3, pour comparer (D25) |
| F5 | Garder la disposition dans l'aménagement affiché |
| F9 | Relire l'aménagement affiché |
| F4 | Exercice : les mêmes objets, un trajet plus long et encombré (D29) |
| T / N / P | Trajet lit-porte (D27) / nuit à la veilleuse (D28) / panneau d'aide |
| Échap | Quitter proprement |

Au démarrage, une sauvegarde valide est rechargée automatiquement. Le fichier conserve la position et l’orientation
des meubles et petits objets ; la hauteur et le support des petits objets sont recalculés. `R` réinitialise la scène
pour la session en cours sans effacer la sauvegarde.

Le rayon bleu part de la main droite simulée (sous le regard, un peu à droite). Le meuble visé est détouré en doré ; le
meuble tenu devient vert, et rouge quand la place demandée est prise (mur ou autre meuble, décision D8). Un petit objet
se pose sur le meuble ou au sol sous lui, et suit le meuble qui le porte (D13).

### Mesurer le coût stéréo et l'optimisation

Pour arrêter automatiquement après 600 images mesurées, définissez `VR_MEASURE_EXIT=1`. `VR_READBACK=1` réactive
l'allocation de readback des cibles pour la mesure « avant » ; par défaut elle est désactivée, car aucun readback CPU
n'est utilisé. `VR_MONO_TEST=1` saute le rendu du second œil : ce mode de diagnostic estime le surcoût du rendu stéréo et
ne constitue ni un mode mono XR complet ni une configuration de jeu.

    $env:VR_MEASURE_EXIT = "1"
    $env:VR_READBACK = "1"  # avant
    jenga run --config Debug
    $env:VR_READBACK = "0"  # après
    jenga run --config Debug
    $env:VR_MONO_TEST = "1" # comparaison stéréo / mono
    jenga run --config Debug

Le rapport enregistre les conditions `stereo` et `readback`, le GPU réellement utilisé, le backend, la pose simulée,
le processeur, le mode d’alimentation, le GUID du profil Windows, le décor et l’état du vsync avec les statistiques.
Par défaut, le vsync est désactivé pour ne pas compter l’attente de la fenêtre miroir dans `TRAVAIL` ;
`VR_VSYNC=1` le réactive. `VR_SANS_DECOR=1` est un diagnostic qui retire le décor, sans retirer la pièce ni les meubles.
Pour comparer Debug et Release, reprendre la pose fixe, le même GPU et les mêmes conditions décrits dans `MESURES.md`.
Retirez les variables d'environnement après les mesures.

## Organisation du dépôt
| Fichier / dossier | Contenu |
|---|---|
| `EQUIPE.md` | Les modules et leur responsable |
| `DECISIONS.md` | Les décisions prises, avec leurs raisons |
| `MESURES.md` | Chaque chiffre avec sa machine, sa méthode et sa date |
| `CREDITS.md` | Tout ce que l'équipe n'a pas fait elle-même |
| `journal/<matricule>.md` | Le journal de bord de chaque membre |
| `docs/TOUCHES.md` | Toutes les touches : regarder, se déplacer, saisir, régler, quitter (simulateur et casque) |
| `docs/PIECE.md` | Plan coté, mètre virtuel, mobilier |
| `src/piece/piece.cpp` | Chambre, point d'entrée NKXR, rendu stéréo et mesures |
| `src/piece/Amenagements.*` | Trois aménagements à comparer (D25) |
| `src/piece/Exercice.hpp` | Disposition d'exercice (D29) |
| `src/trajet/` | Trajet lit-porte, largeur libre, obstacles bas, part éclairée (D27, D28) |
| `src/piece/Sauvegarde.hpp`, `src/piece/Sauvegarde.cpp` | Sauvegarde versionnée et validation de l'aménagement |
| `src/interaction/` | Interaction avec les meubles et téléportation (module de Ludovic) |
| `src/panneau/` | Panneau d'aide dans l'espace, projeté séparément dans chaque œil |
| `src/rendu/` | Décor, matériaux et éclairage |
| `src/son/` | Son placé dans la pièce, lié à la tête et à la table de chevet |
| `generer_textures.py`, `VR-project/Resources/Textures/` | Les textures de détail calculées (D14) : `python generer_textures.py` les régénère (PIL et numpy) |
| `VR-project/Resources/Models/` | Les cinq meubles `.obj` et leurs `.mtl` |
| `generer_meubles.py` | Le programme qui produit les cinq meubles détaillés et les trois petits objets (écrit par Claude, D12, D13) : `python generer_meubles.py` les régénère dans `Resources/Models` |

## Équipe
Binôme : NOUHOUM NZOUPE Siméon (23P001) et TETKA Ludovic Thibaud (23P003). Détail dans `EQUIPE.md`.

## Tests et mesures
Tests de l'interaction, sans fenêtre ni casque (depuis la racine, clang de MSYS2) :

    clang++ -std=c++17 -Isrc -IVR-project/Kits/VR/include tests/test_interaction.cpp src/interaction/Interaction.cpp VR-project/Kits/VR/lib/Release-Windows/NKMath.lib -o test_interaction.exe
    ./test_interaction.exe

Les autres tests se compilent de la même façon :

| Test | Sources en plus de `Interaction.cpp` | Argument |
|---|---|---|
| `tests/test_trajet.cpp` | `src/trajet/Trajet.cpp` | |
| `tests/test_amenagements.cpp` | `src/piece/Amenagements.cpp src/piece/Sauvegarde.cpp` | un dossier vide existant |
| `tests/SauvegardeTests.cpp` | `src/piece/Sauvegarde.cpp` | |

Mesures S4 (secteur branché, après `jenga build --config Release`) : `pwsh -File mesurer.ps1`.
