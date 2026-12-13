# DECISIONS

Format : le problème, deux options, le choix, la raison.

---

## D1 — S1 — Où vivent les cotes de la pièce ?
- **Décidé par** : NOUHOUM NZOUPE Siméon (23P001)
- **Problème** : les cotes étaient écrites deux fois, dans `include/Piece.hpp` et dans `src/main.cpp`. Les deux copies
  divergeaient : la porte était à `kPorteCentreX = 0.00f` dans `Piece.hpp` et à `1.00f` dans `main.cpp`. Une cote corrigée
  d'un côté ne l'était pas de l'autre, alors que le sujet exige ±2 cm.
- **Option A** : garder les constantes dans `main.cpp` et supprimer `Piece.hpp`.
- **Option B** : une seule source, `src/piece/Piece.hpp`, incluse par `main.cpp`.
- **Choix** : A. Les cotes sont dans un bloc `namespace piece` en tête de `main.cpp` ; `Piece.hpp` est supprimé.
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
  contenant tous les modules utiles (NKXR, NKRenderer, NKRHI, NKAudio, NKNetwork, NKCanvas, NKGui), construit le même jour.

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
