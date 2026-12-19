#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Génère les cinq meubles de la chambre (VR-10) en .obj + .mtl, dans VR-project/Resources/Models.

Usage (depuis la racine du dépôt) :
    python generer_meubles.py

Repère de chaque modèle : mètres, origine au centre du DESSOUS, +Y en haut, façade vers +Z
(pour le lit : la tête est en -Z, le pied en +Z ; pour la chaise : le dossier est en -Z).
Les dimensions sont celles du tableau de docs/PIECE.md : main.cpp met quand même chaque modèle à
l'échelle de 'taille', donc changer une dimension ici ne déplace rien dans la chambre.

Chaque pièce est une boîte aux arêtes CHANFREINÉES : un biseau de quelques millimètres accroche la
lumière et enlève l'aspect « pavé » des boîtes à arêtes vives. L'ordre des matériaux (usemtl) est
l'ordre des parties dans kMeubles (couleurs et matières) : ne pas le changer sans main.cpp.
"""

import os

DOSSIER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "VR-project", "Resources", "Models")


def _sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def _dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


class Modele:
    def __init__(self, nom, materiaux):
        self.nom = nom
        self.materiaux = materiaux            # [(nom, (r, g, b))] dans l'ordre des parties
        self.faces = {m: [] for m, _ in materiaux}

    def polygone(self, mat, pts, centre):
        """Ajoute un polygone plan, orienté vers l'extérieur de 'centre' (normale de Newell)."""
        n = [0.0, 0.0, 0.0]
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            n[0] += (a[1] - b[1]) * (a[2] + b[2])
            n[1] += (a[2] - b[2]) * (a[0] + b[0])
            n[2] += (a[0] - b[0]) * (a[1] + b[1])
        lg = (n[0] ** 2 + n[1] ** 2 + n[2] ** 2) ** 0.5
        if lg < 1e-12:
            return
        n = (n[0] / lg, n[1] / lg, n[2] / lg)
        g = tuple(sum(p[k] for p in pts) / len(pts) for k in range(3))
        if _dot(n, _sub(g, centre)) < 0:
            pts = list(reversed(pts))
            n = (-n[0], -n[1], -n[2])
        self.faces[mat].append((pts, n))

    def boite(self, mat, x0, x1, y0, y1, z0, z1, b=0.0):
        """Boîte entre deux coins ; 'b' = largeur du chanfrein des arêtes (0 = arêtes vives)."""
        lo = (min(x0, x1), min(y0, y1), min(z0, z1))
        hi = (max(x0, x1), max(y0, y1), max(z0, z1))
        c = tuple((lo[k] + hi[k]) / 2 for k in range(3))
        h = tuple((hi[k] - lo[k]) / 2 for k in range(3))
        b = min(b, 0.45 * min(h))
        S = (-1, 1)

        def P(sx, sy, sz, axe):
            # Sommet du coin (sx, sy, sz) situé sur la face perpendiculaire à 'axe' : recul de b sur les deux autres axes.
            s = (sx, sy, sz)
            return tuple(c[k] + s[k] * (h[k] if (k == axe or b == 0) else h[k] - b) for k in range(3))

        for axe in range(3):                                    # 6 faces principales
            u, v = [k for k in range(3) if k != axe]
            for s in S:
                pts = []
                for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    sg = [0, 0, 0]; sg[axe] = s; sg[u] = su; sg[v] = sv
                    pts.append(P(*sg, axe))
                self.polygone(mat, pts, c)
        if b == 0:
            return
        for a1, a2 in ((0, 1), (0, 2), (1, 2)):                 # 12 biseaux d'arêtes
            w = 3 - a1 - a2
            for s1 in S:
                for s2 in S:
                    pts = []
                    for sw, axe in ((-1, a1), (-1, a2), (1, a2), (1, a1)):
                        sg = [0, 0, 0]; sg[a1] = s1; sg[a2] = s2; sg[w] = sw
                        pts.append(P(*sg, axe))
                    self.polygone(mat, pts, c)
        for sx in S:                                            # 8 coins
            for sy in S:
                for sz in S:
                    self.polygone(mat, [P(sx, sy, sz, 0), P(sx, sy, sz, 1), P(sx, sy, sz, 2)], c)

    def ecrire(self, dossier):
        os.makedirs(dossier, exist_ok=True)
        with open(os.path.join(dossier, self.nom + ".mtl"), "w", encoding="ascii", newline="\n") as f:
            for m, (r, g, bl) in self.materiaux:
                f.write(f"newmtl {m}\nKd {r:.3f} {g:.3f} {bl:.3f}\nKa 0 0 0\nKs 0.05 0.05 0.05\nNs 40\nd 1\n\n")
        V, T, N, lignes = [], [], [], []
        for m, _ in self.materiaux:
            lignes.append(f"usemtl {m}")
            for pts, n in self.faces[m]:
                N.append(n)
                # UV planaires : projection sur les deux axes les plus perpendiculaires à la normale.
                axe = max(range(3), key=lambda k: abs(n[k]))
                u, v = [k for k in range(3) if k != axe]
                idx = []
                for p in pts:
                    V.append(p); T.append((p[u], p[v]))
                    idx.append(f"{len(V)}/{len(T)}/{len(N)}")
                lignes.append("f " + " ".join(idx))
        with open(os.path.join(dossier, self.nom + ".obj"), "w", encoding="ascii", newline="\n") as f:
            f.write(f"# {self.nom} - genere par generer_meubles.py\nmtllib {self.nom}.mtl\no {self.nom}\n")
            f.writelines(f"v {p[0]:.4f} {p[1]:.4f} {p[2]:.4f}\n" for p in V)
            f.writelines(f"vt {t[0]:.4f} {t[1]:.4f}\n" for t in T)
            f.writelines(f"vn {n[0]:.4f} {n[1]:.4f} {n[2]:.4f}\n" for n in N)
            f.writelines(l + "\n" for l in lignes)
        return len(V)


