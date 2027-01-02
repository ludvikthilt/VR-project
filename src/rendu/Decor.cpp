#include "rendu/Decor.hpp"

#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace rendu {

	namespace {

		// Un matériau = la teinte et les réglages PBR d'une boîte, plus la matière dont elle prend la texture.
		struct Materiau {
			NkVec3f couleur;
			float rugosite = 0.9f;
			float vernis = 0.f;          // clearcoat : le vernis d'un parquet
			float alpha = 1.f;
			bool ombre = true;
			Matiere texture = Matiere::Platre;
		};

		void Soumettre(NkRender3D *r3d, NkDrawCall3D &dc, const Materiau &m) {
			dc.castShadow = m.ombre;
			dc.tint = m.couleur;
			dc.alpha = m.alpha;
			dc.metallic = m.texture == Matiere::Metal ? 1.f : 0.f;
			dc.roughness = m.rugosite;
			dc.clearcoat = m.vernis;
			dc.clearcoatRough = 0.25f;
			if (m.texture == Matiere::Tissu || m.texture == Matiere::Laine) { dc.subsurface = 0.25f; dc.subsurfaceColor = m.couleur; }
			PoserTexture(dc, m.texture);
			r3d->Submit(dc);
		}

		void Boite(NkRender3D *r3d, NkMeshSystem *meshes, NkVec3f c, NkVec3f s, const Materiau &m) {
			NkDrawCall3D dc;
			dc.mesh = meshes->GetCube();
			dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale(s);
			const NkVec3f h{ s.x * 0.5f, s.y * 0.5f, s.z * 0.5f };
			dc.aabb = { { c.x - h.x, c.y - h.y, c.z - h.z }, { c.x + h.x, c.y + h.y, c.z + h.z } };
			Soumettre(r3d, dc, m);
		}

		// Boîte donnée par ses deux coins opposés : plus lisible pour les plinthes et les encadrements.
		void BoiteCoins(NkRender3D *r3d, NkMeshSystem *meshes, NkVec3f a, NkVec3f b, const Materiau &m) {
			Boite(r3d, meshes, (a + b) * 0.5f,
				  { math::NkAbs(b.x - a.x), math::NkAbs(b.y - a.y), math::NkAbs(b.z - a.z) }, m);
		}

		// Un maillage quelconque (cube, sphère, cylindre) placé par une matrice ; 'rayon' borne sa boîte englobante.
		void Forme(NkRender3D *r3d, NkMeshHandle mesh, const NkMat4f &transform, NkVec3f c, float rayon, const Materiau &m) {
			NkDrawCall3D dc;
			dc.mesh = mesh;
			dc.transform = transform;
			dc.aabb = { { c.x - rayon, c.y - rayon, c.z - rayon }, { c.x + rayon, c.y + rayon, c.z + rayon } };
			Soumettre(r3d, dc, m);
		}

		// Bruit déterministe dans [0, 1) : chaque lame de parquet garde sa nuance d'une image à l'autre.
		float Bruit(int a, int b) {
			uint32 h = uint32(a) * 73856093u ^ uint32(b) * 19349663u;
			h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
			return float(h & 0xFFFFu) / 65536.f;
		}

		const Materiau kPlinthe{ { 0.90f, 0.89f, 0.86f }, 0.5f, 0.2f, 1.f, false }; // contre le mur : pas d'ombre utile
		const Materiau kBoiserie{ { 0.93f, 0.92f, 0.89f }, 0.45f, 0.25f, 1.f, false }; // encadrements peints, porte

		// ---- Parquet : lames de 14 cm posées dans la longueur, joints décalés d'une rangée à l'autre ----
		// Une boîte par lame, chacune sa nuance de chêne doré, sans texture : le rendu que la famille préfère (D14).
		void SoumettreParquet(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const float largeurLame = 0.14f, joint = 0.002f, epaisseur = 0.012f;
			const float x0 = -c.largeur * 0.5f, z0 = -c.longueur * 0.5f, z1 = c.longueur * 0.5f;
			const int rangees = int(c.largeur / largeurLame) + 1;
			for (int i = 0; i < rangees; ++i) {
				const float xa = x0 + i * largeurLame;
				const float xb = math::NkMin(xa + largeurLame - joint, c.largeur * 0.5f);
				if (xb <= xa) break;
				// Longueurs de lames entre 0,9 et 1,4 m, point de départ décalé à chaque rangée.
				float z = z0;
				const float premiere = 0.35f + 0.9f * Bruit(i, 0);
				for (int k = 0; z < z1 - 1e-3f; ++k) {
					const float zb = math::NkMin(z + ((k == 0) ? premiere : 0.9f + 0.5f * Bruit(i, k)), z1);
					const float n = 0.86f + 0.22f * Bruit(i * 31 + 7, k);  // nuance de la lame
					const Materiau bois{ { 0.50f * n, 0.33f * n, 0.20f * n }, 0.42f + 0.1f * Bruit(k, i), 0.45f, 1.f, false, kSansTexture }; // à plat : pas d'ombre
					BoiteCoins(r3d, meshes, { xa, -epaisseur, z }, { xb, 0.f, zb - joint }, bois);
					z = zb;
				}
			}
			// Dessous sombre : on le voit dans les joints.
			Boite(r3d, meshes, { 0.f, -epaisseur - 0.04f, 0.f }, { c.largeur + 2.f * c.epaisseurMur, 0.08f, c.longueur + 2.f * c.epaisseurMur },
				  { { 0.24f, 0.16f, 0.10f }, 1.f, 0.f, 1.f, false, kSansTexture });
		}

		// ---- Plinthes de 8 cm sur les quatre murs, interrompues par la porte ----
		void Plinthes(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const float h = 0.08f, ep = 0.015f, W = c.largeur * 0.5f, L = c.longueur * 0.5f;
			BoiteCoins(r3d, meshes, { -W, 0.f, -L }, { -W + ep, h, L }, kPlinthe);           // gauche
			BoiteCoins(r3d, meshes, { W - ep, 0.f, -L }, { W, h, L }, kPlinthe);             // droite
			BoiteCoins(r3d, meshes, { -W, 0.f, -L }, { W, h, -L + ep }, kPlinthe);           // fond
			const float porteD = c.porteCentreX + c.porteLargeur * 0.5f;
			const float porteG = c.porteCentreX - c.porteLargeur * 0.5f;
			BoiteCoins(r3d, meshes, { porteD + 0.07f, 0.f, L - ep }, { W, h, L }, kPlinthe); // entrée, à droite de la porte
			if (porteG - 0.07f > -W) BoiteCoins(r3d, meshes, { -W, 0.f, L - ep }, { porteG - 0.07f, h, L }, kPlinthe);
		}

		// ---- Porte : encadrement côté chambre, battant ouvert vers le couloir, couloir derrière ----
		void Porte(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const float L = c.longueur * 0.5f, e = c.epaisseurMur;
			const float pG = c.porteCentreX - c.porteLargeur * 0.5f, pD = c.porteCentreX + c.porteLargeur * 0.5f;
			const float ph = c.porteHauteur, cad = 0.07f, saillie = 0.015f;
			// Chambranle (côté chambre) : montant droit et traverse. A gauche, la porte touche le mur (pas de place).
			BoiteCoins(r3d, meshes, { pD, 0.f, L - saillie }, { pD + cad, ph + cad, L }, kBoiserie);
			BoiteCoins(r3d, meshes, { math::NkMax(pG - cad, -c.largeur * 0.5f), ph, L - saillie }, { pD, ph + cad, L }, kBoiserie);
			// Ébrasements : l'épaisseur du mur habillée dans l'ouverture.
			BoiteCoins(r3d, meshes, { pD - 0.02f, 0.f, L }, { pD, ph, L + e }, kBoiserie);
			BoiteCoins(r3d, meshes, { pG, ph - 0.02f, L }, { pD, ph, L + e }, kBoiserie);
			// Battant de 4 cm en chêne, gonds du côté droit, ouvert à fond (180°) à plat contre le mur du couloir :
			// ouvert à 90°, il barrait le couloir sur le trajet de nuit vers les toilettes.
			const Materiau chene{ { 0.55f, 0.38f, 0.24f }, 0.9f, 0.f, 1.f, true, Matiere::Bois };
			BoiteCoins(r3d, meshes, { pD, 0.f, L + e }, { pD + c.porteLargeur - 0.02f, ph - 0.01f, L + e + 0.04f }, chene);
			Boite(r3d, meshes, { pD + c.porteLargeur - 0.10f, 1.00f, L + e + 0.06f }, { 0.12f, 0.02f, 0.04f },
				  { { 0.80f, 0.78f, 0.72f }, 0.35f, 0.f, 1.f, true, Matiere::Metal });                        // poignée

			// Couloir de 1,20 m derrière la porte, le long de la chambre : plus de vide noir dans l'ouverture.
			const float zc0 = L + e, zc1 = zc0 + 1.20f, xc0 = -c.largeur * 0.5f - e - 1.0f, xc1 = c.largeur * 0.5f;
			// Le couloir n'a pas de fenêtre : il est éclairé par son plafonnier.
			const Materiau solCouloir{ { 0.52f, 0.48f, 0.42f }, 0.35f, 0.3f };                         // carrelage
			const Materiau murCouloir{ { 0.82f, 0.75f, 0.62f }, 1.f, 0.f, 1.f, true, Matiere::PapierPeint };
			BoiteCoins(r3d, meshes, { xc0, -0.10f, zc0 }, { xc1, 0.f, zc1 }, solCouloir);
			BoiteCoins(r3d, meshes, { xc0 - e, c.hauteur, zc0 - e }, { xc1 + e, c.hauteur + 0.30f, zc1 + e }, { { 0.92f, 0.92f, 0.92f }, 0.95f });
			// Toiture d'un seul tenant au-dessus de la chambre et du couloir : aucun raccord par où le soleil filerait.
			BoiteCoins(r3d, meshes, { xc0 - 1.f, c.hauteur + 0.12f, -c.longueur * 0.5f - e }, { xc1 + 1.f, c.hauteur + 0.60f, zc1 + 1.f },
					   { { 0.5f, 0.5f, 0.5f }, 1.f });
			BoiteCoins(r3d, meshes, { xc0, 0.f, zc1 }, { xc1, c.hauteur, zc1 + e }, murCouloir);           // mur d'en face
			BoiteCoins(r3d, meshes, { xc1, 0.f, zc0 }, { xc1 + e, c.hauteur, zc1 }, murCouloir);           // bout droit
			BoiteCoins(r3d, meshes, { xc0 - e, 0.f, zc0 }, { xc0, c.hauteur, zc1 }, murCouloir);           // bout gauche
			// Les autres pièces en APLAT : deux portes peintes à plat sur le mur d'en face (2 mm, sans relief ni poignée).
			// On ne les ouvre pas ; elles disent seulement que la chambre donne sur un couloir de l'appartement.
			for (float x : { c.porteCentreX, 0.75f }) {
				BoiteCoins(r3d, meshes, { x - 0.46f, 0.f, zc1 - 0.002f }, { x + 0.46f, 2.08f, zc1 }, { { 0.93f, 0.92f, 0.89f }, 0.6f });
				BoiteCoins(r3d, meshes, { x - 0.40f, 0.f, zc1 - 0.004f }, { x + 0.40f, 2.02f, zc1 - 0.002f }, { { 0.86f, 0.84f, 0.80f }, 0.6f });
			}
			Boite(r3d, meshes, { -0.6f, c.hauteur - 0.04f, (zc0 + zc1) * 0.5f }, { 0.26f, 0.08f, 0.26f },
				  { { 1.0f, 0.97f, 0.90f }, 1.f, 0.f, 1.f, false, Matiere::Tissu });                       // plafonnier du couloir
		}

		// ---- Fenêtre : appui intérieur ----
		void Fenetre(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const float zF = -c.longueur * 0.5f, e = c.epaisseurMur;
			const float fl = c.fenetreLargeur, fa = c.fenetreAllege;
			BoiteCoins(r3d, meshes, { -fl * 0.5f - 0.05f, fa - 0.03f, zF - e * 0.5f }, { fl * 0.5f + 0.05f, fa, zF + 0.04f },
					   { { 0.88f, 0.86f, 0.82f }, 0.4f, 0.3f });
		}

		// ---- Le jardin vu par la fenêtre ----------------------------------------------------------------------
		// Pelouse, allée, clôture de bois, haie, trois arbres, la maison d'en face et des collines au loin.
		// Rien dehors ne porte ombre : la carte d'ombres du soleil reste serrée sur la chambre (sinon le jour fuit
		// par les raccords des murs de 20 cm, voir D10).
		void Exterieur(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const float zM = -c.longueur * 0.5f - c.epaisseurMur;   // face extérieure du mur du fond
			const NkMeshHandle cube = meshes->GetCube(), sphere = meshes->GetSphere(), cylindre = meshes->GetCylinder();
			auto dehors = [](NkVec3f col, float r, Matiere t) { return Materiau{ col, r, 0.f, 1.f, false, t }; };

			// Pelouse et allée de dalles qui longe la maison.
			BoiteCoins(r3d, meshes, { -40.f, -0.30f, zM - 40.f }, { 40.f, -0.05f, zM }, dehors({ 0.30f, 0.46f, 0.20f }, 1.f, Matiere::Laine));
			for (int k = 0; k < 8; ++k) {
				const float x = -3.4f + k * 0.85f;
				BoiteCoins(r3d, meshes, { x, -0.06f, zM - 1.25f }, { x + 0.75f, -0.03f, zM - 0.55f },
						   dehors({ 0.62f, 0.60f, 0.56f }, 0.9f, Matiere::Platre));
			}
			// Clôture de bois à 6 m : poteaux tous les 1,2 m et deux lisses.
			const float zC = zM - 6.f;
			const Materiau boisGris = dehors({ 0.56f, 0.47f, 0.37f }, 0.9f, Matiere::Bois);
			for (int k = 0; k <= 15; ++k) BoiteCoins(r3d, meshes, { -9.f + k * 1.2f, -0.05f, zC - 0.04f }, { -8.92f + k * 1.2f, 1.05f, zC + 0.04f }, boisGris);
			BoiteCoins(r3d, meshes, { -9.f, 0.35f, zC - 0.02f }, { 9.f, 0.45f, zC + 0.02f }, boisGris);
			BoiteCoins(r3d, meshes, { -9.f, 0.85f, zC - 0.02f }, { 9.f, 0.95f, zC + 0.02f }, boisGris);
			// Haie derrière la clôture : une suite de boules de feuillage.
			for (int k = 0; k < 14; ++k) {
				const float x = -8.5f + k * 1.3f, h = 1.5f + 0.3f * Bruit(k, 3);
				const NkVec3f p{ x, h * 0.45f, zC - 0.9f };
				Forme(r3d, sphere, NkMat4f::Translate(p) * NkMat4f::Scale(NkVec3f(1.6f, h, 1.2f)), p, 1.f,
					  dehors({ 0.16f + 0.05f * Bruit(k, 1), 0.30f + 0.06f * Bruit(k, 2), 0.13f }, 1.f, Matiere::Laine));
			}
			// Trois arbres : tronc et houppier fait de quatre boules.
			const NkVec3f arbres[3] = { { -3.3f, 0.f, zM - 4.0f }, { 3.0f, 0.f, zM - 7.5f }, { 5.2f, 0.f, zM - 3.2f } };
			for (int a = 0; a < 3; ++a) {
				const NkVec3f t = arbres[a];
				const float h = 2.4f + 0.6f * Bruit(a, 9);
				Forme(r3d, cylindre, NkMat4f::Translate(NkVec3f(t.x, h * 0.5f, t.z)) * NkMat4f::Scale(NkVec3f(0.24f, h, 0.24f)), t, h,
					  dehors({ 0.33f, 0.25f, 0.18f }, 1.f, Matiere::Bois));
				for (int b = 0; b < 4; ++b) {
					const float r = 1.1f + 0.5f * Bruit(a, b);
					const NkVec3f p{ t.x + 0.7f * (Bruit(b, a) - 0.5f), h + 0.3f + 0.5f * Bruit(a + 5, b), t.z + 0.7f * (Bruit(a, b + 7) - 0.5f) };
					Forme(r3d, sphere, NkMat4f::Translate(p) * NkMat4f::Scale(NkVec3f(r * 1.6f, r * 1.4f, r * 1.6f)), p, r,
						  dehors({ 0.20f + 0.06f * Bruit(b, 1), 0.36f + 0.08f * Bruit(b, 2), 0.16f }, 1.f, Matiere::Laine));
				}
			}
			// La maison d'en face, de l'autre côté de la haie : façade crépie, fenêtres, porte, toit de tuiles.
			const float zF = zM - 13.f, x0 = -4.5f, x1 = 3.5f;
			BoiteCoins(r3d, meshes, { x0, -0.05f, zF - 6.f }, { x1, 3.2f, zF }, dehors({ 0.86f, 0.78f, 0.62f }, 0.95f, Matiere::Platre));
			for (int k = 0; k < 4; ++k) {
				const float x = x0 + 0.8f + k * 1.9f;
				if (k == 2) { BoiteCoins(r3d, meshes, { x, 0.f, zF }, { x + 0.95f, 2.1f, zF + 0.05f }, dehors({ 0.42f, 0.26f, 0.18f }, 0.7f, Matiere::Bois)); continue; }
				BoiteCoins(r3d, meshes, { x, 1.0f, zF }, { x + 1.1f, 2.3f, zF + 0.05f }, dehors({ 0.22f, 0.27f, 0.32f }, 0.2f, Matiere::Platre));
				BoiteCoins(r3d, meshes, { x - 0.35f, 1.0f, zF }, { x - 0.05f, 2.3f, zF + 0.07f }, dehors({ 0.35f, 0.47f, 0.40f }, 0.8f, Matiere::Bois)); // volets
				BoiteCoins(r3d, meshes, { x + 1.15f, 1.0f, zF }, { x + 1.45f, 2.3f, zF + 0.07f }, dehors({ 0.35f, 0.47f, 0.40f }, 0.8f, Matiere::Bois));
			}
			const Materiau tuiles = dehors({ 0.55f, 0.27f, 0.18f }, 0.9f, Matiere::Laine);
			for (int s = -1; s <= 1; s += 2) {                                          // deux pans de toit à 35°
				const NkVec3f p{ (x0 + x1) * 0.5f, 3.2f + 1.05f, zF - 3.f + s * 1.55f };
				Forme(r3d, cube, NkMat4f::Translate(p) * NkMat4f::RotationX(NkAngle::FromRad(s * 0.61f)) * NkMat4f::Scale(NkVec3f(x1 - x0 + 0.6f, 0.12f, 3.9f)),
					  p, 4.5f, tuiles);
			}
			// Au loin, un APLAT : une seule bande plate de silhouettes de toits, voilée par la distance, à 40 m.
			// Ce n'est pas un lieu : juste ce qu'on devine à l'horizon depuis une maison en bordure de ville.
			for (int k = 0; k < 12; ++k) {
				const float x0 = -40.f + k * 6.7f, h = 4.f + 5.f * Bruit(k, 50);
				BoiteCoins(r3d, meshes, { x0, -0.05f, zM - 40.f }, { x0 + 6.8f, h, zM - 39.95f },
						   dehors({ 0.66f, 0.72f, 0.80f }, 1.f, Matiere::Facade));
			}
		}

		// ---- Murs : soubassement peint et cimaise, corniche, rideaux, tableau ----
		void Murs(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const float W = c.largeur * 0.5f, L = c.longueur * 0.5f, H = c.hauteur;
			const float hb = 0.80f, ep = 0.003f;                              // soubassement : 80 cm, peinture en surépaisseur de 3 mm
			const Materiau soubassement{ { 0.55f, 0.63f, 0.52f }, 0.85f, 0.f, 1.f, false };   // vert sauge, sous le papier peint crème
			const float xPorte = c.porteCentreX + c.porteLargeur * 0.5f + 0.07f; // après le chambranle
			// Les quatre bandes (gauche, droite, fond, entrée à droite de la porte), puis la cimaise par-dessus.
			const NkVec3f a[4] = { { -W, 0.08f, -L }, { W - ep, 0.08f, -L }, { -W, 0.08f, -L }, { xPorte, 0.08f, L - ep } };
			const NkVec3f b[4] = { { -W + ep, hb, L }, { W, hb, L }, { W, hb, -L + ep }, { W, hb, L } };
			for (int i = 0; i < 4; ++i) {
				BoiteCoins(r3d, meshes, a[i], b[i], soubassement);
				NkVec3f ra = a[i], rb = b[i];
				ra.y = hb; rb.y = hb + 0.035f;
				if (i == 0) rb.x = -W + 0.018f;
				if (i == 1) ra.x = W - 0.018f;
				if (i == 2) rb.z = -L + 0.018f;
				if (i == 3) ra.z = L - 0.018f;
				BoiteCoins(r3d, meshes, ra, rb, kBoiserie);
			}
			// Corniche : deux gradins au raccord du mur et du plafond, sur les quatre murs.
			for (int g = 0; g < 2; ++g) {
				const float d = g == 0 ? 0.045f : 0.025f, hc = g == 0 ? 0.035f : 0.075f;
				const Materiau blanc{ { 0.95f, 0.95f, 0.94f }, 0.8f, 0.f, 1.f, false };
				BoiteCoins(r3d, meshes, { -W, H - hc, -L }, { -W + d, H, L }, blanc);
				BoiteCoins(r3d, meshes, { W - d, H - hc, -L }, { W, H, L }, blanc);
				BoiteCoins(r3d, meshes, { -W, H - hc, -L }, { W, H, -L + d }, blanc);
				BoiteCoins(r3d, meshes, { -W, H - hc, L - d }, { W, H, L }, blanc);
			}
			// Rideaux de lin tirés de chaque côté de la fenêtre, plissés en accordéon, sur une tringle en laiton.
			const float zR = -L + 0.10f, yHaut = c.fenetreAllege + c.fenetreHauteur + 0.18f;
			Boite(r3d, meshes, { 0.f, yHaut + 0.02f, zR }, { c.fenetreLargeur + 0.80f, 0.018f, 0.018f },
				  { { 0.78f, 0.62f, 0.36f }, 0.4f, 0.f, 1.f, true, Matiere::Metal });
			const Materiau lin{ { 0.86f, 0.80f, 0.68f }, 1.f, 0.f, 1.f, true, Matiere::Tissu };
			const int plis = 6;
			const float largeurPli = 0.065f, yBas = c.fenetreAllege - 0.05f;
			for (int cote = -1; cote <= 1; cote += 2) {
				const float x0 = cote * (c.fenetreLargeur * 0.5f + 0.02f);
				for (int i = 0; i < plis; ++i) {
					const NkVec3f p{ x0 + cote * (i + 0.5f) * largeurPli * 0.8f, (yHaut + yBas) * 0.5f, zR + ((i & 1) ? 0.025f : 0.f) };
					Forme(r3d, meshes->GetCube(),
						  NkMat4f::Translate(p) * NkMat4f::RotationY(NkAngle::FromRad(((i & 1) ? 35.f : -35.f) * 0.0174532925f)) *
							  NkMat4f::Scale(NkVec3f(largeurPli, yHaut - yBas, 0.008f)),
						  p, (yHaut - yBas) * 0.5f, lin);
				}
			}
			// Un tableau encadré sur le mur de droite, au-dessus du lit : cadre en bois, passe-partout, paysage.
			const float xT = W - 0.012f, yT = 1.55f, zT = 0.55f;
			Boite(r3d, meshes, { xT, yT, zT }, { 0.024f, 0.50f, 0.66f }, { { 0.36f, 0.24f, 0.15f }, 0.6f, 0.2f, 1.f, true, Matiere::Bois });
			Boite(r3d, meshes, { xT - 0.004f, yT, zT }, { 0.024f, 0.42f, 0.58f }, { { 0.93f, 0.90f, 0.82f }, 0.9f });
			Boite(r3d, meshes, { xT - 0.008f, yT + 0.07f, zT }, { 0.024f, 0.16f, 0.46f }, { { 0.62f, 0.74f, 0.86f }, 0.9f, 0.f, 1.f, true, Matiere::Tissu }); // ciel
			Boite(r3d, meshes, { xT - 0.008f, yT - 0.03f, zT }, { 0.024f, 0.06f, 0.46f }, { { 0.42f, 0.52f, 0.36f }, 0.9f, 0.f, 1.f, true, Matiere::Tissu }); // collines
			Boite(r3d, meshes, { xT - 0.008f, yT - 0.10f, zT }, { 0.024f, 0.08f, 0.46f }, { { 0.74f, 0.66f, 0.38f }, 0.9f, 0.f, 1.f, true, Matiere::Tissu }); // blé
		}

		// ---- Petits équipements : plafonnier, interrupteur près de la porte, prise près du lit ----
		void Equipements(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
			const NkVec3f p = PositionPlafonnier(c);
			const Materiau blanc{ { 0.95f, 0.95f, 0.93f }, 0.5f, 0.f, 1.f, false };
			Boite(r3d, meshes, { p.x, c.hauteur - 0.03f, p.z }, { 0.10f, 0.06f, 0.10f }, blanc);             // patère
			const NkVec3f abatJour{ p.x, c.hauteur - 0.30f, p.z };                                            // juste au-dessus de l'ampoule
			Forme(r3d, meshes->GetCylinder(), NkMat4f::Translate(abatJour) * NkMat4f::Scale(NkVec3f(0.36f, 0.14f, 0.36f)), abatJour, 0.2f,
				  { { 1.0f, 0.97f, 0.90f }, 1.f, 0.f, 0.92f, false, Matiere::Tissu });
			const float L = c.longueur * 0.5f, pD = c.porteCentreX + c.porteLargeur * 0.5f;
			Boite(r3d, meshes, { pD + 0.18f, 1.05f, L - 0.006f }, { 0.08f, 0.08f, 0.012f }, blanc);          // interrupteur
			Boite(r3d, meshes, { pD + 0.18f, 1.05f, L - 0.013f }, { 0.03f, 0.04f, 0.006f }, { { 0.85f, 0.85f, 0.83f }, 0.4f });
			Boite(r3d, meshes, { c.largeur * 0.5f - 0.006f, 0.30f, -0.45f }, { 0.012f, 0.08f, 0.08f }, blanc); // prise, mur droit
		}

	} // namespace

	NkVec3f PositionPlafonnier(const Cotes &c) { return { 0.f, c.hauteur - 0.40f, 0.f }; } // l'ampoule, sous l'abat-jour

	void SoumettreDecor(NkRender3D *r3d, NkMeshSystem *meshes, const Cotes &c) {
		SoumettreParquet(r3d, meshes, c);
		Plinthes(r3d, meshes, c);
		Porte(r3d, meshes, c);
		Fenetre(r3d, meshes, c);
		Murs(r3d, meshes, c);
		Equipements(r3d, meshes, c);
		Exterieur(r3d, meshes, c);
	}

	void AjouterLumieres(NkSceneContext &sctx, const Cotes &c, bool plafonnierAllume) {
		// Le jour : le soleil est DERRIERE la fenêtre du mur du fond (-Z) et entre vers +Z en descendant.
		// Murs et plafond portent ombre : la lumière ne passe que par la fenêtre et dessine sa tache au sol.
		NkLightDesc soleil;
		soleil.type = NkLightType::NK_DIRECTIONAL;
		soleil.direction = { 0.30f, -0.90f, 0.60f }; // soleil haut : la tache de la fenêtre tombe au sol devant elle
		soleil.color = { 1.f, 1.f, 1.f };
		soleil.temperatureK = 5600.f;
		soleil.intensity = 3.0f;
		soleil.castShadow = true;
		soleil.shadowStatic = false;
		sctx.lights.PushBack(soleil);

		// Le plafonnier : ampoule blanc chaud (2700 K) au centre, sous le plafond.
		// Le plafonnier du couloir : sans lui, l'ouverture de la porte serait un trou noir.
		NkLightDesc couloir;
		couloir.type = NkLightType::NK_POINT;
		couloir.position = { -0.6f, c.hauteur - 0.30f, c.longueur * 0.5f + c.epaisseurMur + 0.60f };
		couloir.temperatureK = 2700.f;
		couloir.intensity = 5.f;
		couloir.range = 5.f;
		couloir.castShadow = false;
		sctx.lights.PushBack(couloir);

		if (plafonnierAllume) {
			NkLightDesc lampe;
			lampe.type = NkLightType::NK_POINT;
			lampe.position = PositionPlafonnier(c);
			lampe.color = { 1.f, 1.f, 1.f };
			lampe.temperatureK = 2700.f;
			lampe.intensity = 15.f;
			lampe.range = 8.f;
			lampe.castShadow = false;
			sctx.lights.PushBack(lampe);
		}
	}

	void AjouterNuit(NkSceneContext &sctx, const NkVec3f &veilleuse) {
		NkLightDesc l;
		l.type = NkLightType::NK_POINT;
		l.position = veilleuse;
		l.color = { 1.f, 1.f, 1.f };
		l.temperatureK = 2200.f;
		l.intensity = 9.f;      // réglée à l'image : le sol se lit à 2 m, le reste de la pièce reste sombre
		l.range = 5.f;
		l.castShadow = true;
		sctx.lights.PushBack(l);
	}

} // namespace rendu
