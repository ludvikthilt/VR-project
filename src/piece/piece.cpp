#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkChrono.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Overlay/NkOverlayRenderer.h"

#include "NKXR/NKXR.h"

#include "interaction/Interaction.hpp"
#include "rendu/Decor.hpp"
#include "panneau/Panneau.hpp"
#include "piece/Exercice.hpp"
#include "son/Son.hpp"
#include "piece/Amenagements.hpp"
#include "son/Effets.hpp"
#include "trajet/Trajet.hpp"

#include <cstdio>   // snprintf / fopen : écrire le rapport de mesure
#include <cmath>    // atan2f
#include <cstdlib>  // getenv
#include <cstring>  // strcmp

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Le rapport note la carte réellement utilisée : sur batterie, THILT lance l'application sur sa puce intégrée (Intel HD 630), où
// l'image est lente et corrompue, bien que l'exécutable exporte NvOptimusEnablement (NkGpuPolicy.cpp). Mesurer sur secteur.
extern "C" __declspec(dllimport) const unsigned char *__stdcall glGetString(unsigned int);
extern "C" __declspec(dllimport) char *__stdcall GetCommandLineA(void); // ligne de commande = chemin de l'exe, donc la configuration
#endif

#ifdef DrawText
#undef DrawText // Win32 définit DrawText en macro (collision avec l'overlay)
#endif

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

// Cotes de la chambre, en metres (repere NKXR : +Y haut, l'avant regarde -Z, origine = centre du sol).
namespace piece {
	constexpr float kLargeur       = 3.00f;  // X : mur a mur
	constexpr float kLongueur      = 3.10f;  // Z : du mur du fond au mur d'entree
	constexpr float kHauteur       = 3.00f;  // Y : sol a plafond
	constexpr float kEpaisseurMur  = 0.20f;
	constexpr float kPorteLargeur  = 0.80f;
	constexpr float kPorteCentreX  = -(kLargeur - kPorteLargeur) / 2.f; // porte COLLEE au mur de gauche : son bord touche l'angle (soit -1,10 m)
	constexpr float kPorteHauteur  = 2.00f;
	// Fenetre au MILIEU du mur du fond (X = 0), en face du depart.
	// Largeur : 1,50 m (donnee de l'equipe). Hauteur et allege : VALEURS NON MESUREES, a remplacer par le releve.
	constexpr float kFenetreLargeur = 1.50f;
	constexpr float kFenetreHauteur = 1.20f;
	constexpr float kFenetreAllege  = 0.90f; // hauteur du bas de la fenetre au-dessus du sol
}

// Meubles : fichiers .obj de Resources/Models. Positions = centre du DESSOUS du meuble, repere de la piece (m).
// Vu depuis le depart (on regarde le mur du fond, -Z) : gauche = -X, droite = +X.
// 'taille' = dimensions reelles du meuble (X largeur, Y hauteur, Z profondeur) ; le modele est mis a l'echelle dessus.
// 'couleurs' = une couleur par materiau du .obj, dans l'ordre des "usemtl" du fichier ; 'matieres' en regle l'aspect.
struct Meuble {
	const char *fichier;
	float x, z;
	float rotationY;      // degres autour de Y ; 0 = face avant vers +Z
	float taille[3];
	int nbParties;
	NkVec3f couleurs[4];
	rendu::Matiere matieres[4]; // une matiere par partie, dans le meme ordre que les couleurs (D11)
	float dessus = 0.f;         // hauteur ou l'on pose un petit objet (plateau, couette, assise) ; 0 = rien ne s'y pose
	bool petit = false;         // petit objet : pose SUR un meuble (et deplace avec lui) ou au sol (D13)
};

static const Meuble kMeubles[] = {
	// armoire : 2,00 m de long, adossee au mur de GAUCHE, collee dans l'angle du fond, facade tournee vers le lit (+X, rotation 90)
	{ "Resources/Models/armoire.obj", -piece::kLargeur / 2 + 0.275f, -piece::kLongueur / 2 + 1.00f, 90.f,
	  { 2.00f, 2.00f, 0.55f }, 3,
	  { NkVec3f{ 0.30f, 0.18f, 0.10f }, NkVec3f{ 0.48f, 0.31f, 0.18f }, NkVec3f{ 0.78f, 0.62f, 0.36f } }, // noyer, chene, laiton
	  { rendu::Matiere::Bois, rendu::Matiere::Bois, rendu::Matiere::Metal }, 2.00f },
	// lit : 1,50 m de large, extremite droite (contre le mur de droite), tete collee au mur de la porte (bois, matelas, drap, oreiller)
	{ "Resources/Models/lit.obj", piece::kLargeur / 2 - 0.75f, piece::kLongueur / 2 - 0.95f, 180.f,
	  { 1.50f, 0.95f, 1.90f }, 4,
	  { NkVec3f{ 0.30f, 0.18f, 0.10f }, NkVec3f{ 0.90f, 0.89f, 0.86f }, NkVec3f{ 0.62f, 0.70f, 0.62f }, NkVec3f{ 0.95f, 0.94f, 0.90f } }, // noyer, matelas, couette vert sauge, oreiller
	  { rendu::Matiere::Bois, rendu::Matiere::Literie, rendu::Matiere::Literie, rendu::Matiere::Literie }, 0.565f },
	// table de chevet : a gauche du lit, contre le mur de la porte (bois, bois clair, poignee)
	{ "Resources/Models/table_chevet.obj", piece::kLargeur / 2 - 1.50f - 0.22f, piece::kLongueur / 2 - 0.20f, 180.f,
	  { 0.40f, 0.55f, 0.40f }, 3,
	  { NkVec3f{ 0.30f, 0.18f, 0.10f }, NkVec3f{ 0.48f, 0.31f, 0.18f }, NkVec3f{ 0.78f, 0.62f, 0.36f } },
	  { rendu::Matiere::Bois, rendu::Matiere::Bois, rendu::Matiere::Metal }, 0.55f },
	// chaise : contre le mur du fond (bois, tissu)
	{ "Resources/Models/chaise.obj", 0.90f, -piece::kLongueur / 2 + 0.30f, 0.f,
	  { 0.45f, 0.90f, 0.45f }, 2,
	  { NkVec3f{ 0.42f, 0.27f, 0.15f }, NkVec3f{ 0.50f, 0.35f, 0.29f } }, // hetre fonce, assise en tissu
	  { rendu::Matiere::Bois, rendu::Matiere::Tissu }, 0.475f },
	// tapis : entre l'armoire et le lit, pose dans le sens de la longueur du mur (rotation 90), obstacle bas sur le trajet
	{ "Resources/Models/tapis.obj", -0.50f, 0.50f, 90.f,
	  { 1.20f, 0.012f, 0.80f }, 3,
	  { NkVec3f{ 0.52f, 0.17f, 0.14f }, NkVec3f{ 0.80f, 0.68f, 0.48f }, NkVec3f{ 0.90f, 0.86f, 0.76f } }, // laine rouge, bordure, franges
	  { rendu::Matiere::Laine, rendu::Matiere::Laine, rendu::Matiere::Tissu }, 0.012f },
	// Petits objets (D13) : ils se saisissent comme les meubles et se posent sur la surface la plus haute sous eux.
	// lampe de chevet et livre : sur la table de chevet ; plaid : plie au pied du lit (le pied est cote fenetre).
	{ "Resources/Models/lampe_chevet.obj", -0.15f, piece::kLongueur / 2 - 0.15f, 0.f,
	  { 0.24f, 0.42f, 0.24f }, 2,
	  { NkVec3f{ 0.78f, 0.62f, 0.36f }, NkVec3f{ 0.95f, 0.91f, 0.82f } }, // laiton, abat-jour
	  { rendu::Matiere::Metal, rendu::Matiere::Tissu }, 0.f, true },
	{ "Resources/Models/livre.obj", -0.31f, piece::kLongueur / 2 - 0.26f, 0.f,
	  { 0.16f, 0.035f, 0.22f }, 2,
	  { NkVec3f{ 0.25f, 0.33f, 0.45f }, NkVec3f{ 0.93f, 0.90f, 0.80f } }, // couverture bleue, pages
	  { rendu::Matiere::Tissu, rendu::Matiere::Platre }, 0.f, true },
	{ "Resources/Models/plaid.obj", piece::kLargeur / 2 - 0.75f, -0.10f, 0.f,
	  { 1.40f, 0.05f, 0.40f }, 2,
	  { NkVec3f{ 0.62f, 0.33f, 0.24f }, NkVec3f{ 0.85f, 0.76f, 0.60f } }, // laine terracotta, ourlet
	  { rendu::Matiere::Laine, rendu::Matiere::Tissu }, 0.f, true },
};
static const int kNbMeubles = int(sizeof(kMeubles) / sizeof(kMeubles[0]));
static_assert(exercice::kNombre == int(sizeof(kMeubles) / sizeof(kMeubles[0])), "Exercice.hpp : une place par objet, dans l'ordre de kMeubles");

