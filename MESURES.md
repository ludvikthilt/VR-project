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
| 20/12/2026 | Siméon (23P001) | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | **Debug** | non | chambre avec décor, meubles, interaction, panneau et son intégrés | 640×714 | 72 | 600 | 19,338 / 19,363 / 23,240 / 26,313 | 19,042 / 19,108 / 22,951 / 26,115 |
| 20/12/2026 | Siméon (23P001) | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | **Release** | oui | chambre avec décor, meubles, interaction, panneau et son intégrés | 640×714 | 72 | 600 | 81,434 / 66,679 / 138,843 / 494,290 | 81,186 / 66,462 / 138,585 / 494,086 |

Lecture :
- Sur la même scène le 13/12, la Release « optimisée » est environ 1,7 fois plus lente que le Debug (31,6 ms contre 18,2 ms de PÉRIODE moyenne), avec un maximum de 221 ms contre 28 ms : ce résultat est contraire à l'attendu et doit être confirmé par de nouvelles mesures avant d'en tirer une conclusion.
- Le 13/12, la PÉRIODE moyenne de 29,448 ms correspond à environ 34 images par seconde, au-dessous des 72 Hz annoncés : le budget de 13,889 ms n'est pas tenu dans cette configuration.
- Le maximum de 190 ms est un à-coup isolé. La médiane (29,0 ms) est plus représentative que la moyenne.

- Le 19/12 sur THILT (kit reconstruit par Ludovic, voir `CREDITS.md`), avec le module d'interaction actif, la Release donne une
  PÉRIODE médiane de 17,7 ms (environ 56 images par seconde) : toujours au-dessus du budget de 13,889 ms à 72 Hz.
  Personne ne touchait la souris pendant la mesure : le rayon était dessiné et testé contre les cinq meubles à chaque image,
  mais aucun meuble n'était porté. Le coût de l'interaction seule n'est pas isolé ; il faudrait une mesure sans le module,
  sur la même machine, pour le chiffrer.
- Le 20/12, les mesures Debug et Release ont été prises sur SUNSET avec le même simulateur et les mêmes dimensions d'œil.
  La Release est nettement plus lente que la Debug (médianes de 66,7 ms contre 19,4 ms), résultat inattendu à confirmer.
  Dans les deux configurations, les modules panneau et son sont intégrés ; le journal confirme l'initialisation audio.
  Le panneau a été vérifié visible dans les deux yeux. Les résultats restent au-dessus du budget de 13,889 ms à 72 Hz.

## Temps d'image avec le décor, et ce qui l'a fait baisser (19/12/2026)
Machine THILT (GeForce GTX 1050, OpenGL 4.6), Release, 120 images d'échauffement puis 600 mesurées, tête figée par
`NK_XR_SIM_POSE=160,-15,0.4,1.6,-1.6` (vue vers la porte : lit, chevet, tapis, armoire, couloir) pour comparer les
essais à point de vue égal. TRAVAIL médian, en ms :

| Essai | TRAVAIL médian (ms) | Lecture |
|---|---|---|
| Point de départ : décor, textures, meubles détaillés (D10 à D15) | 38,5 | presque le double des 20,4 ms du matin, avant le décor |
| Une seule cascade d'ombre au lieu de 4 | 37,3 | −1,2 ms |
| *Diagnostic* : sans l'extérieur / sans le parquet / sans le décor intérieur / sans post-traitements | 36,6 / 36,0 / 36,0 / 36,8 | chaque bloc pèse 1 à 2 ms au plus |
| *Diagnostic* : sans ombres | 20,7 | **les ombres coûtent ~16 ms** |
| *Diagnostic* : sans rien de tout cela | 15,8 | le plancher : deux renderers complets, un par œil |
| Ombres PCF au lieu de PCSS ; parquet, plinthes, boiseries et moulures ne projettent plus d'ombre | **27,3** | **−11 ms** |
| Ombre du soleil mise en cache quand rien ne bouge (`shadowStatic`) | 27,0 | pas de gain mesurable : retiré |
| Carte d'ombre 1024 au lieu de 2048, sous-systèmes VFX et animation coupés | 27,3 | pas de gain mesurable ; gardé (inoffensif) |

Lecture :
- Résultat retenu : **27,3 ms** au lieu de 38,5 (−29 %), soit environ 37 images par seconde : toujours au-dessus du budget
  de 13,889 ms à 72 Hz.
- Le plancher de 15,8 ms (scène presque vide) dépasse déjà le budget sur cette machine : chaque œil a son propre renderer
  complet (passe d'ombre, rendu, post-traitements). Descendre sous 13,9 ms demandera de changer cette architecture
  (un seul renderer pour les deux yeux), ou une carte graphique plus puissante.
- Les mesures faites pendant que le PC servait à autre chose sont plus dispersées (p95 jusqu'à 40 ms) : seules les
  médianes sont comparées.

## Écart interpupillaire (S1)
- Valeur de départ : **63,0 mm** (`xrDesc.ipdMeters = 0.063f`).
- Réglage en direct : **±1 mm** par appui sur Page haut / Page bas, borné entre **50 mm et 75 mm**.
- Méthode : les deux yeux sont placés à ±IPD/2 du centre de la tête, le long de l'axe droit de la tête ; la valeur est
  affichée à l'écran.
- Une capture des deux yeux montre deux points de vue distincts : la fenêtre et l'armoire ne sont pas au même endroit dans les deux images (parallaxe).