# ---------------------------------------------------------------------------------------------------
BOIS_FONCE = (0.36, 0.24, 0.15)
BOIS_CLAIR = (0.55, 0.40, 0.26)
LAITON = (0.78, 0.62, 0.36)


def lit():
    """Lit 1,50 x 0,95 x 1,90 m : tête de lit à panneau, pied bas, matelas, couette qui retombe, deux oreillers."""
    m = Modele("lit", [("bois", BOIS_FONCE), ("matelas", (0.90, 0.89, 0.86)),
                       ("couette", (0.62, 0.70, 0.62)), ("oreiller", (0.95, 0.94, 0.90))])
    W, L = 0.75, 0.95
    # Tête de lit (en -Z) : deux montants, un panneau, un chapeau.
    for s in (-1, 1):
        m.boite("bois", s * (W - 0.07), s * W, 0.0, 0.90, -L, -L + 0.07, 0.010)
    m.boite("bois", -W + 0.06, W - 0.06, 0.36, 0.84, -L + 0.012, -L + 0.052, 0.008)
    m.boite("bois", -W, W, 0.84, 0.95, -L - 0.005, -L + 0.08, 0.018)
    # Pied de lit (en +Z) : deux montants bas et une traverse.
    for s in (-1, 1):
        m.boite("bois", s * (W - 0.06), s * W, 0.0, 0.46, L - 0.06, L, 0.010)
    m.boite("bois", -W + 0.05, W - 0.05, 0.20, 0.42, L - 0.05, L - 0.01, 0.008)
    # Longerons et sommier.
    for s in (-1, 1):
        m.boite("bois", s * (W - 0.05), s * (W - 0.01), 0.18, 0.33, -L + 0.07, L - 0.06, 0.008)
    m.boite("bois", -W + 0.05, W - 0.05, 0.26, 0.30, -L + 0.07, L - 0.06, 0.0)
    # Matelas aux angles arrondis (gros chanfrein).
    m.boite("matelas", -0.71, 0.71, 0.30, 0.52, -0.89, 0.89, 0.045)
    # Couette : dessus, retombées sur les côtés et au pied, revers sous les oreillers.
    m.boite("couette", -0.745, 0.745, 0.515, 0.565, -0.30, 0.905, 0.022)
    for s in (-1, 1):
        m.boite("couette", s * 0.715, s * 0.750, 0.34, 0.55, -0.30, 0.905, 0.010)
    m.boite("couette", -0.745, 0.745, 0.34, 0.55, 0.875, 0.910, 0.010)
    m.boite("couette", -0.745, 0.745, 0.555, 0.590, -0.34, -0.14, 0.018)
    # Deux oreillers bombés.
    for s in (-1, 1):
        m.boite("oreiller", s * 0.36 - 0.31, s * 0.36 + 0.31, 0.51, 0.66, -0.88, -0.46, 0.065)
    return m


