# DECISIONS

Format : le problème, deux options, le choix, la raison.

---

## D1 — S1 — Où vivent les cotes de la pièce ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : les cotes étaient écrites deux fois, dans `include/Piece.hpp` et dans le point d'entrée (aujourd'hui
  `src/piece/piece.cpp`, anciennement `main.cpp`). Les deux copies
  divergeaient : la porte était à `kPorteCentreX = 0.00f` dans `Piece.hpp` et à `1.00f` dans `main.cpp`. Une cote corrigée
  d'un côté ne l'était pas de l'autre, alors que le sujet exige ±2 cm.
- **Option A** : garder les constantes dans le point d'entrée et supprimer `Piece.hpp`.
- **Option B** : une seule source, `src/piece/Piece.hpp`, incluse par `main.cpp`.
- **Choix** : A. Les cotes sont dans un bloc `namespace piece` en tête de `src/piece/piece.cpp` ; `Piece.hpp` est supprimé.
- **Raison** : une seule source de vérité, à comparer avec `docs/PIECE.md`, et un fichier de moins à faire chercher
  par le compilateur (il fallait déclarer le dossier `include` dans le `.jenga`).
- **Valeur retenue pour `kPorteCentreX`** : **−1,10 m**. La porte est collée au mur de gauche (son bord est à −1,50 m) ; le code la calcule par `-(kLargeur - kPorteLargeur) / 2`.

---

## D2 — S1 — Quels kits utiliser ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : le projet ne se liait pas avec les kits fournis (NKRenderer, NKXR, ...). Le build s'arrêtait avec 1 673 erreurs de
  liens du type `undefined reference to std::__1::basic_string...` : ces kits sont compilés avec clang et la bibliothèque
  C++ libc++ (`std::__1::`), alors que notre compilateur (clang de MSYS2, `clang-mingw`) lie avec libstdc++.
- **Option A** : installer la chaîne llvm-mingw, celle qui a compilé les kits fournis.
- **Option B** : construire notre propre kit avec `jenga kit` depuis le dépôt Nkentseu, avec notre compilateur.
- **Choix** : B. Le kit « VR » a été construit le 6 décembre 2026 à 21 h 30 depuis le clone `C:\Users\NNS\Documents\Nkentseu`.
- **Raison** : aucun outil supplémentaire à installer, le même compilateur pour le kit et pour le projet, et un seul kit
  contenant les modules utilisés par l'application (NKXR, NKRenderer, NKRHI et NKAudio), construit le même jour.

---

