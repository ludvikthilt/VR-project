# MESURES

Chaque chiffre avec sa machine, sa méthode et sa date.

## Méthode — temps d'image (S1)
- Programme : `VR-project/src/main.cpp`. Il ignore les **120** premières images (chargement, caches), puis mesure les **600** suivantes.
- Deux grandeurs :
  - **PÉRIODE** : d'un début d'image au suivant, attente `WaitFrame` comprise. C'est la cadence que voit l'utilisateur.
  - **TRAVAIL** : de `BeginFrame` à `EndFrame`, sans l'attente. C'est ce que coûte notre code.
- Chronomètre : `NkChrono::Now()` (nanosecondes). Statistiques : moyenne, médiane, 95e centile (p95), max.
- Le rapport s'écrit dans `mesures_image.txt`, dans le dossier d'où le programme est lancé.
- Budget par image : **13,889 ms à 72 Hz** ; **11,111 ms à 90 Hz**.
- Le champ `optimise=` dit si le compilateur a optimisé le programme (`oui` ou `non`).

## Résultats — temps d'image
| Date | Membre | Machine | Config | Optimisé | Scène | Œil (px) | Hz | Images | PÉRIODE moy / méd / p95 / max (ms) | TRAVAIL moy / méd / p95 / max (ms) |
|---|---|---|---|---|---|---|---|---|---|---|
| 07/12/2026 | Siméon (23P001) | SUNSET | **Debug** | non | chambre vide | 640×714 | 72 | 600 | 16,651 / 16,656 / 17,525 / 18,714 | 15,811 / 15,828 / 16,751 / 17,710 |
| 13/12/2026 | Siméon (23P001) | SUNSET | **Debug** | non | chambre, fenêtre, 5 meubles | 640×714 | 72 | 600 | 18.223 / 17.277 / 23.830  / 28.486 | 17.711 / 16.926 / 23.030 / 27.804 |
| 13/12/2026 | Siméon (23P001) | SUNSET | **Release** | oui | chambre, fenêtre, 5 meubles | 640×714 | 72 | 600 | 31.564 / 26.848 / 53.143 / 221.274 | 31.231 / 26.519 / 52.967 / 220.410 |
| 19/12/2026 | Ludovic (23P003) | THILT (GeForce GTX 1050, OpenGL 4.6) | **Release** | oui | chambre, fenêtre, 5 meubles, interaction active (rayon, actions NKXR) | 640×714 | 72 | 600 | 20,438 / 17,729 / 29,085 / 32,446 | 19,310 / 16,205 / 28,477 / 30,691 |

Lecture :
- Sur la même scène le 13/12, la Release « optimisée » est environ 1,7 fois plus lente que le Debug (31,6 ms contre 18,2 ms de PÉRIODE moyenne), avec un maximum de 221 ms contre 28 ms : ce résultat est contraire à l'attendu et doit être confirmé par de nouvelles mesures avant d'en tirer une conclusion.
- Le 13/12, la PÉRIODE moyenne de 29,448 ms correspond à environ 34 images par seconde, au-dessous des 72 Hz annoncés : le budget de 13,889 ms n'est pas tenu dans cette configuration.
- Le maximum de 190 ms est un à-coup isolé. La médiane (29,0 ms) est plus représentative que la moyenne.

- Le 19/12 sur THILT (kit reconstruit par Ludovic, voir `CREDITS.md`), avec le module d'interaction actif, la Release donne une
  PÉRIODE médiane de 17,7 ms (environ 56 images par seconde) : toujours au-dessus du budget de 13,889 ms à 72 Hz.
  Personne ne touchait la souris pendant la mesure : le rayon était dessiné et testé contre les cinq meubles à chaque image,
  mais aucun meuble n'était porté. Le coût de l'interaction seule n'est pas isolé ; il faudrait une mesure sans le module,
  sur la même machine, pour le chiffrer.

## Écart interpupillaire (S1)
- Valeur de départ : **63,0 mm** (`xrDesc.ipdMeters = 0.063f`).
- Réglage en direct : **±1 mm** par appui sur Page haut / Page bas, borné entre **50 mm et 75 mm**.
- Méthode : les deux yeux sont placés à ±IPD/2 du centre de la tête, le long de l'axe droit de la tête ; la valeur est
  affichée à l'écran.
- Une capture des deux yeux montre deux points de vue distincts : la fenêtre et l'armoire ne sont pas au même endroit dans les deux images (parallaxe).
