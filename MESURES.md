# MESURES

Chaque chiffre avec sa machine, sa méthode et sa date.

## Méthode — temps d'image (S1)
- Programme : `src/piece/piece.cpp`. Il ignore les **120** premières images (chargement, caches), puis mesure les **600** suivantes.
- Deux grandeurs :
  - **PÉRIODE** : d'un début d'image au suivant, attente `WaitFrame` comprise. C'est la cadence que voit l'utilisateur.
  - **TRAVAIL** : de `BeginFrame` à `EndFrame`, sans l'attente. C'est ce que coûte notre code.
- Chronomètre : `NkChrono::Now()` (nanosecondes). Statistiques : moyenne, médiane, 95e centile (p95), max.
- Le rapport s'écrit dans `VR-project/mesures_image.txt`, le dossier de travail du workspace Jenga.
- Pour les comparaisons, une seule instance est exécutée à la fois ; le rapport indique `stereo` et `readback`.
- Le rapport relève aussi l'API, le renderer, le vendeur et la version du GPU réellement sélectionné, la VRAM,
  l'identifiant du processeur, le secteur/batterie, le GUID du profil d'alimentation Windows et la pose fixe.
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
- Les deux résultats du 13/12 sont chacun au-dessus du budget de 13,889 ms à 72 Hz : Debug, médiane 17,3 ms (environ 58 images/s) ; Release, médiane 26,8 ms (environ 37 images/s). Ne pas moyenner les configurations.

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

## Panneau — taille et distance de lecture (S3, 25/12/2026)
- Taille réelle : **1,10 × 0,60 m**, panneau centré à `(0 ; 1,35 ; −0,35) m`.
- Au départ du simulateur, les yeux sont à 1,60 m de haut et à `z = +0,65 m` ; la distance géométrique au centre du panneau est donc **1,03 m**.
- Le programme mesure le rectangle projeté dans l'œil et la taille nominale transmise à `DrawText`. À ce point de vue : police **19,4 px**, soit une hauteur nominale d'environ **3,8 cm** sur le panneau. C'est la taille du texte demandée au renderer, pas la hauteur optique exacte des pixels non transparents des glyphes.
- Cette distance est le point de lecture prévu au départ, pas une distance maximale de lisibilité ; aucun essai utilisateur avec un seuil de lecture n'a été effectué.

## S4 — coût de la stéréo et optimisation readback
`VR_MONO_TEST=1` saute le second rendu d'œil pour le diagnostic mono ; `VR_READBACK=1` réactive l'allocation readback précédemment demandée par chaque cible. Aucun appel applicatif ne lit les pixels sur CPU. Tous les essais doivent utiliser 120 images d'échauffement et 600 images mesurées, sans autre instance en cours.

| Date | Machine | Config | Scène | Stéréo | Readback demandé | PÉRIODE moy / méd / p95 / max (ms) | TRAVAIL moy / méd / p95 / max (ms) |
|---|---|---|---|---|---|---|---|
| 25/12/2026, paire D1 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | oui | oui (avant) | 19,369 / 19,422 / 23,235 / 26,773 | 19,120 / 19,167 / 23,000 / 26,455 |
| 25/12/2026, paire D1 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | oui | non (après) | 19,784 / 19,446 / 27,346 / 50,194 | 19,467 / 19,211 / 26,543 / 49,992 |
| 25/12/2026 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | non (diagnostic) | non | 16,661 / 16,682 / 18,221 / 42,870 | 16,309 / 16,403 / 17,870 / 42,591 |
| 25/12/2026, paire D2 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | oui | oui (avant) | 19,772 / 19,423 / 24,584 / 48,057 | 19,461 / 19,176 / 23,979 / 47,746 |
| 25/12/2026, paire D2 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | oui | non (après) | 30,160 / 30,218 / 31,935 / 49,414 | 29,817 / 29,977 / 31,400 / 49,062 |
| 25/12/2026, paire D3 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | oui | oui (avant) | 19,324 / 19,381 / 23,142 / 26,377 | 19,090 / 19,157 / 22,905 / 26,151 |
| 25/12/2026, paire D3 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Debug | chambre complète | oui | non (après) | 29,455 / 27,201 / 41,379 / 277,186 | 29,078 / 26,933 / 40,179 / 276,742 |
| 25/12/2026, paire R1 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Release | chambre complète | oui | oui (avant) | 19,344 / 19,356 / 23,039 / 26,906 | 19,080 / 19,131 / 22,781 / 26,689 |
| 25/12/2026, paire R1 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Release | chambre complète | oui | non (après) | 71,115 / 62,307 / 113,683 / 376,672 | 70,888 / 62,078 / 113,335 / 376,449 |
| 25/12/2026, paire R2 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Release | chambre complète | oui | oui (avant) | 73,147 / 63,128 / 99,511 / 656,056 | 72,169 / 62,936 / 96,200 / 655,862 |
| 25/12/2026, paire R2 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Release | chambre complète | oui | non (après) | 66,186 / 62,593 / 83,056 / 293,396 | 65,966 / 62,376 / 82,783 / 293,160 |
| 25/12/2026, paire R3 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Release | chambre complète | oui | non (après) | 66,732 / 62,784 / 77,601 / 382,135 | 66,499 / 62,588 / 77,434 / 381,902 |
| 25/12/2026 | SUNSET (GeForce GTX 1050 Ti, OpenGL 4.6) | Release | chambre complète | non (diagnostic) | non | 39,173 / 33,066 / 62,524 / 245,291 | 38,926 / 32,870 / 62,345 / 245,106 |

