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
Valeurs relevées au mètre ruban et reprises dans le code (`namespace piece`, en tête de `src/piece/piece.cpp`).
Tolérance exigée : ±2 cm.

| N° | Cote | Mesure réelle (m) | Valeur dans le code (m) | Constante |
|---|---|---|---|---|
| 1 | Largeur intérieure, mur à mur (X) | 3,00 | 3,00 | `kLargeur` |
| 2 | Longueur intérieure, mur du fond au mur d'entrée (Z) | 3,10 | 3,10 | `kLongueur` |
| 3 | Hauteur sol → plafond (Y) | 3,00 | 3,00 | `kHauteur` |
| 4 | Épaisseur des murs | 0,20 | 0,20 | `kEpaisseurMur` |
| 5 | Largeur de la porte | 0,80 | 0,80 | `kPorteLargeur` |
| 6 | Hauteur de la porte | 2,00 | 2,00 | `kPorteHauteur` |
| 7 | Centre de la porte depuis le centre de la pièce (X, côté gauche) | 1,10 (porte collée au mur de gauche) | 1,10 | `kPorteCentreX` |
| 8 | Largeur de la fenêtre (mur du fond, au milieu) | 1,50 | 1,50 | `kFenetreLargeur` |

La source unique de ces valeurs est le bloc `namespace piece` de `src/piece/piece.cpp` (décision D1).

## Ce que la scène construit
- Volume intérieur exactement aux cotes 1 à 3 ; les murs, le sol et le plafond sont bâtis **autour** de ce volume.
- Le mur d'entrée (+Z) est en trois morceaux autour de l'ouverture de la porte, collée au mur de gauche.
- Le mur du fond (−Z) est en quatre morceaux autour de la fenêtre, centrée (X = 0), avec un cadre et une vitre.
- Départ du joueur : face au mur du fond, à 0,90 m du mur d'entrée, yeux à 1,60 m du sol.

## Le mètre virtuel
- Hauteur : 1,00 m (`kMetreHauteur`), en dix segments de 10 cm, alternativement rouges et blancs.
- Position : au sol, dans l'angle du fond à gauche (−X, −Z), à 0,35 m de chacun des deux murs.
- Il sert de repère de taille dans les captures du simulateur.

## Mobilier (S2)
Cinq modèles `.obj` ont été produits avec l'aide de Claude (voir `CREDITS.md`) et sont chargés depuis `Resources/Models/`. Chaque modèle est mis à l'échelle dans le code aux dimensions du tableau.

| Meuble | Dimensions L × H × P (m) | Origine de la dimension | Place dans la chambre |
|---|---|---|---|
| Lit | 1,50 × 0,95 × 1,90 | largeur donnée par l'équipe ; hauteur et longueur par défaut | extrémité droite, tête contre le mur de la porte |
| Armoire | 2,00 × 2,00 × 0,55 | longueur donnée par l'équipe ; hauteur et profondeur par défaut | adossée au mur de gauche, dans l'angle du fond, façade tournée vers le lit |
| Table de chevet | 0,40 × 0,55 × 0,40 | valeurs par défaut | à gauche du lit, contre le mur de la porte |
| Chaise | 0,45 × 0,90 × 0,45 | valeurs par défaut | contre le mur du fond |
| Tapis (obstacle bas) | 1,20 × 0,80 × 0,012 | valeurs par défaut | entre l'armoire et le lit |

Les positions sont calculées à partir des cotes de la chambre ; elles ne résultent pas d'un relevé meuble par meuble.

Ces places sont celles du lancement et de la touche R. La disposition d'exercice (touche F4, D29) range les mêmes meubles
autrement pour compliquer le trajet : elle est inventée et ne représente pas la chambre de la grand-tante.

Le 19 décembre 2026, les modèles ont été régénérés avec plus de détails (`generer_meubles.py`, décision D12) : mêmes
dimensions, mêmes places. Le tapis a maintenant une bordure et des franges de 4 cm aux deux bouts.

Trois petits objets se saisissent aussi (décision D13). Ils se posent sur la surface la plus haute sous eux :

| Objet | Dimensions L × H × P (m) | Place de départ |
|---|---|---|
| Lampe de chevet | 0,24 × 0,42 × 0,24 | sur la table de chevet |
| Livre | 0,16 × 0,035 × 0,22 | sur la table de chevet |
| Plaid plié | 1,40 × 0,05 × 0,40 | au pied du lit, sur la couette |

Surfaces de pose : couette 0,565 m, plateau du chevet 0,55 m, assise de la chaise 0,475 m, dessus de l'armoire 2,00 m,
tapis 0,012 m.