def armoire():
    """Armoire 2,00 x 2,00 x 0,55 m, trois portes à deux panneaux, corniche et socle en retrait."""
    m = Modele("armoire", [("bois", BOIS_FONCE), ("bois_clair", BOIS_CLAIR), ("poignee", LAITON)])
    W, D0, D1 = 1.0, -0.275, 0.225                 # façade du caisson à z = 0,225
    m.boite("bois", -W + 0.03, W - 0.03, 0.0, 0.09, D0 + 0.02, D1 - 0.04, 0.0)        # socle en retrait
    for s in (-1, 1):
        m.boite("bois", s * (W - 0.025), s * W, 0.06, 1.92, D0, D1, 0.006)            # flancs
    m.boite("bois", -W, W, 0.06, 0.10, D0, D1, 0.004)                                 # fond bas
    m.boite("bois", -W + 0.02, W - 0.02, 0.10, 1.90, D0, D0 + 0.015, 0.0)             # dos
    m.boite("bois", -W - 0.005, W + 0.005, 1.90, 1.95, D0 - 0.005, D1 + 0.03, 0.010)  # corniche, deux étages
    m.boite("bois", -W + 0.01, W - 0.01, 1.95, 2.00, D0, D1 + 0.015, 0.012)
    for x in (-0.333, 0.333):
        m.boite("bois", x - 0.008, x + 0.008, 0.10, 1.90, D1 - 0.03, D1, 0.0)         # montants entre portes
    # Trois portes de 0,64 m, chacune avec deux panneaux en relief.
    portes = [(-0.975, -0.341), (-0.325, 0.325), (0.341, 0.975)]
    for xa, xb in portes:
        m.boite("bois_clair", xa, xb, 0.10, 1.895, D1, D1 + 0.020, 0.006)
        for ya, yb in ((0.20, 0.92), (1.02, 1.80)):
            m.boite("bois_clair", xa + 0.07, xb - 0.07, ya, yb, D1 + 0.020, D1 + 0.030, 0.010)
    # Poignées verticales en laiton : la paire du milieu et la porte de droite.
    for x in (-0.37, -0.296, 0.37):
        m.boite("poignee", x - 0.009, x + 0.009, 0.95, 1.17, D1 + 0.030, D1 + 0.050, 0.004)
    return m


def table_chevet():
    """Table de chevet 0,40 x 0,55 x 0,40 m : pieds, caisson, plateau débordant, deux tiroirs à boutons."""
    m = Modele("table_chevet", [("bois", BOIS_FONCE), ("bois_clair", BOIS_CLAIR), ("poignee", LAITON)])
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.boite("bois", sx * 0.150, sx * 0.185, 0.0, 0.20, sz * 0.150, sz * 0.185, 0.004)
    for s in (-1, 1):
        m.boite("bois", s * 0.170, s * 0.190, 0.18, 0.52, -0.19, 0.16, 0.004)          # flancs
    m.boite("bois", -0.19, 0.19, 0.18, 0.20, -0.19, 0.16, 0.003)                       # fond
    m.boite("bois", -0.17, 0.17, 0.20, 0.52, -0.19, -0.175, 0.0)                       # dos
    m.boite("bois", -0.20, 0.20, 0.52, 0.55, -0.20, 0.20, 0.012)                       # plateau
    for ya, yb in ((0.205, 0.355), (0.365, 0.515)):
        m.boite("bois_clair", -0.165, 0.165, ya, yb, 0.16, 0.18, 0.006)
        yc = (ya + yb) / 2
        m.boite("poignee", -0.016, 0.016, yc - 0.016, yc + 0.016, 0.18, 0.20, 0.007)
    return m


def chaise():
    """Chaise 0,45 x 0,90 x 0,45 m : pieds, ceinture, dossier à trois barreaux, coussin."""
    m = Modele("chaise", [("bois", BOIS_FONCE), ("tissu", (0.50, 0.35, 0.29))])
    a = 0.225
    for sx in (-1, 1):
        m.boite("bois", sx * (a - 0.035), sx * a, 0.0, 0.43, a - 0.035, a, 0.005)         # pieds avant
        m.boite("bois", sx * (a - 0.035), sx * a, 0.0, 0.90, -a, -a + 0.035, 0.006)      # pieds arrière / montants
        m.boite("bois", sx * (a - 0.03), sx * (a - 0.01), 0.33, 0.40, -a + 0.035, a - 0.035, 0.003)
    for z in (a - 0.03, -a + 0.01):
        m.boite("bois", -a + 0.035, a - 0.035, 0.33, 0.40, z, z + 0.02, 0.003)            # ceinture avant / arrière
    m.boite("bois", -a, a, 0.40, 0.425, -a, a, 0.008)                                    # assise
    m.boite("bois", -a + 0.03, a - 0.03, 0.78, 0.88, -a + 0.002, -a + 0.032, 0.012)      # traverse haute du dossier
    m.boite("bois", -a + 0.03, a - 0.03, 0.54, 0.57, -a + 0.006, -a + 0.028, 0.006)      # traverse basse
    for x in (-0.08, 0.0, 0.08):
        m.boite("bois", x - 0.016, x + 0.016, 0.57, 0.78, -a + 0.010, -a + 0.024, 0.004)  # barreaux
    m.boite("tissu", -a + 0.02, a - 0.02, 0.425, 0.475, -a + 0.04, a - 0.015, 0.022)     # coussin
    return m


