# Mesures S4 - THILT

Produit par `mesurer.ps1` le 02/01/2027 07:36. Carte : NVIDIA GeForce GTX 1050/PCIe/SSE2 ; secteur : secteur ; Release ; 2 passes ; TRAVAIL en ms.

| Réglage | Médianes des passes | Moyenne des médianes | p95 (pire passe) |
|---|---|---|---|
| avant : shaders du moteur | 33,99 / 33,60 | 33,80 | 36,13 |
| avant, un seul œil (mono) | 16,03 / 16,16 | 16,09 | 21,17 |
| avant, sans le décor | 27,09 / 26,98 | 27,03 | 28,50 |
| après : shaders allégés | 14,43 / 12,16 | 13,30 | 29,38 |
| après, un seul œil (mono) | 10,36 / 5,91 | 8,14 | 20,72 |
| après, sans le décor | 9,63 / 9,17 | 9,40 | 16,04 |

- **Optimisation, à conditions égales** : 33,80 -> 13,30 ms, soit -60,7 %.
- **Coût de la stéréo** (deux yeux moins un œil) : 17,70 ms avant, 5,16 ms après.
- **Coût du décor** (avec moins sans) : 6,76 ms avant, 3,90 ms après.
- Budget : 13,889 ms à 72 Hz.
