# Guide express — jalon S1 (à finir avant dimanche 6 décembre, 23 h 59, heure de Douala)

## Ordre de travail conseillé (le temps compte : c'est demain)
1. **Mesurer la chambre** (30–45 min) et remplir `docs/PIECE.md` + les constantes de `src/piece/Piece.h`.
2. **Construire et lancer** (voir ci-dessous). Vérifier à l'écran que la chambre ressemble à la vraie.
3. **Régler l'écart des yeux** (PgUp / PgDn) et prendre une capture des deux yeux avec le mètre virtuel.
4. **Mesurer le temps d'image** en Release sur *votre* machine (programme : 600 images), noter dans `MESURES.md`.
5. **Commit utile samedi soir** (≥ 10 lignes), poussé depuis une adresse déclarée sur la plateforme.

## Construire
Depuis la racine de votre workspace Jenga (celui des exercices), ajoutez `include("ChambreVR/ChambreVR.jenga")` si
besoin, puis :

    jenga info
    jenga build --target ChambreVR --config Release
    jenga run   --project ChambreVR --config Release

Lancez depuis la racine du dépôt (le rapport `mesures_image.txt` s'y écrit).
Si l'édition de liens échoue sur un symbole NKXR/NKRenderer/NKGLSlang : voir « Si ça ne compile pas ».

## Commandes dans le simulateur
Souris = tête · ZQSD/WASD = déplacement · Espace/C = monter/descendre · Maj = sprint ·
**PgUp / PgDn = écart des yeux ±1 mm** · Échap = quitter proprement.

## Checklist de fin de S1 (ce que le formateur doit voir dans les commits)
- [ ] `docs/PIECE.md` : ≥ 10 cotes, photos, personne servie
- [ ] La chambre vide aux cotes (±2 cm) + le mètre virtuel visible
- [ ] La tête et les deux yeux, IPD réglable
- [ ] `MESURES.md` : temps d'image mesuré **par chaque membre**
- [ ] `EQUIPE.md`, `DECISIONS.md` (1ère décision), `journal/<matricule>.md`, `CREDITS.md` (dont ce code de base)

## CREDITS.md — à déclarer
Le code de `src/main.cpp` est adapté de `Applications/NKXRDemo/src/NKXRDemo/main.cpp` (dépôt
Rihen-Universe/Nkentseu) ; il a été rédigé avec l'aide de Claude (Anthropic). Écrivez-le tel quel dans CREDITS.md :
la règle du projet est de tout déclarer, et la note porte sur ce que vous faites vous-mêmes — comprenez chaque
bloc, car la soutenance demande une modification en direct dans votre module.

## Si ça ne compile pas
Ce code n'a pas pu être compilé ici (pas de moteur dans mon environnement) : il suit la démo NKXRDemo du dépôt.
- Symboles NKGLSlang / NKSPIRVCross non résolus : la démo les ajoute explicitement (piège documenté dans son .jenga).
  Vérifiez que `usenkentseukit()` les tire ; sinon demandez au formateur la ligne exacte.
- `fopen`/`getenv` : acceptés ici pour écrire un fichier texte ; si le projet vous l'interdit, remplacez par NKFileSystem.
- Un nom qui diffère de votre version des kits (le README du kit fixe la version) : comparez avec la démo.
- Copiez la première erreur du compilateur (pas les suivantes) : c'est elle qui compte.
