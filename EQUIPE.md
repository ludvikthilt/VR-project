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
| Interaction | `VR-project/src/` et `VR-project/Resources/Models/` | Chargement des 5 meubles `.obj`, saisir / poser / déplacer, mode de déplacement | NOUHOUM NZOUPE Siméon (23P001) | S2 |
| Interface | `VR-project/src/` | Panneau lisible, son placé, mode nuit et veilleuse, barres d'appui | TETKA Ludovic Thibaud (23P003) | S3 |
| Trajet et obstacles (propre à VR-10) | `VR-project/src/` | Trajet lit → porte tracé au sol, largeur libre la plus étroite, obstacles bas marqués | NOUHOUM NZOUPE Siméon (23P001) | S3–S4 |
| Sauvegarde | `VR-project/src/` | La pièce s'enregistre et se recharge | TETKA Ludovic Thibaud (23P003) | S5 |
| Mesures et performances | `MESURES.md` | Temps d'image, prédiction de pose, coût de la stéréo | Chaque membre sur sa machine | S1, S4 |

À ce jour, le code de la pièce, de la tête, des deux yeux et de la mesure du temps d'image est dans
`VR-project/src/main.cpp`. Il sera découpé en dossiers par module au fil des jalons.

