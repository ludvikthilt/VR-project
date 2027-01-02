# EQUIPE

Sujet : **VR-10 — La chambre d'une personne âgée, sans chute**
Classe : **ANI-IA-4087**
Équipe : binôme. Les modules sont répartis entre les deux membres.

## Membres
| Matricule | Nom | Compte GitHub |
|---|---|---|
| 23P001 | NOUHOUM NZOUPE Siméon | `Simeon0477` |
| 23P003 | TETKA Ludovic Thibaud | `ludvikthilt` |

## Modules
| Module | Dossier | Contenu | Responsable | Jalon |
|---|---|---|---|---|
| Pièce | `src/piece/` | Cotes, murs, porte, mètre virtuel, tête et deux yeux (IPD) | TETKA Ludovic Thibaud (23P003) | S1 |
| Meubles | `VR-project/Resources/Models/` | Chargement des 5 meubles `.obj`, mise à l'échelle, disposition de départ | NOUHOUM NZOUPE Siméon (23P001) | S2 |
| Interaction | `src/interaction/`, `src/son/Effets`, `tests/` | Viser, saisir / poser / déplacer / tourner les meubles, téléportation, marche retenue par les murs, sons des gestes | TETKA Ludovic Thibaud (23P003) | S3 |
| Rendu | `src/rendu/`, `generer_meubles.py`, `generer_textures.py` | Décor de la chambre et jardin, lumières, modèles détaillés, textures et matières, petits objets saisissables | TETKA Ludovic Thibaud (23P003) | S3 |
| Interface | `src/panneau/`, `src/son/`, intégration dans `src/piece/piece.cpp` | Panneau d'aide dans l'espace et tic-tac placé ; barres d'appui à réaliser | NOUHOUM NZOUPE Siméon (23P001) | S3 |
| Intégration et mesures S4 | `src/piece/piece.cpp`, `MESURES.md` | Consolidation de l'arbre source, diagnostic mono/stéréo et readback, mesures | NOUHOUM NZOUPE Siméon (23P001) | S4 |
| Trajet, obstacles et nuit (propre à VR-10) | `src/trajet/`, `src/piece/Exercice.hpp` | Trajet lit → porte tracé au sol, largeur libre la plus étroite, obstacles bas marqués, nuit à la veilleuse, disposition d'exercice | Prévu : NOUHOUM NZOUPE Siméon (23P001) ; réalisé : TETKA Ludovic Thibaud (23P003) | S5 |
| Sauvegarde | `src/piece/Sauvegarde.hpp`, `src/piece/Sauvegarde.cpp` | Enregistrer et recharger les positions et orientations des meubles et petits objets | Prévu : TETKA Ludovic Thibaud (23P003) ; réalisé : NOUHOUM NZOUPE Siméon (23P001) | S5 |
| Aménagements | `src/piece/Amenagements.*` | Trois aménagements à comparer, reprise au lancement, changements non gardés | TETKA Ludovic Thibaud (23P003) | S5 |
| Mesures et performances | `MESURES.md` | Temps d'image, prédiction de pose, coût de la stéréo | Chaque membre sur sa machine | S1, S4 |

Changement de répartition au jalon 3 (19 décembre 2026, d'un commun accord) : Siméon avait déjà le code du panneau
et du son ; Ludovic prend donc l'interaction avec les meubles, et Siméon l'interface.

L'arbre de sources unique est `src/` à la racine du dépôt. L'ancien arbre `VR-project/VR-project/src/` a été supprimé ;
Jenga compile maintenant les modules racine.

Au jalon 5, deux modules ont été faits par l'autre membre que celui prévu : Siméon a écrit la sauvegarde
(`src/piece/Sauvegarde.*`), et Ludovic le trajet avec ses obstacles et la nuit à la veilleuse (`src/trajet/`, D27 et D28), avec
la disposition d'exercice (D29).