def tapis():
    """Tapis 1,20 x 0,012 x 0,80 m (obstacle bas) : champ, bordure, franges aux deux bouts."""
    m = Modele("tapis", [("tapis", (0.52, 0.17, 0.14)), ("bordure", (0.80, 0.68, 0.48)),
                         ("franges", (0.90, 0.86, 0.76))])
    X, Z, h = 0.56, 0.40, 0.012
    m.boite("tapis", -X + 0.07, X - 0.07, 0.0, h, -Z + 0.07, Z - 0.07, 0.003)
    m.boite("bordure", -X, X, 0.0, h - 0.001, -Z, -Z + 0.07, 0.002)
    m.boite("bordure", -X, X, 0.0, h - 0.001, Z - 0.07, Z, 0.002)
    for s in (-1, 1):
        m.boite("bordure", s * (X - 0.07), s * X, 0.0, h - 0.001, -Z + 0.07, Z - 0.07, 0.002)
        n = 26
        for i in range(n):                                                               # franges de 4 cm
            z = -Z + 0.02 + i * (2 * Z - 0.04) / (n - 1)
            m.boite("franges", s * X, s * (X + 0.04), 0.0, 0.004, z - 0.004, z + 0.004, 0.0)
    return m


# ---- Petits objets : on les saisit et on les pose sur un meuble ou au sol -----------------------------
def lampe_chevet():
    """Lampe de chevet 0,24 x 0,42 x 0,24 m : socle et tige en laiton, abat-jour en tissu."""
    m = Modele("lampe_chevet", [("metal", LAITON), ("abat_jour", (0.95, 0.91, 0.82))])
    m.boite("metal", -0.065, 0.065, 0.0, 0.025, -0.065, 0.065, 0.010)     # socle
    m.boite("metal", -0.045, 0.045, 0.025, 0.045, -0.045, 0.045, 0.008)
    m.boite("metal", -0.008, 0.008, 0.045, 0.27, -0.008, 0.008, 0.003)    # tige
    m.boite("abat_jour", -0.12, 0.12, 0.25, 0.42, -0.12, 0.12, 0.045)      # abat-jour aux angles arrondis
    return m


def livre():
    """Livre relié 0,16 x 0,035 x 0,22 m : couverture, dos, tranche de pages."""
    m = Modele("livre", [("couverture", (0.25, 0.33, 0.45)), ("pages", (0.93, 0.90, 0.80))])
    m.boite("couverture", -0.08, 0.08, 0.0, 0.004, -0.11, 0.11, 0.002)
    m.boite("couverture", -0.08, 0.08, 0.031, 0.035, -0.11, 0.11, 0.002)
    m.boite("couverture", -0.08, -0.072, 0.0, 0.035, -0.11, 0.11, 0.004)  # dos
    m.boite("pages", -0.074, 0.076, 0.004, 0.031, -0.106, 0.106, 0.002)
    return m


def plaid():
    """Plaid de laine plié en trois, 1,40 x 0,05 x 0,40 m, avec les plis arrondis."""
    m = Modele("plaid", [("laine", (0.62, 0.33, 0.24)), ("ourlet", (0.85, 0.76, 0.60))])
    for k in range(3):
        m.boite("laine", -0.70, 0.70, k * 0.016, k * 0.016 + 0.018, -0.20 + k * 0.004, 0.20 - k * 0.004, 0.009)
    for s in (-1, 1):
        m.boite("ourlet", s * 0.70 - 0.012, s * 0.70 + 0.012, 0.0, 0.05, -0.20, 0.20, 0.006)
    return m


if __name__ == "__main__":
    for fabrique in (lit, armoire, table_chevet, chaise, tapis, lampe_chevet, livre, plaid):
        modele = fabrique()
        print(f"{modele.nom:13s} {modele.ecrire(DOSSIER):5d} sommets -> {DOSSIER}")
