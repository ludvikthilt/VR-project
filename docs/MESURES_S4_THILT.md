# Mesures S4 - THILT

Produit par `mesurer.ps1` le 27/12/2026 13:36. Carte : NVIDIA GeForce GTX 1050/PCIe/SSE2 ; secteur : oui ; Release ; 2 passes ; TRAVAIL en ms.

| Réglage | Médianes des passes | Moyenne des médianes | p95 (pire passe) |
|---|---|---|---|
| avant : shaders du moteur, vsync | 26,66 / 33,69 | 30,17 | 36,45 |
| avant, un seul œil (mono) | 16,23 / 16,19 | 16,21 | 17,13 |
| après : shaders allégés | 8,74 / 10,12 | 9,43 | 11,44 |
| après, un seul œil (mono) | 5,69 / 5,07 | 5,38 | 8,26 |
| après, sans le décor | 7,42 / 8,02 | 7,72 | 9,47 |

- **Optimisation (avant -> après)** : 30,17 -> 9,43 ms, soit -68,7 %.
- **Coût de la stéréo** (deux yeux moins un œil) : 13,96 ms avant, 4,05 ms après.
- **Coût du décor** (avec moins sans) : 1,71 ms.
- Budget : 13,889 ms à 72 Hz.
