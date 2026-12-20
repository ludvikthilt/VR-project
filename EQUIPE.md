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
| Pièce | `VR-project/src/` | Cotes, murs, porte, mètre virtuel, tête et deux yeux (IPD) | TETKA Ludovic Thibaud (23P003) | S1 |
| Meubles | `VR-project/Resources/Models/` | Chargement des 5 meubles `.obj`, mise à l'échelle, disposition de départ | NOUHOUM NZOUPE Siméon (23P001) | S2 |
| Interaction | `VR-project/src/interaction/` | Viser, saisir / poser / déplacer / tourner les meubles, mode de déplacement (téléportation) | TETKA Ludovic Thibaud (23P003) | S3 |
| Rendu | `VR-project/src/rendu/`, `generer_meubles.py`, `generer_textures.py` | Décor de la chambre et jardin, lumières, modèles détaillés, textures et matières, petits objets saisissables | TETKA Ludovic Thibaud (23P003) | S3 |
| Interface | `VR-project/src/panneau/`, `VR-project/src/son/`, intégration dans `VR-project/src/main.cpp` | Panneau d'aide dans l'espace et tic-tac placé ; mode nuit, veilleuse et barres d'appui à réaliser | NOUHOUM NZOUPE Siméon (23P001) | S3 |
| Trajet et obstacles (propre à VR-10) | `VR-project/src/` | Trajet lit → porte tracé au sol, largeur libre la plus étroite, obstacles bas marqués | NOUHOUM NZOUPE Siméon (23P001) | S3–S4 |
| Sauvegarde | `VR-project/src/` | La pièce s'enregistre et se recharge | TETKA Ludovic Thibaud (23P003) | S5 |
| Mesures et performances | `MESURES.md` | Temps d'image, prédiction de pose, coût de la stéréo | Chaque membre sur sa machine | S1, S4 |

Changement de répartition au jalon 3 (19 décembre 2026, d'un commun accord) : Siméon avait déjà le code du panneau
et du son ; Ludovic prend donc l'interaction avec les meubles, et Siméon l'interface.

À ce jour, le code de la pièce, de la tête, des deux yeux et de la mesure du temps d'image est dans
`VR-project/src/main.cpp`. L'interaction, le panneau et le son sont dans leurs propres dossiers
(`VR-project/src/interaction/`, `VR-project/src/panneau/` et `VR-project/src/son/`).