Le readback est désactivé par défaut par D20 ; le rapport estime le staging RGBA8 à 640×714 par œil à
**3 655 680 octets** (environ 3,49 Mio) lorsque l'option est active ; c'est une estimation de taille, pas une lecture
directe de la mémoire réellement allouée par le pilote. La paire Debug D1 donne une différence de médiane de **+0,024 ms**
après désactivation du readback ; la paire Release répétée R2 donne **−0,535 ms** et R3 reste cohérente avec R2
(médianes Release readback désactivé de 62,593 et 62,784 ms). Ces différences sont négligeables au
regard de la dispersion et ne démontrent pas de gain de temps d'image. Les autres répétitions varient beaucoup (Debug
readback désactivé : médianes 19,446, 30,218 et 27,201 ms ; Release readback activé : 19,356 puis 63,128 ms) : les
mesures ne sont donc pas assez stables pour conclure sur une amélioration de performance. La désactivation reste motivée
par l'absence de lecture CPU et l'allocation théorique évitable.

Le diagnostic mono/stéréo estime le second rendu d'œil, mais ne constitue pas un mode mono XR complet : médiane de
TRAVAIL de 16,403 ms en Debug et 32,870 ms en Release en mono. Les runs stéréo varient fortement ; ne pas interpréter
leur différence avec le mono comme une mesure précise du coût GPU de l'œil droit.

