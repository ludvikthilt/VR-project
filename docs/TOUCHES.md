# TOUCHES — se déplacer et agir dans la chambre

L'application se lance depuis le dossier `VR-project` du workspace (voir `README.md`) :

    jenga build --config Release
    jenga run

Sans casque, c'est le **simulateur NKXR** : une demi-fenêtre par œil, la souris tient lieu de tête et le clavier de
manettes. Avec un casque, les mêmes actions passent par les manettes (colonne de droite) : l'application déclare des
intentions (saisir, se téléporter…), c'est NKXR qui les relie au matériel.

## Regarder et se déplacer

| Touche (simulateur) | Action | Sur casque |
|---|---|---|
| Souris | Tourner la tête | Bouger la tête |
| Z Q S D (ou W A S D) | Avancer, aller à gauche, reculer, aller à droite | Marcher dans la pièce |
| Espace / C | Monter / descendre la tête | Se lever / s'accroupir |
| Maj gauche | Aller plus vite (avec ZQSD) | — |
| Clic gauche, rayon sur le sol | **Se téléporter** au point visé (refusé hors de la pièce et dans un meuble, D7) | Gâchette droite |

On ne traverse ni les murs, ni les meubles, ni le sol, ni le plafond : on s'arrête à 20 cm et on glisse le long (D22). On
sort de la chambre par la porte. Les pas s'entendent, étouffés sur le tapis.

## Saisir et ranger les meubles et les objets

Le rayon bleu part de la main droite simulée, un peu sous le regard. Ce qu'il vise est **détouré en doré** et nommé
dans l'aide en haut à gauche (« Vise : … »).

| Touche (simulateur) | Action | Sur casque |
|---|---|---|
| Clic droit **maintenu** | Saisir ce qui est visé ; relâcher = poser | Grip droit |
| Flèche haut / flèche bas (en tenant) | Éloigner / rapprocher l'objet tenu | Stick gauche |
| J / L (en tenant) | Tourner l'objet d'un quart de tour | Stick droit |
| R | Remettre meubles et objets à leur place de départ | — |
| F1 / F2 / F3 | Passer à l'aménagement 1, 2 ou 3 (D25) ; s'il y a des changements non gardés, appuyer deux fois | — |
| F5 | Garder la disposition dans l'aménagement affiché | — |
| F9 | Relire l'aménagement affiché, sans les changements | — |

Pour comparer avant et après : F1 puis F5 (avant), F2, réaménager, F5 (après), puis F1 et F2 pour passer de l'un à l'autre.
Le dernier aménagement utilisé revient au lancement (`Resources/room_state*.txt`) ; `R` remet la disposition d'origine sans
rien effacer. En tenant un objet, **baisser le rayon le rapproche, le lever l'éloigne** ; les flèches ajustent (D26).

## Le trajet et la nuit

| Touche | Action |
|---|---|
| F4 | Exercice : les mêmes objets, un trajet plus long et encombré (D29) ; R ramène à la chambre réelle |
| T | Montrer ou cacher le trajet du lit à la porte, sa largeur et les obstacles bas (D27) |
| N | Éteindre : seule la lampe de chevet éclaire ; on la saisit et on la pose où il faut (D28) |
| P | Montrer ou cacher le panneau d'aide, qui masque la fenêtre |

Trait **vert** : 0,80 m ou plus ; **orange** : 0,60 à 0,80 m ; **rouge** : moins. La barre en travers montre le passage le plus
étroit. Un objet bas **cerné de rouge** est sur le trajet : on peut buter dessus. `VR_NUIT=1` lance l'application de nuit,
`VR_EXERCICE=1` dans l'exercice.

**L'exercice** : obtenir un trait vert partout, aucun objet cerné de rouge, puis, de nuit, le plus de trajet éclairé possible.
F4, comme R, remplace la disposition à l'écran sans prévenir : la garder avant avec F5 si on y tient. Pour garder son résultat
sans perdre la chambre réelle : F2, puis F5.

Ce qui se saisit :
- les **meubles** : lit, armoire, table de chevet, chaise, tapis. Un meuble tenu devient **vert** ; il ne sort pas de
  la pièce et ne traverse pas un autre meuble : il glisse le long de l'obstacle, et devient **rouge** quand la place
  demandée est prise (D8). Le tapis peut passer sous le lit ;
- les **petits objets** : lampe de chevet, livre, plaid. Relâchés, ils se posent sur ce qui est sous eux (plateau du
  chevet, lit, chaise, tapis, dessus de l'armoire) ou au sol ; ils suivent le meuble qui les porte quand on le déplace
  ou le tourne (D13).

## Réglages et sortie

| Touche | Action |
|---|---|
| Page haut / Page bas | Écart des yeux ±1 mm (entre 50 et 75 mm), affiché en haut à gauche |
| Échap | Quitter proprement |

## Variables utiles au lancement

| Variable | Effet |
|---|---|
| `VR_BACKEND` | `opengl` (défaut), `vulkan`, `dx12`, `dx11` ou `auto` (D3) |
| `NK_XR_SIM_POSE` | Tête figée : `lacet,tangage,x,y,z` (degrés, mètres), par exemple `160,-15,0.4,1.6,-1.6` pour regarder la porte ; sert aux captures et aux mesures comparables |
| `VR_VSYNC` | `1` réactive la synchronisation de la fenêtre miroir ; désactivée par défaut pour mesurer le rendu sans attente écran |
| `VR_SANS_DECOR` | `1` retire le décor extérieur/intérieur pour un essai diagnostique, mais garde pièce et meubles |

Exemple (PowerShell) :

    $env:NK_XR_SIM_POSE = "160,-15,0.4,1.6,-1.6"
    jenga run
    Remove-Item Env:NK_XR_SIM_POSE