## D3 — S1 — Quel backend graphique ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : le moteur choisissait DirectX 12 automatiquement. Le shader PBR y échoue : `error X4510: maximum ps_5_1
  sampler register index (16) exceeded` (le shader utilise plus de 16 échantillonneurs). Le renderer de l'œil ne s'initialise
  pas et le programme s'arrête (`Renderer oeil 0 KO`, code 6). Vulkan est indisponible dans nos kits :
  `Vulkan non disponible (NK_RHI_VK_ENABLED non defini)`.
- **Option A** : laisser le choix automatique (DirectX 12).
- **Option B** : choisir le backend par une variable d'environnement `VR_BACKEND`, avec OpenGL par défaut.
- **Choix** : B. Par défaut OpenGL ; repli sur la détection automatique si le backend demandé ne démarre pas.
- **Raison** : Vulkan est absent, DirectX 12 refuse le shader PBR, OpenGL rend la scène. Changer de backend se fait par une
  donnée, ce qui prépare l'exigence « la même application sur deux backends » ; à ce jour, un seul backend fonctionne
  avec nos kits.

---

## D4 — S1 — Pourquoi la salle s'affichait à l'envers ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : sous OpenGL, la salle s'affichait à l'envers. OpenGL stocke une cible hors-écran de bas en haut, et
  la composition des deux yeux à l'écran ne le prenait pas en compte.
- **Option A** : retourner l'image dans la caméra (la matrice de projection).
- **Option B** : retourner les coordonnées de texture (V) au moment de dessiner les deux yeux, seulement si le backend est OpenGL.
- **Choix** : B (`DrawImage` avec un rectangle source `{0, 1, 1, -1}` sous OpenGL).
- **Raison** : la caméra reste la même pour tous les backends, et le correctif ne touche que la composition à l'écran,
  comme le fait le moteur récent avec `NkRender2D::DrawOffscreen`.

---

## D5 — S2 — D'où viennent les cinq meubles ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : il faut au moins cinq objets chargés depuis des fichiers, aux dimensions de la vraie chambre.
- **Option A** : télécharger des modèles 3D existants (licences variables, tailles à recaler, souvent lourds).
- **Option B** : des `.obj` simples, produits par Claude (Anthropic) à notre demande : lit, table de chevet,
  armoire, chaise, tapis, avec un `.mtl` de couleurs par modèle.
- **Choix** : B. La source est déclarée dans `CREDITS.md`.
- **Raison** : pas de licence externe, fichiers légers, et les dimensions peuvent être modifiées puis les modèles
  régénérés avec le programme fourni avec eux ; le tapis de 1,2 cm sert directement d'obstacle bas pour VR-10.
  Les dimensions actuelles des modèles sont des valeurs courantes, pas encore celles des meubles de la chambre.

---

## D6 — S2 — Comment savoir si une mesure est en Debug ou en Release ?
- **Décidé par** : Siméon (23P001)
- **Problème** : `mesures_image.txt` indiquait `config=Debug` même après une exécution en Release. Le programme déduisait la configuration de la macro `NDEBUG`, que Jenga ne définit pas.
- **Option A** : définir une macro par configuration dans le `.jenga` du projet.
- **Option B** : lire la configuration dans le chemin de l'exécutable (`Release-Windows` / `Debug-Windows`) et noter aussi si le compilateur a optimisé (`optimise=oui` ou `non`).
- **Choix** : A.
- **Raison** : C'est la solution la plus simple à mettre en place.

---

## D7 — S3 — Quel mode de déplacement ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : la famille doit pouvoir aller d'un bout à l'autre de la chambre pour vérifier le trajet du lit à la porte,
  sans malaise. Le déplacement continu au stick fait glisser l'image alors que le corps ne bouge pas : c'est la première
  cause de nausée en VR, et nos utilisateurs ne sont pas des joueurs.
- **Option A** : déplacement continu (stick gauche, comme ZQSD dans le simulateur).
- **Option B** : téléportation : on vise un point du sol avec la main droite, un appui sur la gâchette (clic gauche dans
  le simulateur) y amène la tête, sans mouvement intermédiaire.
- **Choix** : B. La destination est refusée hors de la pièce (marge de 25 cm aux murs) et à l'intérieur d'un meuble haut ;
  on peut se poser sur le tapis. Le déplacement continu ZQSD reste celui du simulateur, pour le développement.
- **Raison** : pas de mouvement visuel sans mouvement du corps, donc pas de nausée ; et une destination toujours valide :
  on ne se retrouve jamais dans un mur ni dans le lit. La téléportation déplace le décalage du viewer, jamais le tracking.

---

## D8 — S3 — Comment poser un meuble sans qu'il traverse un mur ou un autre meuble ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : un meuble porté suit la main ; sans contrôle, il passe à travers les murs ou s'enfonce dans le lit, et la
  disposition obtenue n'existe pas dans la vraie chambre.
- **Option A** : un moteur physique (NKPhysics) avec les maillages des meubles.
- **Option B** : des meubles toujours posés au sol, tournés par quarts de tour ; leur emprise au sol est alors un rectangle
  aligné sur les murs, et une place se teste par une simple comparaison de rectangles.
- **Choix** : B. Une place est acceptée si le meuble reste dans la pièce et ne crée pas de **nouveau** chevauchement avec
  un meuble haut. Si la place demandée est prise, le meuble glisse le long de l'obstacle sur un seul axe ; sinon il reste
  à sa dernière place libre et devient rouge. Le tapis (obstacle bas) peut passer sous les meubles.
- **Raison** : dans une chambre, les meubles sont posés au sol et presque toujours parallèles aux murs ; le test est exact au
  millimètre et coûte quelques comparaisons par image. Un moteur physique ajouterait une dépendance et du réglage pour
  un besoin que des rectangles couvrent.

---

## D9 — S3 — Où vit le code de l'interaction ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : tout le code est dans le point d'entrée, et au jalon 3 les deux membres y travaillent en même temps (l'interaction
  d'un côté, le panneau et le son de l'autre) : les fusions risquent d'entrer en conflit.
- **Option A** : ajouter l'interaction dans le point d'entrée.
- **Option B** : un module à part, `src/interaction/Interaction.hpp/.cpp`, sans dépendance au rendu ni à NKXR (que de la
  géométrie) ; `src/piece/piece.cpp` ne fait que lire les actions NKXR, appeler le module et dessiner le résultat.
- **Choix** : B.
- **Raison** : moins de lignes touchées dans le point d'entrée, donc moins de conflits ; et la logique (viser, prendre, poser,
  téléporter) se teste seule, sans fenêtre ni casque. Les cotes restent dans `namespace piece` de `src/piece/piece.cpp` (D1) :
  le module les reçoit en paramètres.

---

## D10 — S3 — Comment rendre la chambre plus réaliste sans fichiers de textures ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : la chambre était faite de boîtes unies, éclairées par un « soleil » qui traversait le plafond ; l'image était
  plate et délavée, avec des halos noirs d'occlusion le long des arêtes. La famille doit reconnaître la chambre.
- **Option A** : des textures photographiques (parquet, peinture) chargées depuis des fichiers.
- **Option B** : de la géométrie et des matériaux PBR : parquet en lames (nuances et joints décalés), plinthes, encadrement
  et battant de porte, couloir, appui de fenêtre, vitre transparente, jardin dehors, plafonnier, interrupteur, prise ;
  le jour entre par la fenêtre seule (le plafond porte ombre), un plafonnier à 2700 K éclaire le centre ; sur les murs,
  un soubassement peint de 80 cm et sa cimaise, une corniche au plafond, des rideaux de lin plissés sur une tringle
  et un tableau encadré au-dessus du lit.
- **Choix** : B, dans un module à part, `src/rendu/` (comme D9). Les cotes de la pièce ne changent pas : le dessus du
  parquet est à y = 0, les détails sont ajoutés à l'intérieur ou derrière les murs mesurés.
- **Raison** : pas d'image à sourcer ni de licence, pas de chargement de texture à fiabiliser, et chaque élément reste aux
  cotes. Réglages du rendu des yeux : bloom à partir de 1,6 à 35 % ; SSAO d'abord réglé à 20 cm et 65 %, puis
  désactivé (D14). Le jardin vu par la fenêtre (pelouse, allée, clôture, haie, arbres, maison d'en face, collines)
  ne porte pas ombre, pour garder la carte d'ombres serrée sur la chambre.
- **Ce qui a résisté** : le fond du couloir recevait une tache de soleil à travers le raccord des plafonds (fuite de la
  carte d'ombres). Corrigé par une toiture d'un seul tenant au-dessus de la chambre et du couloir, et un extérieur réduit
  à ce qu'on voit par la fenêtre (12 × 6 m au lieu de 30 × 12 m), pour garder la carte d'ombres assez fine.
- **Limite connue** : le coût en temps d'image du décor n'est pas encore mesuré.

---

## D11 — S3 — Comment donner aux meubles l'aspect de leur matière ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : les cinq meubles étaient dessinés avec une seule rugosité (0,8) pour toutes leurs parties : le bois, le
  métal des poignées, le tissu et la literie avaient le même aspect de plastique mat, avec des couleurs saturées.
- **Option A** : refaire les modèles `.obj` avec plus de détails et des textures.
- **Option B** : garder les modèles (S2, D5) et donner à chaque partie une **matière** (`rendu::Matiere` : bois ciré,
  métal, tissu, literie, laine) qui règle le drawcall PBR (rugosité, vernis, métal, diffusion), avec des couleurs de
  matériaux réels (noyer, chêne, laiton, couette vert sauge, laine rouge) ; et poser des accessoires qui suivent le meuble
  (plaid au pied du lit, lampe de chevet et livre sur la table de nuit).
- **Choix** : B. Une colonne `matieres` dans `kMeubles`, dans l'ordre des parties ; les accessoires sont dans le repère du
  modèle et reçoivent la matrice du meuble.
- **Raison** : les modèles et leurs dimensions ne bougent pas (les cotes et l'emprise utilisée par l'interaction, D8,
  restent justes) ; les accessoires sont dans l'emprise de leur meuble, donc ils ne changent pas les collisions.
  La lampe de chevet prépare la veilleuse du mode nuit.
- **Ce qui a résisté** : un vernis (clearcoat) puis une rugosité de 0,55 rendaient tout le bois gris pâle (il reflétait
  l'ambiance blanche). Le bois est réglé à 0,75, sans vernis ; vérifié par captures.

---

## D12 — S3 — Refaire les modèles des meubles ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : même avec leurs matières (D11), les meubles restaient des assemblages de 6 à 9 pavés à arêtes vives :
  pas de pieds, pas de portes, une couette en plaque ; ils ne ressemblaient pas aux meubles de la chambre.
- **Option A** : télécharger des modèles détaillés (licences, poids, tailles à recaler — les raisons de D5 tiennent toujours).
- **Option B** : réécrire le programme `generer_meubles.py` (cité par le README mais absent du dépôt) pour produire des
  modèles détaillés, toujours en `.obj` + `.mtl` : chaque pièce est une boîte aux arêtes **chanfreinées** (le biseau
  accroche la lumière), et chaque meuble a sa vraie structure (lit à tête à panneau, couette qui retombe, deux oreillers ;
  armoire à trois portes à panneaux, corniche et socle ; chevet à pieds et deux tiroirs ; chaise à dossier à barreaux et
  coussin ; tapis à bordure et franges).
- **Choix** : B. Les modèles sont en mètres aux dimensions de `docs/PIECE.md`, origine au centre du dessous, façade en +Z ;
  l'ordre des matériaux est celui des parties de `kMeubles` (le tapis passe à trois parties).
- **Raison** : toujours cinq objets chargés depuis des fichiers, sans licence externe ; mêmes dimensions, donc mêmes
  places, même emprise pour l'interaction (D8) ; et on régénère tout avec une commande si une cote de meuble change.
  Coût : 1 200 à 1 700 sommets par meuble au lieu de 24 à 216.

---

## D13 — S3 — La lampe, le livre et le plaid : décor ou objets ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : la lampe de chevet, le livre et le plaid étaient dessinés « avec » leur meuble : on ne pouvait ni les
  viser ni les déplacer. Or une famille qui réaménage la chambre déplace aussi ces objets (la lampe de chevet est celle
  que la personne allume la nuit). Et le meuble visé, éclairci de 15 %, ne se distinguait presque plus.
- **Option A** : les laisser attachés au meuble.
- **Option B** : en faire des **petits objets** saisissables, chargés depuis leurs propres `.obj` (`lampe_chevet`, `livre`,
  `plaid`) : posés au relâcher sur la surface la plus haute sous eux (plateau du chevet, couette, assise, tapis, dessus de
  l'armoire) ou au sol ; sans collision avec les meubles ; et quand on déplace ou tourne le meuble qui les porte, ils le
  suivent. La sélection passe par le **contour** du moteur (`SetSelectionOutline` / `SubmitSelection`), doré.
- **Choix** : B. `Objet` reçoit `y`, `dessus`, `petit` et `support` ; `kMeubles` reçoit `dessus` et `petit`.
- **Raison** : le comportement d'une vraie chambre, sans moteur physique ; un contour se voit sur n'importe quelle
  couleur de meuble, alors qu'une teinte délave la matière. Vérifié par un test hors moteur (la lampe monte sur le
  plateau, suit le chevet déplacé et tourné, se pose au sol, revient avec R).

---

## D14 — S3 — Textures, murs et parquet : ce qui a été gardé
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : meubles et murs lisses et unis (« pas de relief, pas de texture »), objets pâles, murs « morts », et des
  taches sombres granuleuses dues à l'occlusion ambiante écran (SSAO).
- **Option A** : des textures photographiques téléchargées (licences, poids, téléchargement).
- **Option B** : des textures de **détail** calculées par `generer_textures.py` (grain en niveaux de gris, carte de
  normales, carte ORM), un matériau PBR par matière et par œil (`rendu/Materiaux`), la couleur restant la teinte.
- **Choix** : B, ajusté après essai :
  - un premier parquet texturé en un seul maillage a été **abandonné** : le parquet en lames séparées, chacune sa nuance,
    sans texture, était plus beau ;
  - un grain de bois marqué faisait « imprimé » sur tous les meubles : il est devenu très discret (fibres fines) ;
  - les murs ont un **papier peint** crème chaud à rayures ton sur ton (mates et satinées) et un petit motif, au-dessus
    d'un soubassement vert sauge ;
  - l'ambiance blanche (IBL) passe de 0,30 à 0,20 : les objets ne sont plus délavés ;
  - SSAO désactivé (les taches granuleuses).
- **Raison** : pas de licence ni de téléchargement ; ces choix ont été faits image par image avec Ludovic.
- **Ce qui a résisté** : le shader multiplie la rugosité du drawcall par le canal G de l'ORM ; à 0,65 le bois finissait
  vers 0,55 et redevenait gris (comme en D11) : la rugosité du bois est à 0,95 (~0,8 effectif). Le chargeur `.obj` du
  moteur ignore les matériaux du `.mtl`, d'où le passage par `dc.material`.

---

## D15 — S3 — Derrière la porte et par la fenêtre : des aplats ; couleurs et ombres
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : après essai, la chambre restait un peu délavée ; dehors, des zones blanches (le ciel nu au-delà de la
  pelouse) ; derrière la porte, un couloir sans rien ; et le battant ouvert à 90° barrait le couloir.
- **Option A** : modéliser l'appartement et la ville (une première version avait un séjour meublé, une rue et deux rangs
  d'immeubles en 3D). **Rejetée par Ludovic** : on sort du sujet, et une ville juste derrière le jardin n'a pas de sens.
- **Option B** : des **aplats** — des surfaces plates qu'on n'explore pas : sur le mur d'en face du couloir, deux portes
  peintes à plat (2 mm, sans relief ni poignée) ; le couloir fermé à ses deux bouts, éclairé par son plafonnier ; à
  l'horizon, à 40 m, une seule bande plate de silhouettes de toits voilées par la distance. Le jardin et la maison voisine
  restent. Le battant de la chambre est rabattu à fond contre le mur.
- **Choix** : B ; et pour les couleurs et les ombres : étalonnage (contraste 1,12, saturation 1,18) après l'ACES, ciel plus
  bleu, carte d'ombres du soleil limitée à 20 m au lieu de 200 (ombres nettes dans la chambre).
- **Raison** : le sujet est la chambre et le trajet du lit à la porte ; ce qui est au-delà ne doit que fermer la vue, sans
  attirer l'attention ni prétendre représenter l'appartement réel, dont on n'a pas le plan.


---

## D16 — S3 — Regagner du temps d'image après le décor
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : avec le décor, les textures et les meubles détaillés, le temps d'image est passé de 20,4 à 38,5 ms
  (médiane, Release, THILT), loin du budget de 13,9 ms à 72 Hz.
- **Option A** : retirer du décor.
- **Option B** : mesurer d'abord ce qui coûte (en retirant un bloc à la fois), puis ne toucher qu'à cela.
- **Choix** : B. La mesure montre que les ombres coûtent ~16 ms et le décor 1 à 2 ms par bloc. D'où : ombres PCF au lieu
  de PCSS, une seule cascade sur 20 m, et plus d'ombre projetée par ce qui est plat contre le sol ou les murs (lames de
  parquet, plinthes, boiseries, soubassement, corniche). Le cache d'ombre a été essayé et retiré (aucun gain).
- **Raison** : −11 ms sans rien enlever de ce qu'on voit, les ombres utiles (meubles, murs, fenêtre) restent. Le reste de
  l'écart au budget tient à l'architecture (un renderer complet par œil, 15,8 ms à vide) : c'est une décision d'équipe,
  à prendre avec Siméon (S1).

---

## D17 — S3 — Comment rendre les commandes lisibles en VR ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : les commandes doivent rester lisibles dans le simulateur stéréoscopique et être présentes dans les deux yeux.
- **Option A** : dessiner le texte comme un objet 3D de la scène, susceptible d'être masqué par les meubles.
- **Option B** : ancrer un panneau de taille réelle dans la pièce, puis projeter ses coins et son texte séparément pour
  chaque œil avec la matrice vue-projection correspondante.
- **Choix** : B, dans `src/panneau/`. Le panneau est dessiné dans l'overlay après les images des yeux.
- **Raison** : conserver la parallaxe stéréoscopique du panneau sans qu'un meuble puisse masquer les consignes.
- **Corrigé au jalon 5** (Ludovic, 23P003) : le panneau n'était dessiné que s'il tenait en entier dans l'œil. Les deux vues étant
  décalées, il n'apparaissait parfois que d'un côté. Il est maintenant coupé au bord de chaque œil, et la touche P le cache.

---

## D18 — S3 — Comment ajouter un son placé sans fichier audio externe ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : rendre le son de la chambre localisable sans ajouter d'enregistrement externe.
- **Option A** : charger un fichier audio préenregistré.
- **Option B** : synthétiser deux notes courtes avec NKAudio et les alterner pour former un tic-tac placé.
- **Choix** : B, dans `src/son/`. L'écouteur suit la tête et la source suit la table de chevet déplacée.
- **Raison** : aucun fichier externe à fournir ; si l'initialisation audio échoue, l'application continue sans son.

---

## D19 — S4 — Où conserver les sources après le retour enseignant ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : deux arbres (`src/` et `VR-project/VR-project/src/`) contenaient des copies des mêmes modules et pouvaient diverger.
- **Option A** : garder les deux arbres synchronisés.
- **Option B** : ne conserver que `src/` à la racine et faire pointer le projet Jenga vers cet arbre.
- **Choix** : B ; la configuration Jenga compile les fichiers de `src/` et garde les ressources d'exécution dans `VR-project/Resources/`.
- **Raison** : une seule source de vérité et aucune copie de code à maintenir.

## D20 — S4 — Comment mesurer l'allocation de readback inutile ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : les cibles stéréo demandaient un readback CPU bien qu'aucun code n'en lise les pixels.
- **Option A** : conserver ce readback activé par défaut.
- **Option B** : le désactiver dans l'usage normal et permettre de le réactiver pour une mesure comparative.
- **Choix** : B ; `VR_READBACK=1` active le témoin, désactivé par défaut. `VR_MONO_TEST=1` sert séparément à comparer avec le rendu d'un seul œil.
- **Raison** : ne pas allouer un buffer de readback inutilisé en usage normal et isoler son effet du coût stéréo.

---

## D21 — S4 — Fusionner le décor ? Essayé, mesuré, abandonné
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : le décor immobile représentait la plupart des 261 envois par image et par œil.
- **Option A** : fusionner ses boîtes en un maillage par matériau (108 envois au lieu de 261).
- **Option B** : garder un envoi par boîte et chercher ailleurs.
- **Choix** : B. La fusion marchait, image identique, mais le temps d'image passait de 26,8 à 27,9 ms : la carte
  graphique est limitée par les **pixels**, pas par le nombre d'envois. Le code a été retiré.
- **Gardé** : la vsync de la fenêtre miroir est coupée. Le rythme vient de `WaitFrame`, et attendre l'écran arrondissait
  chaque image à 16,7 ou 33,3 ms (`VR_VSYNC=1` la rétablit pour mesurer).

---

## D22 — S4 — Empêcher de traverser les murs
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : au clavier, la tête traversait les murs, le lit et l'armoire ; le trajet du lit à la porte n'avait plus de sens.
- **Option A** : un moteur physique avec un corps.
- **Option B** : trois zones au sol (chambre, embrasure, couloir) réduites de 20 cm, le rayon du corps, et l'emprise des
  meubles déjà connue de l'interaction (D8).
- **Choix** : B. On avance par pas de 5 cm (aucune vitesse ne saute un mur) et on glisse le long de l'obstacle. Le tapis,
  les petits objets et le meuble tenu ne bloquent pas ; la hauteur reste entre 0,30 m et 2,85 m.
- **Raison** : c'est de la géométrie, testée sans casque (`tests/test_interaction.cpp`). C'est le décalage du viewer qui
  absorbe le mur, jamais le tracking.

---

## D23 — S4 — Des sons pour les gestes
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : seul un tic-tac fait de deux notes pures sonnait ; saisir, poser ou heurter ne s'entendait pas.
- **Option A** : des fichiers audio téléchargés (licences à déclarer).
- **Option B** : des sons calculés, résonances amorties et bruit filtré (`src/son/Synthese`), joués à l'endroit du geste.
- **Choix** : B : prise, pose (bois ou douce), frottement, choc, pas, téléportation, et un tic-tac refait.
- **Raison** : le pas s'étouffe sur le tapis : on entend qu'on marche sur l'obstacle bas du sujet.

---

## D24 — S4 — Où passe le temps de la carte graphique ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : ~27 ms par image, le double du budget. En coupant un élément à la fois : 80 % de résolution -8,9 ms, filtre
  des ombres -6,5, lampe du couloir -1,5, bloom -0,9, FXAA -0,8, extérieur 0. Le coût est donc dans chaque pixel.
- **Option A** : baisser la résolution des yeux (image plus floue).
- **Option B** : retirer du shader PBR les calculs dont le résultat est toujours nul ou connu d'avance.
- **Choix** : B, dans la copie du projet (`Resources/NKRenderer/Shaders`, passages marqués `[VR-10, D24]`) :
  1. illumination par voxels sautée : 32 lectures 3D par pixel dans une grille que nous ne remplissons jamais ;
  2. ni ombre ni reflet pour une surface qui tourne le dos à la lampe, ou hors de sa portée ;
  3. le filtre d'ombre complet seulement au bord des ombres : ailleurs, 5 lectures suffisent.
- **Résultat** : à conditions égales, 33,8 -> 13,3 ms (-61 %) dans la série la plus propre, -66 et -67 % dans les deux autres
  (`MESURES.md`). Budget de 13,9 ms tenu en médiane, pas à chaque image. Aucun pixel visiblement différent
  sur deux points de vue comparés (écart moyen 0,0 sur 255).
- **Limite** : recopier les shaders du moteur effacerait ces changements ; et si l'on remplit un jour la grille de voxels,
  il faut retirer la ligne correspondante de `NkVoxelAO.glsli`.

---

## D25 — S5 — Garder un aménagement, ou pouvoir en comparer plusieurs ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : la sauvegarde de Siméon garde une disposition. Or la famille doit comparer la chambre d'avant et celle
  d'après, et F5 écrasait la première. De plus, R ramenait à la disposition rechargée au lieu de celle d'origine.
- **Option A** : un seul fichier, à recopier soi-même.
- **Option B** : trois aménagements (F1, F2, F3) par-dessus la même écriture validée (`Sauvegarde`), le dernier utilisé
  étant repris au lancement.
- **Choix** : B (`src/piece/Amenagements`). Un aménagement vide laisse la disposition à l'écran ; des changements non gardés
  demandent d'appuyer une seconde fois ; un fichier abîmé ne change rien à l'écran.
- **Corrigé au passage** : les places d'origine sont retenues avant le chargement (touche R), et une mesure
  (`VR_MEASURE_EXIT`) part toujours de la disposition d'origine, sinon deux machines ne mesurent pas la même scène.

---

## D26 — S5 — Comment bouge un objet qu'on porte ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : l'objet sautait à chaque image, pivotait d'un coup, ne se rapprochait qu'aux flèches, et un geste vif
  pouvait le faire passer de l'autre côté d'un meuble.
- **Option A** : un moteur physique.
- **Option B** : garder la place exacte pour les collisions et la sauvegarde, et afficher une place qui la rejoint en douceur.
- **Choix** : B. Baisser le rayon rapproche l'objet, le lever l'éloigne ; il avance par pas de 5 cm ; il répond en 90 ms pour
  un meuble, 50 ms pour un petit objet, qui se soulève de 6 cm. La lampe reste solidaire du chevet pendant le mouvement.
- **Raison** : rien ne change dans les règles de pose (D8), et le calcul se teste sans casque.

---

## D27 — S5 — Comment mesurer la largeur libre du trajet lit -> porte ?
- **Décidé par** : TETKA Ludovic Thibaud (23P003) ; module prévu pour Siméon dans `EQUIPE.md`, à valider avec lui
- **Problème** : le sujet demande le trajet tracé au sol et sa largeur libre la plus étroite. Un chemin « le plus court » rase
  les meubles et donne une largeur qui ne veut rien dire.
- **Option A** : le plus court chemin, puis mesurer autour.
- **Option B** : le chemin dont le passage le plus étroit est le plus **large** possible, puis le plus court à largeur égale.
- **Choix** : B (`src/trajet/`), sur une grille de 2 cm, la tolérance du sujet. On part à 30 cm du milieu d'un long côté du lit.
  Largeur = deux fois la distance au mur ou au meuble le plus proche. Calcul : 2 à 4 ms, seulement quand un objet bouge.
- **Affiché** : trait vert, orange ou rouge, barre en travers du passage le plus étroit, obstacles bas cernés de rouge.
- **À savoir** : les seuils (0,80 m large, 0,60 m serré, 0,40 m bouché) et les 25 cm autour du trait sont nos choix, pas des
  normes. Dans la disposition d'origine, le passage le plus étroit est la porte (0,80 m) et le tapis est sur le trajet.

---

## D28 — S5 — La nuit et la veilleuse
- **Décidé par** : TETKA Ludovic Thibaud (23P003) ; module prévu pour Siméon dans `EQUIPE.md`, à valider avec lui
- **Problème** : il faut vérifier le trajet de nuit, à la seule lumière d'une veilleuse qu'on saisit et qu'on pose.
- **Option A** : un objet veilleuse en plus.
- **Option B** : la lampe de chevet, déjà saisissable (D13), devient la seule lumière quand on éteint (touche N).
- **Choix** : B. Elle porte ombre : un meuble mal placé assombrit vraiment le sol. L'affichage donne la part du trajet à moins
  de 2 m de la lampe et sans meuble devant (75 sur 100 dans la disposition d'origine).
- **Limite** : c'est un critère de distance et d'ombre, pas un éclairement en lux.

---

## D29 — S5 — Un trajet qui demande vraiment de réaménager
- **Décidé par** : TETKA Ludovic Thibaud (23P003)
- **Problème** : dans la chambre mesurée, le lit touche le mur de la porte. Le trajet fait 1,31 m, presque droit, et ne demande
  que d'écarter le tapis : on ne voit pas à quoi sert l'outil.
- **Option A** : changer la disposition de départ. Elle ne serait plus la chambre réelle, et les mesures ne se compareraient plus.
- **Option B** : une disposition d'exercice à part (touche F4), avec les mêmes objets, la chambre réelle restant au départ.
- **Choix** : B (`src/piece/Exercice.hpp`). Le lit est au fond, contre l'armoire : on se lève côté mur, on longe le lit, on
  tourne à son pied, on passe la chaise, puis on traverse jusqu'à la porte. Le départ et l'arrivée restent ceux du sujet.

| | Chambre réelle | Exercice | Exercice, une solution |
|---|---|---|---|
| Longueur du trajet | 1,31 m | 3,69 m | non relevée |
| Passage le plus étroit | 0,80 m (porte) | 0,60 m (chaise) | 0,80 m (porte) |
| Obstacles bas | tapis | tapis, plaid, livre | aucun |
| Trajet éclairé la nuit | 75 sur 100 | 31 sur 100 (le lit cache la lampe) | 94 sur 100 |

- **Solution vérifiée par le test** : chevet et lampe contre le mur de la porte, chaise dans l'angle du fond, livre et plaid sur
  le lit, tapis sous le lit. Ces chiffres sont calculés par `tests/test_trajet.cpp`.
- **Corrigé au passage** : le trait ne rase plus un montant quand il a la place ; une lampe posée sur une chaise n'est plus
  comptée comme cachée par son dossier.
- **Limite** : dans l'exercice, le lit collé à l'armoire empêche d'en ouvrir les portes ; l'application ne le signale pas.