## S4 — THILT : coût de la stéréo, coût du décor, optimisation (27/12/2026, Ludovic, 23P003)
**À conditions égales, l'optimisation D24 retire 61 à 67 % du temps d'image** (THILT, GTX 1050, secteur, Release, 640×714 par
œil, vsync coupée, tête figée, disposition d'origine ; seuls les shaders changent). TRAVAIL médian, en ms, 600 images :

| Série | Deux yeux, avant → après | Un œil, avant → après | Stéréo, avant → après | Décor, avant → après |
|---|---|---|---|---|
| 02/01/2027, n°2 (PC laissé seul) | **33,80 → 13,30 (−61 %)** | 16,09 → 8,14 | 17,70 → 5,16 | 6,76 → 3,90 |
| 02/01/2027, n°1 (autres programmes lancés pendant la série) | 28,43 → 9,27 (−67 %) | 13,00 → 10,06 | 15,43 → non retenu | 6,25 → 0,97 |
| 27/12/2026 (« avant » et « après » pris dans deux séries du même jour) | 27,89 → 9,43 (−66 %) | 13,18 → 5,38 | 14,70 → 4,05 | 6,37 → 1,71 |

- Série n°2 complète : `docs/MESURES_S4_THILT.md`. Chaque valeur est la moyenne des médianes de deux passes en ordre inverse.
- Le **rapport** avant/après est stable ; la **valeur absolue** ne l'est pas : le même ancien shader donne 27,9 puis 33,8 ms selon
  le jour. La cause n'est pas mesurée (fréquences et température de la carte non relevées).
- Le budget de 13,889 ms à 72 Hz est tenu en médiane dans les trois séries, mais **pas pour toutes les images** : le 95e
  centile était de 11,4 ms le 27/12, et monte à 29,4 ms dans la série n°2.
- Série n°1 : un seul œil y mesure plus long que deux, ce qui est impossible ; son coût de stéréo « après » est écarté.
- Ces séries sont faites sans le trajet, de jour et dans la disposition de départ. Le coût en temps d'image du trajet, de la
  nuit et de l'exercice (S5) **n'est pas encore mesuré**.
- La première version de ce tableau (27/12) annonçait 30,2 → 9,4 ms, avec un « avant » pris vsync active : pas à conditions
  égales.
- Fusion du décor : 261 -> 108 envois par œil, mais 26,79 -> 27,74 ms : abandonnée (D21).
- **Carte graphique** : sur batterie, THILT lance l'application sur sa puce Intel HD 630 (~140 ms, image corrompue) ; ces
  chiffres sont écartés. Le rapport identifie maintenant la carte pour éviter de comparer deux GPU différents.

### Vérification sur SUNSET avant la correction de la synchronisation (01/01/2027)
Le protocole reprend la pose fixe de Ludovic (`NK_XR_SIM_POSE=160,-15,0.4,1.6,-1.6`). Quatre lancements par
configuration, alternés Debug/Release. Conditions communes : GeForce GTX 1050 Ti, OpenGL 4.6 / pilote 581.57,
i5-7300HQ, secteur, profil « Utilisation normale » (GUID `381b4222-f694-41f0-9685-ff5bb260df2e`), 640×714 px par œil,
72 Hz simulés, stéréo, readback désactivé, 120 images d'échauffement et 600 mesurées. Ces essais précèdent l'ajout de
`VR_VSYNC` et l'optimisation D24 ; ils ne sont pas directement comparables aux mesures postérieures.

| Config. | Run | PÉRIODE moy / méd / p95 / max (ms) | TRAVAIL moy / méd / p95 / max (ms) |
|---|---:|---|---|
| Debug | D1 | 23,091 / 23,055 / 24,093 / 25,105 | 22,820 / 22,798 / 23,853 / 24,879 |
| Debug | D2 | 22,816 / 22,982 / 24,082 / 28,865 | 22,443 / 22,646 / 23,660 / 24,595 |
| Debug | D3 | 23,615 / 22,979 / 24,649 / 332,128 | 22,943 / 22,562 / 23,878 / 331,934 |
| Debug | D4 | 23,015 / 23,000 / 26,233 / 46,602 | 22,526 / 22,694 / 25,131 / 44,348 |
| Release | R1 | 67,910 / 62,518 / 83,604 / 324,678 | 67,699 / 62,321 / 83,410 / 324,482 |
| Release | R2 | 69,764 / 62,979 / 88,922 / 353,153 | 69,602 / 62,801 / 89,553 / 352,928 |
| Release | R3 | 91,309 / 69,178 / 183,565 / 1 124,536 | 91,017 / 68,993 / 183,158 / 1 123,325 |
| Release | R4 | 137,077 / 77,255 / 513,908 / 1 541,549 | 136,663 / 76,929 / 512,682 / 1 541,348 |

Les médianes Debug sont autour de 23 ms, contre 62,5 à 77,3 ms en Release ; les p95 Release sont très dispersés.
Dans ces essais, GPU, secteur, profil et pose restent constants. Cela exclut un changement de ces facteurs entre ces
runs, sans mesurer les fréquences, la température ou la charge d'arrière-plan. La découverte de Ludovic sur THILT
(sélection de la puce Intel sur batterie) explique une autre source d'écarts possibles ; ici, les quatre runs utilisaient
bien la GTX 1050 Ti sur secteur. Les données indiquent aussi le coût du vsync par image ; les nouveaux essais doivent
garder `VR_VSYNC` constant et distinguer `PÉRIODE` de `TRAVAIL`.

### Protocole à appliquer après D24
Utiliser la pose fixe ci-dessus, `VR_BACKEND=opengl`, `VR_MEASURE_EXIT=1`, stéréo, `VR_READBACK=0`, et garder `VR_VSYNC`
identique sur Debug et Release (par défaut désactivé ; `VR_VSYNC=1` le réactive). Relever le GPU réellement sélectionné,
le secteur, le profil d'alimentation, le décor (`VR_SANS_DECOR`) et l'état du vsync. Faire plusieurs répétitions
alternées ; comparer médianes et p95. `hz_affichage` est le taux du simulateur NKXR (72 Hz), pas celui de l'écran.

## S4 — audio spatial
La source tic-tac est positionnelle et l'orientation de l'écouteur suit la tête. L'API confirme le calcul attendu du côté
relatif à la tête ; le dataset requis au HRTF n'est pas chargé (`useHrtf=false`). La perception effective gauche/droite au
casque n'a pas été instrumentée par un test d'écoute contrôlé : ne pas présenter la vérification logicielle comme une
preuve auditive.
