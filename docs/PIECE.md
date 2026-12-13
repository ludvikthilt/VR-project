# PIECE — La chambre réelle

## La personne servie et l'usage
- **Personne servie** : la grand-tante de Ludovic (23P003), 76 ans.
- **Qui utilise l'application** : sa famille. Elle vit chez elle et a déjà failli tomber la nuit en allant aux toilettes.
- **Usage** : réaménager la chambre pour dégager le trajet du lit à la porte, puis vérifier ce trajet de nuit, à la seule lumière d'une veilleuse.
- **Accord de la personne pour les photos et l'essai filmé** : **pas encore recueilli.** Aucune photo ni vidéo de la chambre
  n'est prise avant cet accord (le sujet exige l'essai « filmé avec son accord »).

## Relevé
- Date du relevé : 1er décembre 2026
- Relevé par : TETKA Ludovic Thibaud (23P003)
- Instrument : mètre ruban
- Repère du simulateur : origine au centre du sol de la pièce ; X = largeur ; Y = hauteur ; Z = longueur ;
  mur d'entrée (porte) côté +Z ; mur du fond côté −Z ; mur gauche côté −X.

## Plan coté — cotes mesurées
Valeurs relevées au mètre ruban et reprises dans le code (`namespace piece`, en tête de `VR-project/src/main.cpp`).
Tolérance exigée : ±2 cm.

| N° | Cote | Mesure réelle (m) | Valeur dans le code (m) | Constante |
|---|---|---|---|---|
| 1 | Largeur intérieure, mur à mur (X) | 3,00 | 3,00 | `kLargeur` |
| 2 | Longueur intérieure, mur du fond au mur d'entrée (Z) | 3,10 | 3,10 | `kLongueur` |
| 3 | Hauteur sol → plafond (Y) | 3,00 | 3,00 | `kHauteur` |
| 4 | Épaisseur des murs | 0,20 | 0,20 | `kEpaisseurMur` |
| 5 | Largeur de la porte | 0,80 | 0,80 | `kPorteLargeur` |
| 6 | Hauteur de la porte | 2,00 | 2,00 | `kPorteHauteur` |
| 7 | Centre de la porte depuis le centre de la pièce (X) | 1,00 | 1,00 | `kPorteCentreX` |

La source unique de ces valeurs est le bloc `namespace piece` de `main.cpp` (décision D1).

## Ce que la scène construit
- Volume intérieur exactement aux cotes 1 à 3 ; les murs, le sol et le plafond sont bâtis **autour** de ce volume.
- Le mur d'entrée (+Z) est en trois morceaux autour de l'ouverture de la porte (cotes 5 à 7).
- Départ du joueur : face au mur du fond, à 0,90 m du mur d'entrée, yeux à 1,60 m du sol.

## Le mètre virtuel
- Hauteur : 1,00 m (`kMetreHauteur`), en dix segments de 10 cm, alternativement rouges et blancs.
- Position : au sol, dans l'angle du fond à gauche (−X, −Z), à 0,35 m de chacun des deux murs.
- Il sert de repère de taille dans les captures du simulateur.

## Mobilier (S2)
Cinq modèles `.obj` ont été produits avec l'aide de Claude (voir `CREDITS.md`). Chaque modèle est en mètres, son dessous est
à y = 0 et son centre est sur l'axe vertical
| Meuble | Modèle | Dimensions du modèle L × H × P (m) |
|---|---|---|
| Lit | `lit.obj` | 0,90 × 0,95 × 1,90 |
| Table de chevet | `table_chevet.obj` | 0,40 × 0,55 × 0,40 |
| Armoire | `armoire.obj` | 1,00 × 2,00 × 0,55 |
| Chaise | `chaise.obj` | 0,45 × 0,90 × 0,45 |
| Tapis (obstacle bas) | `tapis.obj` | 1,20 × 0,80 × 0,012 |