static void ConfigureAppData(NkAppData &d) { d.appName = "ChambreVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// ---- Une boîte alignée sur les axes : centre + dimensions (mètres) ---------
	// Le cube unitaire du MeshSystem a une demi-étendue de 0,5 : une échelle S
	// donne un côté de S mètres EXACTEMENT. C'est ce qui rend les cotes justes.
	void Boite(NkRender3D *r3d, NkMeshSystem *meshes, NkVec3f c, NkVec3f s, NkVec3f tint, bool ombre = true, float alpha = 1.f,
			   rendu::Matiere matiere = rendu::Matiere::Platre) {
		NkDrawCall3D dc;
		dc.mesh = meshes->GetCube();
		dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale(s);
		const NkVec3f h{ s.x * 0.5f, s.y * 0.5f, s.z * 0.5f };
		dc.aabb = { { c.x - h.x, c.y - h.y, c.z - h.z }, { c.x + h.x, c.y + h.y, c.z + h.z } };
		dc.castShadow = ombre;
		dc.tint = tint;
		dc.alpha = alpha;
		if (alpha >= 1.f) rendu::PoserTexture(dc, matiere); // plafond en plâtre, murs en papier peint
		dc.metallic = 0.f;
		dc.roughness = alpha < 1.f ? 0.05f : 0.9f; // une vitre est lisse
		r3d->Submit(dc);
	}

	// ---- Le rayon de visée : une baguette fine le long de l'axe -Z de la main ----
	void Baguette(NkRender3D *r3d, NkMeshSystem *meshes, const nkxr::NkXrPose &main, const NkVec3f &decalage,
				  float longueur, NkVec3f tint, bool nuit) {
		const NkVec3f o = main.position + decalage;
		const NkVec3f fin = o + nkxr::NkXrForward(main.orientation) * longueur;
		NkDrawCall3D dc;
		dc.mesh = meshes->GetCube();
		dc.transform = NkMat4f::Translate((o + fin) * 0.5f) * main.orientation.ToMat4() * NkMat4f::Scale(NkVec3f(0.006f, 0.006f, longueur));
		dc.aabb = { { math::NkMin(o.x, fin.x), math::NkMin(o.y, fin.y), math::NkMin(o.z, fin.z) },
					{ math::NkMax(o.x, fin.x), math::NkMax(o.y, fin.y), math::NkMax(o.z, fin.z) } };
		dc.castShadow = false;
		dc.tint = tint;
		dc.metallic = 0.f;
		dc.roughness = 1.f;
		if (nuit) rendu::PoserLueur(dc, rendu::Lueur::Bleu); // sinon on ne voit plus ce qu'on vise
		r3d->Submit(dc);
	}

	// ---- Le trajet lit -> porte au sol (D27) : un trait par segment, sa couleur dit la largeur libre ------------
	void BarreAuSol(NkRender3D *r3d, NkMeshSystem *meshes, float xa, float za, float xb, float zb, float epaisseur, float y, rendu::Lueur l) {
		const float dx = xb - xa, dz = zb - za, longueur = math::NkSqrt(dx * dx + dz * dz);
		if (longueur < 1e-4f) return;
		NkDrawCall3D dc;
		dc.mesh = meshes->GetCube();
		// Colonnes de la matrice : le cube s'allonge selon (dx, dz), sans passer par un angle.
		const float c = dz / longueur, q = dx / longueur;
		dc.transform = NkMat4f::Translate(NkVec3f((xa + xb) * 0.5f, y, (za + zb) * 0.5f)) * NkMat4f::RotationY(NkAngle::FromRad(atan2f(q, c))) *
					   NkMat4f::Scale(NkVec3f(epaisseur, 0.004f, longueur));
		dc.aabb = { { math::NkMin(xa, xb) - epaisseur, 0.f, math::NkMin(za, zb) - epaisseur }, { math::NkMax(xa, xb) + epaisseur, y + 0.01f, math::NkMax(za, zb) + epaisseur } };
		dc.castShadow = false;
		dc.tint = { 0.02f, 0.02f, 0.02f }; // la couleur vient de la lueur, pas de la lumière de la pièce
		dc.metallic = 0.f;
		dc.roughness = 1.f;
		rendu::PoserLueur(dc, l);
		r3d->Submit(dc);
	}
	rendu::Lueur CouleurLargeur(float largeur) {
		return largeur >= trajet::kConfortable - trajet::kPas ? rendu::Lueur::Vert : (largeur >= trajet::kSerre ? rendu::Lueur::Orange : rendu::Lueur::Rouge);
	}
	void DessinerTrajet(NkRender3D *r3d, NkMeshSystem *meshes, const trajet::Trajet &t, const interaction::Objet *objets, int n) {
		constexpr float y = 0.020f; // juste au-dessus du tapis (12 mm)
		const auto &p = t.Points();
		// Le trait passe SUR les objets posés au sol (plaid, livre) : dessous, il disparaîtrait là où l'on risque de buter.
		auto Dessus = [&](float x, float z) {
			float h = y;
			for (int i = 0; i < n; ++i) {
				if (!t.Obstacle(i)) continue;
				float hx, hz;
				interaction::DemiEmprise(objets[i], objets[i].quarts, hx, hz);
				if (fabsf(x - objets[i].x) < hx + 0.06f && fabsf(z - objets[i].z) < hz + 0.06f) h = math::NkMax(h, objets[i].y + objets[i].hauteur + 0.01f);
			}
			return h;
		};
		for (size_t i = 0; i + 1 < p.size(); ++i)
			BarreAuSol(r3d, meshes, p[i].x, p[i].z, p[i + 1].x, p[i + 1].z, 0.05f, math::NkMax(Dessus(p[i].x, p[i].z), Dessus(p[i + 1].x, p[i + 1].z)), CouleurLargeur(math::NkMin(p[i].largeur, p[i + 1].largeur)));
		if (!p.empty()) { // le passage le plus étroit : une barre en travers, longue de la largeur libre
			size_t k = 0;
			float d2 = 1e30f;
			for (size_t i = 0; i + 1 < p.size(); ++i) {
				const float ex = p[i].x - t.Etroit().x, ez = p[i].z - t.Etroit().z;
				if (ex * ex + ez * ez < d2) { d2 = ex * ex + ez * ez; k = i; }
			}
			float ux = p[k + 1].x - p[k].x, uz = p[k + 1].z - p[k].z;
			const float l = math::NkMax(math::NkSqrt(ux * ux + uz * uz), 1e-4f), m = 0.5f * t.Largeur();
			ux /= l; uz /= l;
			BarreAuSol(r3d, meshes, t.Etroit().x - uz * m, t.Etroit().z + ux * m, t.Etroit().x + uz * m, t.Etroit().z - ux * m, 0.03f, Dessus(t.Etroit().x, t.Etroit().z) + 0.002f, CouleurLargeur(t.Largeur()));
		}
		for (int i = 0; i < n; ++i) { // obstacles bas sur le trajet : cernés de rouge
			if (!t.Obstacle(i)) continue;
			float hx, hz;
			interaction::DemiEmprise(objets[i], objets[i].quarts, hx, hz);
			hx += 0.02f; hz += 0.02f;
			const float x = objets[i].x, z = objets[i].z;
			BarreAuSol(r3d, meshes, x - hx, z - hz, x + hx, z - hz, 0.025f, y, rendu::Lueur::Rouge);
			BarreAuSol(r3d, meshes, x - hx, z + hz, x + hx, z + hz, 0.025f, y, rendu::Lueur::Rouge);
			BarreAuSol(r3d, meshes, x - hx, z - hz, x - hx, z + hz, 0.025f, y, rendu::Lueur::Rouge);
			BarreAuSol(r3d, meshes, x + hx, z - hz, x + hx, z + hz, 0.025f, y, rendu::Lueur::Rouge);
		}
	}

	// Nom court d'un meuble, tiré de son fichier : "Resources/Models/lit.obj" -> "lit".
	void NomMeuble(const char *fichier, char *nom, int taille) {
		const char *debut = strrchr(fichier, '/');
		debut = debut ? debut + 1 : fichier;
		int n = 0;
		while (debut[n] && debut[n] != '.' && n < taille - 1) { nom[n] = debut[n]; ++n; }
		nom[n] = 0;
	}

	// ---- La chambre vide, aux cotes de piece::* --------------------------------
	void SoumettreChambre(NkRender3D *r3d, NkMeshSystem *meshes) {
		using namespace piece;
		const float W = kLargeur, L = kLongueur, H = kHauteur, e = kEpaisseurMur;
		const NkVec3f mur{ 0.93f, 0.85f, 0.72f }; // papier peint crème chaud, rayé ton sur ton (D14)

		// Sol : le parquet (rendu::SoumettreDecor) a son dessus à y = 0 ; le plancher est dessous.
		// Plafond AVEC ombre : le jour n'entre que par la fenêtre (rendu::AjouterLumieres).
		Boite(r3d, meshes, { 0.f, -0.12f, 0.f }, { W + 2.f * e, 0.10f, L + 2.f * e }, { 0.30f, 0.24f, 0.18f }, false);
		Boite(r3d, meshes, { 0.f, H + 0.05f, 0.f }, { W + 2.f * e, 0.10f, L + 2.f * e }, { 0.94f, 0.94f, 0.93f });
		// Murs gauche (-X) et droit (+X) pleins.
		Boite(r3d, meshes, { -W * 0.5f - e * 0.5f, H * 0.5f, 0.f }, { e, H, L }, mur, true, 1.f, rendu::Matiere::PapierPeint);
		Boite(r3d, meshes, {  W * 0.5f + e * 0.5f, H * 0.5f, 0.f }, { e, H, L }, mur, true, 1.f, rendu::Matiere::PapierPeint);

		// Mur du fond (-Z) avec la FENETRE au milieu (X = 0) : quatre morceaux, un cadre et une vitre.
		const float zF = -L * 0.5f - e * 0.5f;
		const float fl = kFenetreLargeur, fh = kFenetreHauteur, fa = kFenetreAllege;
		const float xFg = -W * 0.5f - e, xFd = W * 0.5f + e;
		Boite(r3d, meshes, { (xFg - fl * 0.5f) * 0.5f, H * 0.5f, zF }, { -fl * 0.5f - xFg, H, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);   // a gauche de la fenetre
		Boite(r3d, meshes, { (xFd + fl * 0.5f) * 0.5f, H * 0.5f, zF }, { xFd - fl * 0.5f, H, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);    // a droite de la fenetre
		Boite(r3d, meshes, { 0.f, fa * 0.5f, zF }, { fl, fa, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);                                      // sous la fenetre (allege)
		Boite(r3d, meshes, { 0.f, (fa + fh + H) * 0.5f, zF }, { fl, H - fa - fh, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);                  // au-dessus (linteau)
		const NkVec3f cadre{ 0.93f, 0.93f, 0.93f };
		Boite(r3d, meshes, { 0.f, fa + 0.02f, zF }, { fl, 0.04f, 0.12f }, cadre, false);                      // cadre : bas
		Boite(r3d, meshes, { 0.f, fa + fh - 0.02f, zF }, { fl, 0.04f, 0.12f }, cadre, false);                 // cadre : haut
		Boite(r3d, meshes, { -fl * 0.5f + 0.02f, fa + fh * 0.5f, zF }, { 0.04f, fh, 0.12f }, cadre, false);   // cadre : gauche
		Boite(r3d, meshes, {  fl * 0.5f - 0.02f, fa + fh * 0.5f, zF }, { 0.04f, fh, 0.12f }, cadre, false);   // cadre : droite
		Boite(r3d, meshes, { 0.f, fa + fh * 0.5f, zF }, { fl - 0.08f, fh - 0.08f, 0.01f }, { 0.80f, 0.90f, 0.95f }, false, 0.18f); // vitre

		// Mur d'entrée (+Z) avec l'ouverture de la porte : trois morceaux.
		const float zE = L * 0.5f + e * 0.5f;
		const float pG = kPorteCentreX - kPorteLargeur * 0.5f;
		const float pD = kPorteCentreX + kPorteLargeur * 0.5f;
		const float xG0 = -W * 0.5f - e, xD1 = W * 0.5f + e;
		Boite(r3d, meshes, { (xG0 + pG) * 0.5f, H * 0.5f, zE }, { pG - xG0, H, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);  // à gauche de la porte
		Boite(r3d, meshes, { (pD + xD1) * 0.5f, H * 0.5f, zE }, { xD1 - pD, H, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);  // à droite de la porte
		Boite(r3d, meshes, { kPorteCentreX, (kPorteHauteur + H) * 0.5f, zE },
			  { kPorteLargeur, H - kPorteHauteur, e }, mur, true, 1.f, rendu::Matiere::PapierPeint);                               // linteau
	}

	// ---- Caméra NKRenderer depuis une vue XR (FOV asymétrique consommé tel quel)
	NkCamera3D CameraFromXrView(const nkxr::NkXrView &view, const math::NkVec3f &viewerOffset) {
		NkCamera3DData cd;
		cd.position = view.position + viewerOffset;
		cd.target = cd.position + nkxr::NkXrForward(view.orientation);
		cd.up = nkxr::NkXrUp(view.orientation);
		cd.fovY = (view.fov.angleUp - view.fov.angleDown) * 180.f / math::NK_PI_F;
		const float32 tanW = math::NkTan(view.fov.angleRight) - math::NkTan(view.fov.angleLeft);
		const float32 tanH = math::NkTan(view.fov.angleUp) - math::NkTan(view.fov.angleDown);
		cd.aspect = (tanH > 1e-6f) ? (tanW / tanH) : 1.f;
		cd.nearPlane = 0.05f;
		cd.farPlane = 200.f;
		cd.useFovAsym = true;
		cd.fovLeft = view.fov.angleLeft;
		cd.fovRight = view.fov.angleRight;
		cd.fovUp = view.fov.angleUp;
		cd.fovDown = view.fov.angleDown;
		return NkCamera3D(cd);
	}

	// ---- Choix du backend graphique par une variable d'environnement ------------
	// VR_BACKEND = opengl (defaut) | vulkan | dx12 | dx11 | auto
	// (vulkan : absent des kits actuels, NK_RHI_VK_ENABLED non defini ; dx11/dx12 : le shader PBR depasse 16 echantillonneurs)
	const char *NomApiVoulue() {
		const char *v = getenv("VR_BACKEND");
		return (v && *v) ? v : "opengl";
	}
	NkGraphicsApi ApiVoulue() {
		const char *v = NomApiVoulue();
		char n[16] = { 0 };
		for (int i = 0; i < 15 && v[i]; ++i) n[i] = (char)((v[i] >= 'A' && v[i] <= 'Z') ? v[i] + 32 : v[i]);
		if (!strcmp(n, "vulkan") || !strcmp(n, "vk")) return NkGraphicsApi::NK_GFX_API_VULKAN;
		if (!strcmp(n, "opengl") || !strcmp(n, "gl")) return NkGraphicsApi::NK_GFX_API_OPENGL;
		if (!strcmp(n, "dx12")   || !strcmp(n, "d3d12")) return NkGraphicsApi::NK_GFX_API_DX12;
		if (!strcmp(n, "dx11")   || !strcmp(n, "d3d11")) return NkGraphicsApi::NK_GFX_API_DX11;
		return NkGraphicsApi::NK_GFX_API_NONE; // "auto" ou inconnu : detection automatique
	}

	// ---- Mesure du temps d'image ------------------------------------------------
	// Deux grandeurs, à ne PAS confondre :
	//   PERIODE = d'un début de frame au suivant (inclut l'attente WaitFrame : la
	//             cadence que voit l'utilisateur) ;
	//   TRAVAIL = BeginFrame -> EndFrame, SANS l'attente (ce que COÛTE votre code).
	constexpr int kEchauffement = 120; // images ignorées (chargement, caches)
	constexpr int kEchantillons = 600; // images mesurées
	double gPeriode[kEchantillons];
	double gTravail[kEchantillons];
	int gN = 0;

	uint64 MaintenantNs() { return uint64(NkChrono::Now().nanoseconds); }

	void InformationsAlimentation(char *plan, size_t taillePlan, char *secteur, size_t tailleSecteur) {
		snprintf(plan, taillePlan, "indisponible");
		snprintf(secteur, tailleSecteur, "indisponible");
#ifdef _WIN32
		SYSTEM_POWER_STATUS status{};
		if (GetSystemPowerStatus(&status)) {
			const char *nomSecteur = status.ACLineStatus == 1 ? "secteur" :
									 status.ACLineStatus == 0 ? "batterie" : "inconnu";
			snprintf(secteur, tailleSecteur, "%s", nomSecteur);
		}

		HMODULE powrprof = LoadLibraryW(L"powrprof.dll");
		if (powrprof) {
			using GetActiveScheme = DWORD(WINAPI *)(HKEY, GUID **);
			auto getActiveScheme = reinterpret_cast<GetActiveScheme>(GetProcAddress(powrprof, "PowerGetActiveScheme"));
			GUID *active = nullptr;
			if (getActiveScheme && getActiveScheme(nullptr, &active) == ERROR_SUCCESS && active) {
				snprintf(plan, taillePlan, "%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
						 static_cast<unsigned long>(active->Data1), active->Data2, active->Data3,
						 active->Data4[0], active->Data4[1], active->Data4[2], active->Data4[3],
						 active->Data4[4], active->Data4[5], active->Data4[6], active->Data4[7]);
				LocalFree(active);
			}
			FreeLibrary(powrprof);
		}
#endif
	}

	const char *ValeurOuInconnue(const char *valeur) {
		return valeur && *valeur ? valeur : "indisponible";
	}

	bool VariableActive(const char *nom) {
		const char *valeur = getenv(nom);
		return valeur && *valeur && strcmp(valeur, "0") != 0 && strcmp(valeur, "false") != 0;
	}

	char gCarte[96] = "inconnue"; // carte graphique réellement utilisée : on ne compare pas deux mesures de cartes différentes

	void Trier(double *v, int n) { // tri par insertion : n = 600, largement assez
		for (int i = 1; i < n; ++i) {
			const double x = v[i];
			int j = i - 1;
			while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; --j; }
			v[j + 1] = x;
		}
	}
	struct Stat { double moy, med, p95, max; };
	Stat Resumer(const double *src, int n) {
		double tmp[kEchantillons];
		double somme = 0.0;
		for (int i = 0; i < n; ++i) { tmp[i] = src[i]; somme += src[i]; }
		Trier(tmp, n);
		int i95 = (n * 95) / 100;
		if (i95 >= n) i95 = n - 1;
		return { somme / n, tmp[(n - 1) / 2], tmp[i95], tmp[n - 1] };
	}

	void EcrireRapport(const char *systeme, uint32 eyeW, uint32 eyeH, float32 hz, bool stereo, bool readback,
					   const NkContextInfo &gpu) {
		const Stat p = Resumer(gPeriode, gN), t = Resumer(gTravail, gN);
		const uint64 readbackOctetsEstimes =
			readback ? uint64(eyeW) * uint64(eyeH) * 4u * nkxr::NK_XR_EYE_COUNT : 0u;
		// La configuration se lit dans le chemin de l'executable (Build\\Bin\\Release-Windows\\...) : NDEBUG n'est pas defini par Jenga.
		const char *config = "inconnue";
#ifdef _WIN32
		const char *ligneCmd = GetCommandLineA();
		if (ligneCmd && strstr(ligneCmd, "Release-Windows")) config = "Release";
		else if (ligneCmd && strstr(ligneCmd, "Debug-Windows")) config = "Debug";
#endif
#ifdef __OPTIMIZE__
		const char *optimise = "oui";   // le compilateur a optimise ce programme
#else
		const char *optimise = "non";   // aucune optimisation : ce n'est pas un vrai Release
#endif
		const char *machine = getenv("COMPUTERNAME");
		if (!machine) machine = getenv("HOSTNAME");
		if (!machine) machine = "machine-inconnue";
		char planAlimentation[64], secteur[32];
		InformationsAlimentation(planAlimentation, sizeof(planAlimentation), secteur, sizeof(secteur));
		const char *pose = getenv("NK_XR_SIM_POSE");
		const char *processeur = getenv("PROCESSOR_IDENTIFIER");
		char vram[32];
		if (gpu.vramMB) snprintf(vram, sizeof(vram), "%u", gpu.vramMB);
		else snprintf(vram, sizeof(vram), "indisponible");
		char buf[2048];
		snprintf(buf, sizeof(buf),
				 "machine=%s config=%s optimise=%s systeme=\"%s\" oeil=%ux%u hz_affichage=%.0f images=%d "
				 "stereo=%s readback=%s readback_estime_octets=%llu decor=%s vsync=%s secteur=%s carte=\"%s\"\n"
				 "api=%s renderer=\"%s\" gpu_vendor=\"%s\" gpu_version=\"%s\" vram_mo=%s "
				 "processeur=\"%s\" alimentation=%s plan_alimentation=%s "
				 "pose_fixe=%s pose=\"%.120s\" backend_demande=%s\n"
				 "PERIODE ms : moyenne %.3f  mediane %.3f  p95 %.3f  max %.3f\n"
				 "TRAVAIL ms : moyenne %.3f  mediane %.3f  p95 %.3f  max %.3f\n"
				 "budget a 72 Hz = 13.889 ms ; a 90 Hz = 11.111 ms\n",
				 machine, config, optimise, systeme, eyeW, eyeH, hz, gN,
				 stereo ? "oui" : "non", readback ? "oui" : "non",
				 static_cast<unsigned long long>(readbackOctetsEstimes),
				 VariableActive("VR_SANS_DECOR") ? "non" : "oui",
				 VariableActive("VR_VSYNC") ? "oui" : "non", secteur, gCarte,
				 NkGraphicsApiName(gpu.api), ValeurOuInconnue(gpu.renderer), ValeurOuInconnue(gpu.vendor),
				 ValeurOuInconnue(gpu.version), vram, ValeurOuInconnue(processeur),
				 secteur, planAlimentation, pose && *pose ? "oui" : "non", pose ? pose : "",
				 ValeurOuInconnue(getenv("VR_BACKEND")),
				 p.moy, p.med, p.p95, p.max, t.moy, t.med, t.p95, t.max);
		logger.Infof("[ChambreVR] RAPPORT D'IMAGE\n%s", buf);
		FILE *f = fopen("mesures_image.txt", "w");
		if (!f) {
			logger.Error("[ChambreVR] Impossible d'ouvrir mesures_image.txt pour ecrire le rapport.");
		} else {
			const bool ecritureOk = fputs(buf, f) >= 0;
			const bool fermetureOk = fclose(f) == 0;
			if (!ecritureOk || !fermetureOk)
				logger.Error("[ChambreVR] Echec d'ecriture du rapport mesures_image.txt.");
		}
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	// ── 1) Fenêtre (non redimensionnable : S1 n'a pas besoin du cas) ─────────────
	NkWindowConfig winCfg;
	winCfg.title = "Chambre VR";
	winCfg.width = 1280;
	winCfg.height = 720;
	winCfg.centered = true;
	winCfg.resizable = false;
	NkWindow window(winCfg);
	if (!window.IsValid()) { logger.Error("[ChambreVR] Création fenêtre KO"); return 1; }

	// ── 2) Session XR (simulateur) D'ABORD, device ENSUITE ───────────────────────
	nkxr::NkXrSessionDesc xrDesc;
	xrDesc.window = &window;
	xrDesc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR; // S1 : sans casque
	xrDesc.ipdMeters = 0.063f;                 // valeur de départ ; réglable en direct plus bas
	xrDesc.simulator.eyeHeightMeters = 1.60f;  // hauteur des yeux au départ (à adapter)
	nkxr::NkXrApplyEnvOverrides(xrDesc);       // NK_XR_SIM_* : réglages de développement
	nkxr::NkXrSession *xrSession = nkxr::NkXrSession::Create(xrDesc);
	if (!xrSession) { logger.Error("[ChambreVR] Session XR KO"); return 4; }

	// Actions d'interaction (S3) : déclarées par INTENTION, le backend les lie au matériel.
	// Simulateur : clic droit = saisir, clic gauche = se téléporter, flèches haut/bas = rapprocher/éloigner,
	// J/L = tourner d'un quart de tour. Casque : grip, gâchette, stick gauche, stick droit.
	nkxr::NkXrActionSet actions;
	const nkxr::NkXrActionHandle aSaisir = actions.CreateAction({ "saisir", nkxr::NkXrActionType::NK_XR_ACTION_BOOL, nkxr::NkXrActionUsage::NK_XR_USAGE_GRAB });
	const nkxr::NkXrActionHandle aTeleporter = actions.CreateAction({ "teleporter", nkxr::NkXrActionType::NK_XR_ACTION_BOOL, nkxr::NkXrActionUsage::NK_XR_USAGE_SELECT });
	const nkxr::NkXrActionHandle aViser = actions.CreateAction({ "viser", nkxr::NkXrActionType::NK_XR_ACTION_POSE, nkxr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE });
	const nkxr::NkXrActionHandle aPousser = actions.CreateAction({ "pousser", nkxr::NkXrActionType::NK_XR_ACTION_VEC2, nkxr::NkXrActionUsage::NK_XR_USAGE_MOVE });
	const nkxr::NkXrActionHandle aTourner = actions.CreateAction({ "tourner", nkxr::NkXrActionType::NK_XR_ACTION_VEC2, nkxr::NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT });
	const nkxr::NkXrActionHandle aVibrer = actions.CreateAction({ "vibrer", nkxr::NkXrActionType::NK_XR_ACTION_HAPTIC, nkxr::NkXrActionUsage::NK_XR_USAGE_HAPTIC });
	if (!xrSession->AttachActionSet(actions)) logger.Error("[ChambreVR] Actions d'interaction non attachees");

	NkDeviceInitInfo devInfo{};
	devInfo.surface = window.GetSurfaceDesc();
	devInfo.width = (uint32)window.GetSize().width;
	devInfo.height = (uint32)window.GetSize().height;

	// Backend graphique choisi PAR UNE DONNEE (variable VR_BACKEND = vulkan | opengl | dx12 | dx11 | auto).
	// Defaut : OpenGL (Vulkan n'est pas compile dans les kits ; DX11/DX12 refusent le shader PBR, erreur X4510).
	// Si le backend voulu ne demarre pas, on retombe sur la detection automatique.
	// La fenêtre n'est qu'un miroir : le rythme vient de WaitFrame. Attendre EN PLUS l'écran (60 Hz) bloquait chaque image
	// jusqu'au balayage suivant et comptait cette attente dans le TRAVAIL (D21). VR_VSYNC=1 la rétablit, pour mesurer.
	if (!VariableActive("VR_VSYNC")) devInfo.context.opengl.swapInterval = NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE;
	const NkGraphicsApi voulue = ApiVoulue();
	NkIDevice *device = nullptr;
	if (voulue != NkGraphicsApi::NK_GFX_API_NONE) {
		devInfo.api = voulue;
		devInfo.context.api = voulue;
		device = NkDeviceFactory::Create(devInfo);
		if (device && !device->IsValid()) { device = nullptr; }
		logger.Infof("[ChambreVR] Backend demande : %s -> %s\n", NomApiVoulue(),
					 device ? "OK" : "echec, repli sur la detection automatique");
	}
	if (!device) {
		devInfo.api = NkGraphicsApi::NK_GFX_API_NONE;
		devInfo.context.api = NkGraphicsApi::NK_GFX_API_NONE;
		device = NkDeviceFactory::CreateAutoDetect(devInfo);
	}
	if (!device || !device->IsValid()) { logger.Error("[ChambreVR] Device KO"); return 2; }

#ifdef _WIN32
	if (device->GetApi() == NkGraphicsApi::NK_GFX_API_OPENGL)
		if (const unsigned char *nomCarte = glGetString(0x1F01u /* GL_RENDERER */)) snprintf(gCarte, sizeof(gCarte), "%s", (const char *)nomCarte);
#endif
	logger.Infof("[ChambreVR] Carte graphique : %s\n", gCarte);
	if (strstr(gCarte, "Intel")) logger.Warn("[ChambreVR] Puce integree : image corrompue et mesures sans valeur. Branchez le secteur, puis relancez.");

	const uint32 W = devInfo.width, H = devInfo.height;
	NkRendererConfig cfgMain = NkRendererConfig::For2D(devInfo.api, W, H);
	cfgMain.Enable(NK_SS_OFFSCREEN);
	NkRenderer *rMain = NkRenderer::Create(device, cfgMain);
	if (!rMain) { logger.Error("[ChambreVR] Compositeur KO"); return 3; }

	const nkxr::NkXrSystemInfo xrInfo = xrSession->GetSystemInfo();
	NkContextInfo gpuInfo = device->GetContextInfo();
#ifdef _WIN32
	if (gpuInfo.api == NkGraphicsApi::NK_GFX_API_OPENGL) {
		if (!gpuInfo.renderer || !*gpuInfo.renderer)
			gpuInfo.renderer = reinterpret_cast<const char *>(glGetString(0x1F01u));
		if (!gpuInfo.vendor || !*gpuInfo.vendor)
			gpuInfo.vendor = reinterpret_cast<const char *>(glGetString(0x1F00u));
		if (!gpuInfo.version || !*gpuInfo.version)
			gpuInfo.version = reinterpret_cast<const char *>(glGetString(0x1F02u));
	}
#endif
	const uint32 eyeW = W / 2, eyeH = H; // simulateur : une demi-fenêtre par œil
	logger.Infof("[ChambreVR] Système : %s | oeil %ux%u | chambre %.2f x %.2f x %.2f m\n",
				 xrInfo.systemName, eyeW, eyeH, piece::kLargeur, piece::kLongueur, piece::kHauteur);
	logger.Infof("[ChambreVR] GPU reel : %s | renderer=%s | vendeur=%s | version=%s\n",
				 NkGraphicsApiName(gpuInfo.api), ValeurOuInconnue(gpuInfo.renderer),
				 ValeurOuInconnue(gpuInfo.vendor), ValeurOuInconnue(gpuInfo.version));

	// ── 3) Une cible + un renderer 3D par œil ────────────────────────────────────
	NkOffscreenTarget *eyeTargets[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };
	NkRenderer *rEye[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };
	nkxr::NkXrSwapchain *eyeSwapchains[nkxr::NK_XR_EYE_COUNT] = { nullptr, nullptr };
	for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
		NkOffscreenDesc od;
		od.width = eyeW; od.height = eyeH;
		od.hasDepth = true; od.hdr = false;
		od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
		od.readable = true; od.readback = VariableActive("VR_READBACK");
		const char *nom = (e == 0) ? "Chambre_OeilGauche" : "Chambre_OeilDroit";
		od.name = nom;
		eyeTargets[e] = rMain->CreateOffscreen(od);
		if (!eyeTargets[e]) { logger.Errorf("[ChambreVR] Cible oeil %u KO\n", e); return 5; }

		NkRendererConfig cfgEye = NkRendererConfig::ForGame(devInfo.api, eyeW, eyeH);
		cfgEye.Disable(NK_SS_RENDER2D);
		cfgEye.Disable(NK_SS_TEXT);
		cfgEye.Disable(NK_SS_OVERLAY);
		cfgEye.Disable(NK_SS_VFX);        // ni particules ni décalques
		cfgEye.Disable(NK_SS_ANIMATION);  // ni squelettes ni morphes
		cfgEye.Enable(NK_SS_OFFSCREEN);
		// Rendu : pas d'occlusion ambiante écran — à 640 px par œil elle dessinait des taches sombres granuleuses le
		// long des arêtes ; les ombres du soleil et les cartes de relief font ce travail. Bloom réservé aux vraies
		// sources lumineuses (fenêtre au soleil, abat-jour) pour ne pas délaver la chambre.
		cfgEye.postProcess.ssao = false;
		// Étalonnage : un peu plus de contraste et de couleur, sinon les tons moyens restent délavés après l'ACES.
		cfgEye.postProcess.colorGrading = true;
		cfgEye.postProcess.contrast = 1.12f;
		cfgEye.postProcess.saturation = 1.18f;
		// Ombres : la carte du soleil couvre 20 m (la chambre et ses abords) au lieu de 200 : des ombres nettes.
		cfgEye.shadow.maxDistance = 20.f;
		cfgEye.shadow.cascadeCount = 1;   // une seule cascade : la pièce entière tient dans 20 m (4 = 4 passes d'ombre par œil)
		cfgEye.shadow.resolution = 1024;  // sur 20 m : ~2 cm par texel, assez pour une chambre
		cfgEye.shadow.pcss = false;       // PCF 3x3 : 16 échantillons de PCSS par pixel et par œil coûtaient trop (MESURES)
		cfgEye.postProcess.bloomThreshold = 1.6f;
		cfgEye.postProcess.bloomStrength = 0.35f;
		rEye[e] = NkRenderer::Create(device, cfgEye);
		if (!rEye[e]) { logger.Errorf("[ChambreVR] Renderer oeil %u KO\n", e); return 6; }
		rEye[e]->SetRenderSizeOverride(eyeW, eyeH);
		rEye[e]->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()));
		rEye[e]->SetBackgroundColor({ 0.50f, 0.67f, 0.88f, 1.f }); // le ciel, vu par la fenêtre
		if (auto *shadow = rEye[e]->GetShadow()) { shadow->GetConfig().autoFitDirectional = true; }
		// Contour doré autour du meuble visé ou tenu : on le voit quelle que soit sa couleur.
		rEye[e]->GetRender3D()->SetSelectionOutline(true, { 1.f, 0.78f, 0.25f, 1.f }, 3.f);

		nkxr::NkXrSwapchainDesc sc;
		sc.width = eyeW; sc.height = eyeH; sc.imageCount = 1;
		sc.eye = nkxr::NkXrEye(e); sc.name = nom;
		eyeSwapchains[e] = xrSession->CreateSwapchain(sc);
		eyeSwapchains[e]->SetImageNative(0, uint64(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()).id));
	}

	// ── 3b) Les meubles : un maillage par œil, car chaque œil a son propre renderer ──
	NkMeshHandle meubleMesh[kNbMeubles][nkxr::NK_XR_EYE_COUNT];
	NkVec3f meubleEchelle[kNbMeubles];
	bool meubleOk[kNbMeubles];
	for (int i = 0; i < kNbMeubles; ++i) {
		meubleOk[i] = false;
		meubleEchelle[i] = NkVec3f(1.f, 1.f, 1.f);
		for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) meubleMesh[i][e] = NkMeshHandle::Null();

		FILE *test = fopen(kMeubles[i].fichier, "rb");
		if (!test) {
			logger.Errorf("[ChambreVR] Meuble introuvable : %s (lancez depuis le dossier VR-project)\n", kMeubles[i].fichier);
			continue;
		}
		fclose(test);

		for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e)
			meubleMesh[i][e] = rEye[e]->GetMeshSystem()->Import(NkString(kMeubles[i].fichier));

		// Mise à l'échelle : taille réelle voulue / taille du modèle.
		const NkAABB b = rEye[0]->GetMeshSystem()->GetBounds(meubleMesh[i][0]);
		const float tx = b.max.x - b.min.x, ty = b.max.y - b.min.y, tz = b.max.z - b.min.z;
		if (tx > 1e-4f && ty > 1e-4f && tz > 1e-4f)
			meubleEchelle[i] = NkVec3f(kMeubles[i].taille[0] / tx, kMeubles[i].taille[1] / ty, kMeubles[i].taille[2] / tz);
		meubleOk[i] = true;
		logger.Infof("[ChambreVR] Meuble charge : %s (modele %.2f x %.2f x %.2f m)\n", kMeubles[i].fichier, tx, ty, tz);
	}

	// ── 3c) Les meubles deviennent saisissables : leur place vit désormais ici, kMeubles est la place de départ ─
	interaction::Objet objets[kNbMeubles];
	for (int i = 0; i < kNbMeubles; ++i) {
		const Meuble &m = kMeubles[i];
		objets[i].x = m.x;
		objets[i].z = m.z;
		objets[i].quarts = (int(m.rotationY / 90.f + 0.5f) % 4 + 4) % 4;
		objets[i].largeur = m.taille[0];
		objets[i].hauteur = meubleOk[i] ? m.taille[1] : 0.f; // un meuble non chargé n'est pas visable
		objets[i].profondeur = m.taille[2];
		objets[i].bas = !m.petit && m.taille[1] < 0.05f;     // le tapis (pas le livre, qui est un petit objet)
		objets[i].dessus = m.dessus;
		objets[i].petit = m.petit;
		if (!meubleOk[i]) { objets[i].largeur = 0.f; objets[i].profondeur = 0.f; }
	}
	// D'ABORD le manipulateur, qui retient la place d'origine des meubles (touche R) ; ENSUITE l'aménagement gardé.
	interaction::Manipulateur manip(objets, kNbMeubles, piece::kLargeur, piece::kLongueur);
	interaction::Affichage vue;
	sauvegarde::Amenagements amenagements("Resources", objets, kNbMeubles, piece::kLargeur, piece::kLongueur);
	if (VariableActive("VR_MEASURE_EXIT"))
		logger.Info("[Sauvegarde] Mesure : disposition d'origine, pour que toutes les machines mesurent la meme scene.");
	else if (amenagements.Demarrer())
		manip.RecalculerSupports();
	logger.Infof("[Sauvegarde] Amenagement %d : %s\n", amenagements.Actif(), amenagements.Message());
	// L'exercice (D29) : les mêmes objets, un trajet plus long et encombré. F9 ou R pour en sortir.
	auto PoserExercice = [&] {
		manip.AnnulerSaisie();
		exercice::Placer(objets, kNbMeubles);
		manip.RecalculerSupports();
	};
	if (VariableActive("VR_EXERCICE")) PoserExercice();

	// Le trajet lit -> porte et la nuit. Pendant une mesure, ni l'un ni l'autre : la scène reste celle des mesures passées.
	int iLit = -1, iVeilleuse = -1;
	for (int i = 0; i < kNbMeubles; ++i) {
		if (strstr(kMeubles[i].fichier, "/lit.obj")) iLit = i;
		if (strstr(kMeubles[i].fichier, "lampe_chevet")) iVeilleuse = i;
	}
	const trajet::Chambre chambreTrajet{ piece::kLargeur, piece::kLongueur, piece::kPorteCentreX, piece::kPorteLargeur };
	trajet::Trajet chemin;
	interaction::Objet objetsVus[kNbMeubles];      // disposition du dernier calcul
	bool cheminAJour = false, voirTrajet = !VariableActive("VR_MEASURE_EXIT"), voirPanneau = true;
	bool nuit = VariableActive("VR_NUIT");
	uint64 dernierCalcul = 0;

	// ── 4) Événements : Échap = sortie propre, PgUp/PgDn = écart interpupillaire, R = meubles à leur place de départ ─
	bool running = true;
	float32 ipd = xrDesc.ipdMeters; // l'écart RÉEL appliqué aux yeux (réglable en direct)
	NkEventSystem &events = NkEvents();
	events.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) { running = false; });
	events.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *ev) {
		const NkKey k = ev->GetKey();
		if (k == NkKey::NK_ESCAPE) { xrSession->RequestExit(); }
		if (k == NkKey::NK_PAGE_UP)   { ipd = math::NkClamp(ipd + 0.001f, 0.050f, 0.075f); }
		if (k == NkKey::NK_PAGE_DOWN) { ipd = math::NkClamp(ipd - 0.001f, 0.050f, 0.075f); }
		if (k == NkKey::NK_R) { manip.Reinitialiser(); }
		if (k == NkKey::NK_F4) { PoserExercice(); }
		if (k == NkKey::NK_T) { voirTrajet = !voirTrajet; }
		if (k == NkKey::NK_N) { nuit = !nuit; }
		if (k == NkKey::NK_P) { voirPanneau = !voirPanneau; } // il cache la fenêtre : on peut le ranger
		// Aménagements (D25) : F1 à F3 pour passer de l'un à l'autre, F5 garder, F9 recharger.
		const int numero = k == NkKey::NK_F1 ? 1 : (k == NkKey::NK_F2 ? 2 : (k == NkKey::NK_F3 ? 3 : 0));
		if (numero || k == NkKey::NK_F5 || k == NkKey::NK_F9) {
			const bool bouge = numero ? amenagements.Choisir(numero) : (k == NkKey::NK_F9 && amenagements.Recharger());
			if (k == NkKey::NK_F5) amenagements.Garder();
			if (bouge) { manip.AnnulerSaisie(); manip.RecalculerSupports(); }
			logger.Infof("[Sauvegarde] %s\n", amenagements.Message());
		}
	});
	window.ShowMouse(false);
	window.ClipMouseToClient(true);

	// Les cotes passées au décor et aux lumières (source unique : namespace piece, D1).
	const rendu::Cotes cotes{ piece::kLargeur, piece::kLongueur, piece::kHauteur, piece::kEpaisseurMur,
							  piece::kPorteCentreX, piece::kPorteLargeur, piece::kPorteHauteur,
							  piece::kFenetreLargeur, piece::kFenetreHauteur, piece::kFenetreAllege };

	// Textures et matériaux : une fois par œil (chaque œil a son renderer).
	for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
		if (!rendu::ChargerMateriaux(rEye[e], int(e))) logger.Error("[ChambreVR] Textures incompletes : rendu sans grain ni relief");
	}

	// ── 5) Boucle ────────────────────────────────────────────────────────────────
	// Le son place (module son/) : un tic-tac de reveil sur la table de chevet. Sans sortie audio, la scene continue sans son.
	son::SonPlace sonTable;
	son::Effets effets; // les sons des gestes : saisir, poser, glisser, heurter, marcher, se téléporter
	if (sonTable.Demarrer()) effets.Demarrer();
	NkMat4f vpOeil[nkxr::NK_XR_EYE_COUNT];   // matrice vue-projection de chaque oeil, pour le panneau (module panneau/)
	// Où la tête peut aller (D22) : la chambre, l'embrasure de la porte, le couloir ; le tout réduit du rayon du corps.
	const float rc = interaction::kRayonCorps, demiL = piece::kLargeur * 0.5f, demiP = piece::kLongueur * 0.5f, mur = piece::kEpaisseurMur;
	const interaction::Zone zonesMarche[] = {
		{ -demiL + rc, demiL - rc, -demiP + rc, demiP - rc },                                              // chambre
		{ piece::kPorteCentreX - piece::kPorteLargeur * 0.5f + rc, piece::kPorteCentreX + piece::kPorteLargeur * 0.5f - rc,
		  demiP - rc - 0.01f, demiP + mur + rc + 0.01f },                                                  // embrasure
		{ -demiL - mur - 1.0f + rc, demiL - rc, demiP + mur + rc, demiP + mur + 1.20f - rc },              // couloir (rendu::Porte)
	};
	NkVec3f teteAvant(0.f, 0.f, 0.f);
	bool teteConnue = false;

	const bool stereo = !VariableActive("VR_MONO_TEST");
	const bool readback = VariableActive("VR_READBACK");
	const bool mesurePuisQuitter = VariableActive("VR_MEASURE_EXIT");
	if (!stereo) logger.Warn("[MESURE] VR_MONO_TEST actif : rendu d'un seul oeil, ne pas utiliser pour jouer.");
	// Mesure du coût du décor (module rendu/) : VR_SANS_DECOR=1 garde la pièce aux cotes et les meubles, sans le décor.
	const bool decor = !VariableActive("VR_SANS_DECOR");
	if (!decor) logger.Warn("[MESURE] VR_SANS_DECOR actif : pièce et meubles seuls, ne pas utiliser pour jouer.");
	if (mesurePuisQuitter) logger.Info("[MESURE] Fermeture automatique apres 600 images mesurees.");

	nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
	bool sessionRunning = false;
	bool rapportEcrit = false;
	bool mesurePanneauEcrite = false;
	uint64 frameIdx = 0, dernierDebut = 0;
	float32 dernierTravailMs = 0.f, dernierePeriodeMs = 0.f;
	int dernierCoteSon = 2;
	// On démarre près de la porte, face au fond : le viewer est DÉCALÉ, le tracking reste la vérité.
	// La téléportation déplace ce décalage (jamais le tracking).
	NkVec3f worldOffset(0.f, 0.f, piece::kLongueur * 0.5f - 0.9f);
	nkxr::NkXrPose mainDroite;
	bool mainOk = false;
	float tournerAvant = 0.f;  // pour ne tourner qu'une fois par appui sur J / L

	while (running && window.IsOpen()) {
		events.PollEvents();
		if (!running) break;

		nkxr::NkXrEvent xev;
		while (xrSession->PollEvent(xev)) {
			if (xev.type != nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) continue;
			switch (xev.state) {
				case nkxr::NkXrSessionState::NK_XR_STATE_READY:    sessionRunning = xrSession->Begin(); break;
				case nkxr::NkXrSessionState::NK_XR_STATE_STOPPING: xrSession->End(); sessionRunning = false; break;
				case nkxr::NkXrSessionState::NK_XR_STATE_EXITING:  running = false; break;
				default: break;
			}
		}
		if (!running || !sessionRunning) { NkChrono::SleepMilliseconds(5); continue; }

		const uint64 tDebut = MaintenantNs();
		nkxr::NkXrFrameState frameState;
		if (!xrSession->WaitFrame(frameState)) continue;
		const uint64 tApresAttente = MaintenantNs(); // le TRAVAIL commence ici
		xrSession->BeginFrame();
		++frameIdx;

		// Les yeux, PRÉDITS pour l'instant d'affichage.
		nkxr::NkXrView views[nkxr::NK_XR_EYE_COUNT];
		const bool haveViews = xrSession->LocateViews(stage, frameState.predictedDisplayTime, views);
		if (haveViews) {
			// Écart interpupillaire réglable : on repart du CENTRE de la tête et on
			// écarte les deux yeux de ±ipd/2 le long de l'axe droit de la tête.
			const NkVec3f centre = (views[0].position + views[1].position) * 0.5f;
			const NkVec3f droite = nkxr::NkXrRight(views[0].orientation);
			views[0].position = centre - droite * (ipd * 0.5f);
			views[1].position = centre + droite * (ipd * 0.5f);

			// Les murs, les meubles, le sol et le plafond arrêtent la tête (D22). Le tracking reste la vérité : c'est le
			// décalage du viewer qui absorbe ce que le mur refuse, comme pour la téléportation.
			{
				const NkVec3f voulu = centre + worldOffset;
				if (teteConnue) {
					bool bloque = false;
					NkVec3f tete = interaction::Marcher(zonesMarche, 3, objets, kNbMeubles, manip.Tenu(), teteAvant, voulu, bloque);
					tete.y = math::NkClamp(voulu.y, 0.30f, piece::kHauteur - 0.15f);
					worldOffset = worldOffset + (tete - voulu);
					const float mx = tete.x - teteAvant.x, mz = tete.z - teteAvant.z;
					const NkVec3f pieds(tete.x, 0.f, tete.z);
					bool surTapis = false;
					for (int i = 0; i < kNbMeubles; ++i) {
						if (!objets[i].bas) continue;
						float hx, hz;
						interaction::DemiEmprise(objets[i], objets[i].quarts, hx, hz);
						surTapis = surTapis || (math::NkAbs(tete.x - objets[i].x) < hx && math::NkAbs(tete.z - objets[i].z) < hz);
					}
					effets.Marcher(pieds, math::NkSqrt(mx * mx + mz * mz), surTapis);
					if (bloque) effets.Choc(NkVec3f(voulu.x, 1.f, voulu.z));
					teteAvant = tete;
				} else {
					teteAvant = voulu;
					teteConnue = true;
				}
			}

			// Le son place : les oreilles suivent la tete ; le reveil suit la table de chevet (meuble n°2), meme deplacee.
			{
				const interaction::Objet &table = objets[2];
				const NkVec3f sourceSon(table.x, table.y + 0.65f, table.z);
				sonTable.MettreAJour(centre + worldOffset, nkxr::NkXrForward(views[0].orientation),
									 nkxr::NkXrUp(views[0].orientation), sourceSon);
				const NkVec3f depuisTete = sourceSon - (centre + worldOffset);
				const NkVec3f axeDroit = nkxr::NkXrRight(views[0].orientation);
				const float cote = depuisTete.x * axeDroit.x + depuisTete.y * axeDroit.y + depuisTete.z * axeDroit.z;
				const int coteActuel = cote > 0.02f ? 1 : (cote < -0.02f ? -1 : 0);
				if (coteActuel != dernierCoteSon) {
					logger.Infof("[Son] Source par rapport a la tete : %s (lateral %.2f m).\n",
								 coteActuel > 0 ? "droite" : (coteActuel < 0 ? "gauche" : "centre"), cote);
					dernierCoteSon = coteActuel;
				}
			}

			static bool dit = false; // une fois : ce que dit VRAIMENT chaque œil
			if (!dit) {
				dit = true;
				const NkVec3f d = views[1].position - views[0].position;
				logger.Infof("[ChambreVR] Ecart des yeux : %.1f mm | hauteur des yeux : %.3f m\n",
							 1000.f * math::NkSqrt(d.x * d.x + d.y * d.y + d.z * d.z), centre.y);
			}

			// ── Interaction (S3) : viser, saisir / poser, tourner, se téléporter ──
			xrSession->SyncActions();
			nkxr::NkXrActionStateBool sSaisir, sTeleporter;
			nkxr::NkXrActionStateVec2 sPousser, sTourner;
			xrSession->GetActionStateBool(aSaisir, sSaisir);
			xrSession->GetActionStateBool(aTeleporter, sTeleporter);
			xrSession->GetActionStateVec2(aPousser, sPousser);
			xrSession->GetActionStateVec2(aTourner, sTourner);
			mainOk = xrSession->LocateActionPose(aViser, stage, frameState.predictedDisplayTime, mainDroite);
			if (mainOk) {
				// Le rayon part de la main, dans le repère de la PIÈCE (tracking + décalage du viewer).
				interaction::Rayon rayon{ mainDroite.position + worldOffset, nkxr::NkXrForward(mainDroite.orientation) };
				int tourner = 0;
				if (sTourner.current.x > 0.5f && tournerAvant <= 0.5f) tourner = -1;  // L : quart de tour à droite
				if (sTourner.current.x < -0.5f && tournerAvant >= -0.5f) tourner = 1; // J : quart de tour à gauche
				tournerAvant = sTourner.current.x;
				const float dt = math::NkClamp(dernierePeriodeMs * 0.001f, 0.f, 0.1f);

				const int tenuAvant = manip.Tenu();
				const NkVec3f placeAvant = tenuAvant >= 0 ? NkVec3f(objets[tenuAvant].x, 0.f, objets[tenuAvant].z) : NkVec3f(0.f, 0.f, 0.f);
				manip.MettreAJour(rayon, sSaisir.current, tourner, sPousser.current.y, dt);
				if (manip.Tenu() != tenuAvant) xrSession->ApplyHaptic(aVibrer, 0.6f, 0.05f); // prise ou pose : un petit retour

				// Les sons du geste, à l'endroit de l'objet.
				const int tenu = manip.Tenu();
				if (tenu >= 0 && tenuAvant < 0) effets.Prise(NkVec3f(objets[tenu].x, objets[tenu].y, objets[tenu].z));
				if (tenu < 0 && tenuAvant >= 0)
					effets.Pose(NkVec3f(objets[tenuAvant].x, objets[tenuAvant].y, objets[tenuAvant].z), objets[tenuAvant].petit || objets[tenuAvant].bas);
				if (tenu >= 0 && tenu == tenuAvant) {
					const NkVec3f ici(objets[tenu].x, 0.f, objets[tenu].z);
					const float d = math::NkAbs(ici.x - placeAvant.x) + math::NkAbs(ici.z - placeAvant.z);
					effets.Glisser(!objets[tenu].petit && d > 0.001f, ici);
				} else effets.Glisser(false, placeAvant);

				if (sTeleporter.changed && sTeleporter.current && manip.Tenu() < 0) {
					NkVec3f dest;
					if (manip.Teleportation(rayon, dest)) {
						// La tête (centre des deux yeux) arrive au-dessus du point visé ; sa hauteur ne change pas.
						worldOffset.x = dest.x - centre.x;
						worldOffset.z = dest.z - centre.z;
						teteAvant = centre + worldOffset; // un saut n'est pas une marche : ni mur traversé, ni bruit de pas
						effets.Teleportation(teteAvant);
					}
				}
			}
		}

		// Ce qu'on voit des objets rejoint en douceur leur place exacte (D26).
		vue.MettreAJour(objets, kNbMeubles, manip.Tenu(), math::NkClamp(dernierePeriodeMs * 0.001f, 0.f, 0.1f));

		// Le trajet suit les meubles : recalculé quand un objet a bougé, au plus 7 fois par seconde (~4 ms par calcul).
		if (voirTrajet || nuit) {
			bool bouge = !cheminAJour;
			for (int i = 0; i < kNbMeubles && !bouge; ++i)
				bouge = objets[i].x != objetsVus[i].x || objets[i].z != objetsVus[i].z || objets[i].quarts != objetsVus[i].quarts || objets[i].support != objetsVus[i].support;
			const uint64 maintenant = MaintenantNs();
			if (bouge && (!cheminAJour || maintenant - dernierCalcul > 140000000ull)) {
				chemin.Calculer(objets, kNbMeubles, iLit, chambreTrajet);
				for (int i = 0; i < kNbMeubles; ++i) objetsVus[i] = objets[i];
				cheminAJour = true;
				dernierCalcul = maintenant;
			}
		}
		const NkVec3f ampoule = iVeilleuse >= 0 ? NkVec3f(vue[iVeilleuse].x, vue[iVeilleuse].y + 0.33f, vue[iVeilleuse].z) : NkVec3f(0.f, 1.f, 0.f);

		if (frameState.shouldRender && haveViews && rMain->BeginFrame()) {
			NkICommandBuffer *cmd = rMain->GetCmd();
			for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
				if (!stereo && e == 1) continue;
				uint32 imageIndex = 0;
				eyeSwapchains[e]->AcquireImage(imageIndex);
				NkRenderer *r = rEye[e];
				NkRender3D *r3d = r->GetRender3D();
				r->FlushGraphRebuilds();
				r3d->ResetFrame();
				if (auto *mc = r->GetMaterialCollection()) mc->Upload();

				NkSceneContext sctx;
				sctx.camera = CameraFromXrView(views[e], worldOffset);
				vpOeil[e] = sctx.camera.GetViewProj();
				sctx.time = float32(frameIdx) / 72.f;
				// Ambiance : la lumière renvoyée par les murs clairs, légèrement chaude (pas d'illumination globale).
				r3d->SetIBLStrength(nuit ? 0.025f : 0.20f); // de jour, peu d'ambiance blanche : des couleurs moins délavées
				r->SetBackgroundColor(nuit ? NkVec4f(0.006f, 0.009f, 0.022f, 1.f) : NkVec4f(0.50f, 0.67f, 0.88f, 1.f)); // le ciel
				r3d->SetIBLColor({ 1.0f, 0.95f, 0.88f });
				if (nuit) rendu::AjouterNuit(sctx, ampoule);
				else rendu::AjouterLumieres(sctx, cotes, true);

				r3d->BeginScene(sctx);
				rendu::ChoisirOeil(int(e)); // les matériaux et le parquet de CET œil
				SoumettreChambre(r3d, r->GetMeshSystem());
				if (decor) rendu::SoumettreDecor(r3d, r->GetMeshSystem(), cotes);
				for (int i = 0; i < kNbMeubles; ++i) {
					if (!meubleOk[i]) continue;
					const Meuble &m = kMeubles[i];
					const interaction::Pose &o = vue[i]; // ce qu'on voit : la place actuelle, rejointe en douceur
					const float rad = o.degres * 0.0174532925f;
					const float rayon = 0.5f * math::NkSqrt(m.taille[0] * m.taille[0] + m.taille[2] * m.taille[2]);

					NkDrawCall3D dc;
					dc.mesh = meubleMesh[i][e];
					dc.transform = NkMat4f::Translate(NkVec3f(o.x, o.y, o.z)) * NkMat4f::RotationY(NkAngle::FromRad(rad)) * NkMat4f::Scale(meubleEchelle[i]);
					dc.aabb = { { o.x - rayon, o.y, o.z - rayon }, { o.x + rayon, o.y + m.taille[1], o.z + rayon } };
					// Retour visuel : visé = contour doré ; tenu = contour et teinte verte ; place refusée = rouge.
					const bool tenu = (i == manip.Tenu()), vise = (i == manip.Vise());
					const NkVec3f vers = (tenu && manip.Refuse()) ? NkVec3f(0.95f, 0.15f, 0.10f) : NkVec3f(0.25f, 0.90f, 0.35f);
					const float melange = tenu ? 0.30f : 0.f;
					for (int p = 0; p < m.nbParties; ++p) {
						dc.subMeshIdx = (uint32)p;       // une partie du meuble à la fois
						dc.tint = m.couleurs[p] * (1.f - melange) + vers * melange;
						dc.metallic = 0.f; dc.clearcoat = 0.f; dc.subsurface = 0.f;
						rendu::AppliquerMatiere(dc, m.matieres[p]);
						dc.castShadow = !(nuit && i == iVeilleuse);          // l'ampoule est DANS la lampe : elle ne se cache pas elle-même
						if (nuit && i == iVeilleuse && p == 1) rendu::PoserLueur(dc, rendu::Lueur::AbatJour);
						r3d->Submit(dc);
						if (tenu || vise) r3d->SubmitSelection(dc, true); // silhouette détourée (passe de sélection du moteur)
					}
				}
				if (voirTrajet) DessinerTrajet(r3d, r->GetMeshSystem(), chemin, objets, kNbMeubles);
				// Le rayon de la main et le point visé.
				if (mainOk) {
					const NkVec3f couleurRayon = manip.Tenu() >= 0 ? NkVec3f(0.25f, 0.90f, 0.35f) : NkVec3f(0.20f, 0.70f, 1.00f);
					Baguette(r3d, r->GetMeshSystem(), mainDroite, worldOffset, manip.LongueurRayon(), couleurRayon, nuit);
					if (manip.Touche())
						Boite(r3d, r->GetMeshSystem(), manip.PointVise(), { 0.03f, 0.03f, 0.03f }, couleurRayon, false);
				}
				if (auto *graph = r->GetRenderGraph()) graph->Execute(cmd);
				eyeSwapchains[e]->ReleaseImage();
			}

			// Composition côte à côte + HUD.
			NkOverlayRenderer *overlay = rMain->GetOverlay();
			NkRender2D *r2d = rMain->GetRender2D();
			if (overlay && r2d) {
				overlay->BeginOverlay(cmd, W, H);
				// OpenGL stocke une cible hors-ecran de BAS en HAUT : sans correction, la scene s'affiche a l'envers.
				// On echange donc les bornes de V (comme le fait NkRender2D::DrawOffscreen dans le moteur recent).
				const bool basHaut = (device->GetApi() == NkGraphicsApi::NK_GFX_API_OPENGL);
				const NkRectF uvOeil = basHaut ? NkRectF{ 0.f, 1.f, 1.f, -1.f } : NkRectF{ 0.f, 0.f, 1.f, 1.f };
				r2d->DrawImage(eyeTargets[0]->GetColorResult(), { 0.f, 0.f, float32(W) * 0.5f, float32(H) }, uvOeil);
				r2d->DrawImage(eyeTargets[1]->GetColorResult(), { float32(W) * 0.5f, 0.f, float32(W) * 0.5f, float32(H) }, uvOeil);
				r2d->FillRect({ float32(W) * 0.5f - 1.f, 0.f, 2.f, float32(H) }, { 0.f, 0.f, 0.f, 1.f });
				// Le panneau lisible dans l'espace (module panneau/), projete avec la matrice de chaque oeil.
				float hauteurPanneauPx = 0.f;
				const float taillePolicePx = !voirPanneau ? 0.f : panneau::Dessiner(rMain, vpOeil[0], 0.f, float32(W) * 0.5f,
															 float32(H), &hauteurPanneauPx);
				if (voirPanneau) panneau::Dessiner(rMain, vpOeil[1], float32(W) * 0.5f, float32(W) * 0.5f, float32(H));
				if (!mesurePanneauEcrite && taillePolicePx > 0.f && hauteurPanneauPx > 0.f) {
					const NkVec3f centrePanneau(panneau::kCentreX, panneau::kCentreY, panneau::kCentreZ);
					const NkVec3f teteMonde = views[0].position + worldOffset;
					const NkVec3f delta = centrePanneau - teteMonde;
					const float distance = math::NkSqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
					const float hauteurNominaleMetres = panneau::kHauteur * taillePolicePx / hauteurPanneauPx;
					logger.Infof("[Panneau] dimensions %.2f x %.2f m ; distance initiale %.2f m ; "
								 "police nominale %.1f px (hauteur equivalente %.1f cm sur le panneau).\n",
								 panneau::kLargeur, panneau::kHauteur, distance, taillePolicePx,
								 hauteurNominaleMetres * 100.f);
					mesurePanneauEcrite = true;
				}
				char ligne[160];
				snprintf(ligne, sizeof(ligne), "Ecart des yeux : %.1f mm (PgUp/PgDn)", ipd * 1000.f);
				overlay->DrawText({ 12.f, 20.f }, ligne);
				const float32 bas = float32(H) - 255.f; // etat de la chambre en bas de la fenetre : le panneau couvrait ces lignes
				snprintf(ligne, sizeof(ligne), "Chambre %.2f x %.2f x %.2f m",
						 piece::kLargeur, piece::kLongueur, piece::kHauteur);
				overlay->DrawText({ 12.f, 40.f }, ligne);
				snprintf(ligne, sizeof(ligne), "Image : periode %.2f ms | travail %.2f ms | mesures %d/%d",
						 dernierePeriodeMs, dernierTravailMs, gN, kEchantillons);
				overlay->DrawText({ 12.f, 60.f }, ligne);
				snprintf(ligne, sizeof(ligne), "Source sonore : %s",
						 dernierCoteSon > 0 ? "droite" : (dernierCoteSon < 0 ? "gauche" : "centre"));
				overlay->DrawText({ 12.f, bas + 140.f }, ligne);
				char nom[32] = "rien";
				if (manip.Vise() >= 0) NomMeuble(kMeubles[manip.Vise()].fichier, nom, sizeof(nom));
				if (manip.Tenu() >= 0) {
					const interaction::Objet &o = objets[manip.Tenu()];
					snprintf(ligne, sizeof(ligne), "Tenu : %s en (%.2f ; %.2f) m, %.0f deg%s", nom, o.x, o.z,
							 interaction::RotationDegres(o), manip.Refuse() ? " | place prise" : "");
				} else {
					snprintf(ligne, sizeof(ligne), "Vise : %s", nom);
				}
				overlay->DrawText({ 12.f, 80.f }, ligne);
				overlay->DrawText({ 12.f, 100.f }, "Clic droit maintenu : saisir | Fleches haut/bas : eloigner/rapprocher | J/L : tourner");
				overlay->DrawText({ 12.f, 120.f }, "Teleportation : clic gauche | R : depart | F5 : sauvegarder | F9 : recharger");
				snprintf(ligne, sizeof(ligne), "Amenagement %d%s", amenagements.Actif(), amenagements.Modifie() ? " - modifie, non garde (F5)" : "");
				overlay->DrawText({ 12.f, bas + 160.f }, ligne);
				overlay->DrawText({ 12.f, bas + 180.f }, amenagements.Message());
				if (voirTrajet || nuit) {
					char texte[256];
					int c = chemin.Passe()
						? snprintf(texte, sizeof(texte), "Trajet lit-porte : %.2f m au plus etroit (%s) | obstacles bas :", chemin.Largeur(),
								   chemin.Largeur() >= trajet::kConfortable - trajet::kPas ? "large" : (chemin.Largeur() >= trajet::kSerre ? "serre" : "tres serre"))
						: snprintf(texte, sizeof(texte), "Trajet lit-porte : BOUCHE (moins de %.2f m) | obstacles bas :", trajet::kPassageMin);
					for (int i = 0; i < kNbMeubles; ++i) {
						if (!chemin.Obstacle(i) || c > 200) continue;
						char o[32];
						NomMeuble(kMeubles[i].fichier, o, sizeof(o));
						c += snprintf(texte + c, sizeof(texte) - size_t(c), " %s", o);
					}
					if (!chemin.NombreObstacles()) snprintf(texte + c, sizeof(texte) - size_t(c), " aucun");
					overlay->DrawText({ 12.f, bas + 200.f }, texte);
				}
				if (nuit) { // pas de signe pour cent : DrawText le prendrait pour un format
					snprintf(ligne, sizeof(ligne), "Nuit : %.0f sur 100 du trajet eclaire par la veilleuse (a moins de 2 m, rien devant)",
							 100.f * chemin.Eclaire(ampoule, objets, kNbMeubles));
					overlay->DrawText({ 12.f, bas + 220.f }, ligne);
				}
				overlay->DrawText({ 12.f, bas + 240.f }, "F4 : exercice | R : chambre reelle | T : trajet | N : nuit | P : panneau");
				overlay->EndOverlay();
			}
			rMain->Present();
			rMain->EndFrame();
		}

		// EndFrame TOUJOURS soumis : la boucle reste synchronisée.
		nkxr::NkXrLayerProjection proj;
		proj.space = nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE;
		for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
			proj.views[e].pose.position = views[e].position;
			proj.views[e].pose.orientation = views[e].orientation;
			proj.views[e].fov = views[e].fov;
			proj.views[e].swapchain = eyeSwapchains[e];
			proj.views[e].imageIndex = eyeSwapchains[e]->GetLastReleasedIndex();
		}
		nkxr::NkXrFrameEndInfo endInfo;
		endInfo.displayTime = frameState.predictedDisplayTime;
		endInfo.projection = haveViews ? &proj : nullptr;
		xrSession->EndFrame(endInfo);
		const uint64 tFin = MaintenantNs();

		// ── Mesure ───────────────────────────────────────────────────────────────
		dernierTravailMs = float32(double(tFin - tApresAttente) * 1e-6);
		if (dernierDebut != 0) dernierePeriodeMs = float32(double(tDebut - dernierDebut) * 1e-6);
		dernierDebut = tDebut;
		if (frameState.shouldRender && frameIdx > uint64(kEchauffement) && gN < kEchantillons && dernierePeriodeMs > 0.f) {
			gPeriode[gN] = double(dernierePeriodeMs);
			gTravail[gN] = double(dernierTravailMs);
			++gN;
		}
		if (gN == kEchantillons && !rapportEcrit) {
			rapportEcrit = true;
			EcrireRapport(xrInfo.systemName, eyeW, eyeH, xrDesc.simulator.displayHz, stereo, readback, gpuInfo);
			if (mesurePuisQuitter) running = false;
		}
	}

	// ── 6) Fermeture propre, dans le sens inverse de l'ouverture ─────────────────
	effets.Arreter();   // avant sonTable, qui ferme le moteur audio
	sonTable.Arreter();
	device->WaitIdle();
	rendu::LibererMateriaux(); // avant les renderers qui portent leurs instances
	for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
		if (eyeSwapchains[e]) xrSession->DestroySwapchain(eyeSwapchains[e]);
		NkRenderer::Destroy(rEye[e]);
		rMain->DestroyOffscreen(eyeTargets[e]);
	}
	nkxr::NkXrSession::Destroy(xrSession);
	NkRenderer::Destroy(rMain);
	NkDeviceFactory::Destroy(device);
	window.Close();
	logger.Info("[ChambreVR] Termine proprement.");
	return 0;
}