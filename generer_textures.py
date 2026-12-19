#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Génère les textures de détail de la chambre (VR-10) dans VR-project/Resources/Textures.

Usage (depuis la racine du dépôt) :
    python generer_textures.py

Chaque matière a trois images de 512 x 512, qui se répètent sans couture :
  <nom>_albedo.png  : détail en niveaux de gris (moyenne ~0,9). Le shader PBR fait  texture x teinte :
                      la COULEUR reste la teinte du drawcall (kMeubles, Decor.cpp), la texture apporte le grain.
  <nom>_normal.png  : relief (carte de normales, espace tangent, +Y = haut).
  <nom>_orm.png     : R = occlusion, G = facteur de rugosité, B = facteur de métal (multipliés par le drawcall).
Les UV des meubles sont en mètres (generer_meubles.py) : une image couvre 1 m x 1 m.
Aucune image externe : tout est calculé (bruit filtré, sinus), donc pas de licence à déclarer.
"""

import os
import numpy as np
from PIL import Image

N = 512
DOSSIER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "VR-project", "Resources", "Textures")
rng = np.random.default_rng(10)                # graine fixe : les mêmes images à chaque génération
U, V = np.meshgrid(np.arange(N) / N, np.arange(N) / N)   # U en colonnes, V en lignes, dans [0, 1)


def bruit(echelle, anisotropie=(1.0, 1.0)):
    """Bruit périodique (donc raccordable) : bruit blanc filtré dans l'espace de Fourier, normé dans [0, 1]."""
    b = rng.standard_normal((N, N))
    fy = np.fft.fftfreq(N)[:, None] * N / anisotropie[1]
    fx = np.fft.fftfreq(N)[None, :] * N / anisotropie[0]
    f = np.sqrt(fx ** 2 + fy ** 2)
    filtre = np.exp(-(f / echelle) ** 2)
    r = np.real(np.fft.ifft2(np.fft.fft2(b) * filtre))
    return (r - r.min()) / (r.max() - r.min() + 1e-9)


