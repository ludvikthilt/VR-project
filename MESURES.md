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

## Résultats — temps d'image
| Date | Membre | Machine | Config | Système | Œil (px) | Hz | Images | PÉRIODE moy / méd / p95 / max (ms) | TRAVAIL moy / méd / p95 / max (ms) |
|---|---|---|---|---|---|---|---|---|---|
| 07/12/2026 | Siméon (23P001) | SUNSET | **Debug** | NKXR Simulator | 640×714 | 72 | 600 | 16,651 / 16,656 / 17,525 / 18,714 | 15,811 / 15,828 / 16,751 / 17,710 |

Lecture :
- La ligne a été prise en **Debug**. Aucune mesure en Release n'a été faite à ce jour : la seule ligne disponible est celle-ci.
- En Debug, le TRAVAIL moyen (15,8 ms) dépasse le budget de 72 Hz (13,9 ms). On ne peut pas conclure sur le budget
  tant que la mesure Release n'existe pas.
- La PÉRIODE moyenne de 16,651 ms correspond à environ 60 images par seconde, au-dessous des 72 Hz annoncés par le simulateur.

## Écart interpupillaire (S1)
- Valeur de départ : **63,0 mm** (`xrDesc.ipdMeters = 0.063f`).
- Réglage en direct : **±1 mm** par appui sur Page haut / Page bas, borné entre **50 mm et 75 mm**.
- Méthode : les deux yeux sont placés à ±IPD/2 du centre de la tête, le long de l'axe droit de la tête ; la valeur est
  affichée à l'écran.
- La capture des deux yeux, avec le mètre virtuel de 1,00 m (poteau rouge et blanc dans l'angle du fond à gauche), montre
  deux points de vue distincts : le poteau n'est pas au même endroit par rapport aux murs dans les deux images (parallaxe).