def normales(hauteur, force):
    """Carte de normales depuis une hauteur périodique (différences centrées, avec raccord)."""
    dx = (np.roll(hauteur, -1, 1) - np.roll(hauteur, 1, 1)) * 0.5 * force
    dy = (np.roll(hauteur, -1, 0) - np.roll(hauteur, 1, 0)) * 0.5 * force
    n = np.stack([-dx, dy, np.ones_like(hauteur)], axis=-1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return ((n * 0.5 + 0.5) * 255).astype(np.uint8)


def gris(x):
    x = np.clip(x, 0, 1)
    return (np.stack([x, x, x], axis=-1) * 255).astype(np.uint8)


def orm(ao, rugosite, metal):
    return (np.stack([np.clip(ao, 0, 1), np.clip(rugosite, 0, 1), np.clip(metal, 0, 1)], axis=-1) * 255).astype(np.uint8)


def ecrire(nom, albedo, hauteur, force, rugosite, metal=0.0, ao=None):
    os.makedirs(DOSSIER, exist_ok=True)
    Image.fromarray(gris(albedo)).save(os.path.join(DOSSIER, nom + "_albedo.png"))
    Image.fromarray(normales(hauteur, force)).save(os.path.join(DOSSIER, nom + "_normal.png"))
    if ao is None:
        ao = np.ones((N, N))
    Image.fromarray(orm(ao, rugosite, np.full((N, N), metal))).save(os.path.join(DOSSIER, nom + "_orm.png"))
    print(f"{nom:8s} -> {DOSSIER}")


# ---- Bois : veines le long de U, ondulées par un bruit, pores fins --------------------------------
def bois():
    # Phase des cernes : espacement irrégulier (bruit lent) et légère ondulation le long du fil (U).
    phase = V * 55 + 0.9 * bruit(3, (6.0, 1.0)) + 0.25 * bruit(12, (8.0, 1.0))
    t = phase - np.floor(phase)
    cerne = np.exp(-((t - 0.5) / 0.07) ** 2)                            # bois d'été : fine ligne sombre
    bois_ete = 0.5 + 0.5 * np.cos(2 * np.pi * t)                         # dégradé doux entre deux cernes
    fibres = bruit(160, (12.0, 1.0))                                     # fibres très étirées dans le fil
    taches = bruit(5)                                                    # nuances d'une planche à l'autre
    # Discret : de fines fibres et des cernes à peine marqués. Un grain trop présent fait « imprimé » sur des meubles.
    albedo = 0.95 - 0.025 * cerne - 0.01 * bois_ete + 0.04 * (fibres - 0.5) + 0.03 * (taches - 0.5)
    hauteur = 0.2 * cerne + 0.8 * fibres
    ecrire("bois", albedo, hauteur, 0.6, 0.90 + 0.10 * cerne)


# ---- Tissu (assise, abat-jour) : armure toile, fils de 4 mm ---------------------------------------
def tissu():
    f = 128                                                              # fils par mètre (4 px par fil : pas de moiré)
    chaine = np.abs(np.sin(np.pi * U * f))
    trame = np.abs(np.sin(np.pi * V * f))
    croisement = np.where((np.floor(U * f) + np.floor(V * f)) % 2 == 0, chaine, trame)
    fibres = bruit(120)
    albedo = 0.82 + 0.12 * croisement + 0.06 * (fibres - 0.5)
    ecrire("tissu", albedo, croisement + 0.3 * fibres, 10.0, 0.95 + 0.05 * fibres, ao=0.85 + 0.15 * croisement)


# ---- Coton (literie) : toile fine et plis doux -----------------------------------------------------
def coton():
    plis = bruit(3, (1.0, 0.4))                                          # grands plis du drap
    toile = np.abs(np.sin(np.pi * U * 128)) * np.abs(np.sin(np.pi * V * 128))
    albedo = 0.90 + 0.06 * (plis - 0.5) + 0.04 * toile
    ecrire("coton", albedo, 0.9 * plis + 0.02 * toile, 40.0, np.full((N, N), 1.0), ao=0.88 + 0.12 * plis)


# ---- Laine (tapis, plaid) : mèches bouclées ----------------------------------------------------------
def laine():
    meches = bruit(90)
    boucles = np.abs(np.sin(np.pi * U * 120 + 4 * meches)) * np.abs(np.sin(np.pi * V * 120 + 4 * meches))
    albedo = 0.78 + 0.16 * meches + 0.06 * boucles
    ecrire("laine", albedo, 0.6 * boucles + 0.4 * meches, 8.0, np.full((N, N), 1.0), ao=0.75 + 0.25 * boucles)


# ---- Plâtre peint (murs, plafond) : très léger crépi -------------------------------------------------
def platre():
    grain = bruit(60)
    taches = bruit(6)
    albedo = 0.95 + 0.015 * (taches - 0.5) + 0.02 * (grain - 0.5)
    ecrire("platre", albedo, grain, 0.8, 0.92 + 0.08 * grain)


# ---- Papier peint : rayures verticales ton sur ton, mates et satinées, semis de petits motifs ------------
# Une image couvre un mur entier (le cube du moteur a des UV de 0 à 1 par face) : 40 rayures de 7,5 cm sur 3 m.
def papier():
    k = 40
    t = U * k - np.floor(U * k)
    satine = (t > 0.55).astype(float)                                   # une rayure sur deux, un peu plus large
    filet = np.exp(-((t - 0.55) / 0.02) ** 2) + np.exp(-((t - 0.98) / 0.02) ** 2)  # filets qui bordent la rayure
    lig = V * 26 - np.floor(V * 26)
    motif = np.exp(-(((t - 0.27) / 0.05) ** 2 + ((lig - 0.5) / 0.08) ** 2))         # petite fleurette dans la rayure mate
    fibres = bruit(150)
    albedo = 0.965 - 0.035 * satine - 0.05 * filet - 0.09 * motif + 0.02 * (fibres - 0.5)
    ecrire("papier", albedo, 0.5 * motif + 0.3 * filet + 0.2 * fibres, 0.7, 0.95 - 0.35 * satine)


# ---- Façade d'immeuble : enduit et grille de fenêtres (6 x 8 par face), pour la ville vue de loin -------
def facade():
    cu, cv = U * 6 - np.floor(U * 6), V * 8 - np.floor(V * 8)
    fenetre = ((cu > 0.25) & (cu < 0.75) & (cv > 0.22) & (cv < 0.78)).astype(float)
    cadre = ((cu > 0.21) & (cu < 0.79) & (cv > 0.18) & (cv < 0.82)).astype(float) - fenetre
    allume = (bruit(40) > 0.62).astype(float)                                 # quelques vitres claires (reflet du ciel)
    enduit = bruit(30)
    albedo = (0.92 + 0.05 * (enduit - 0.5)) * (1 - fenetre - cadre) + cadre * 0.97 + fenetre * (0.22 + 0.35 * allume)
    hauteur = 1 - 0.8 * fenetre - 0.3 * cadre
    ecrire("facade", albedo, hauteur, 3.0, 0.95 - 0.8 * fenetre)


# ---- Métal brossé (laiton) -----------------------------------------------------------------------
def metal():
    brossage = bruit(200, (40.0, 1.0))
    albedo = 0.92 + 0.08 * (brossage - 0.5)
    ecrire("metal", albedo, brossage, 2.0, 0.55 + 0.25 * brossage, metal=1.0)


if __name__ == "__main__":
    for fabrique in (bois, tissu, coton, laine, platre, metal, papier, facade):
        fabrique()
