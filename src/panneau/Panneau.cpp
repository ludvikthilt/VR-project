#include "panneau/Panneau.hpp"

#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#ifdef DrawText
#undef DrawText // Win32 definit DrawText en macro (collision avec le moteur de texte)
#endif

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace panneau {

	namespace {
		// Valeurs par defaut : un rectangle de 1,10 x 0,60 m devant le depart, a hauteur du regard.
		float gX = kCentreX, gY = kCentreY, gZ = kCentreZ;
		float gLargeur = kLargeur, gHauteur = kHauteur;

		const char *const kLignesParDefaut[] = {
			"CHAMBRE SANS CHUTE",
			"Gardez libre le trajet du lit a la porte.",
			"Clic droit maintenu : saisir un meuble.",
			"Fleches : eloigner / rapprocher. J / L : tourner.",
			"Clic gauche au sol : se teleporter.",
			"ZQSD + souris : marcher et regarder.",
		};
		const char *const *gLignes = kLignesParDefaut;
		int gNombre = int(sizeof(kLignesParDefaut) / sizeof(kLignesParDefaut[0]));

		// Point du monde -> pixel de l'oeil. Faux si le point est derriere l'oeil.
		bool Projeter(const math::NkMat4f &vp, float wx, float wy, float wz, float x0, float vw, float vh, float &sx, float &sy) {
			const NkVec4f c = vp * NkVec4f(wx, wy, wz, 1.f);
			if (c.w < 0.05f) return false;
			sx = x0 + (c.x / c.w * 0.5f + 0.5f) * vw;
			sy = (1.f - (c.y / c.w * 0.5f + 0.5f)) * vh;
			return true;
		}
	} // namespace

	void Placer(float x, float y, float z, float largeur, float hauteur) {
		gX = x; gY = y; gZ = z; gLargeur = largeur; gHauteur = hauteur;
	}

	void DefinirLignes(const char *const *lignes, int nombre) {
		if (lignes && nombre > 0) { gLignes = lignes; gNombre = nombre; }
	}

	float Dessiner(NkRenderer *renderer, const math::NkMat4f &vp, float x0, float largeurOeil,
				   float hauteurOeil, float *hauteurPanneauPixels) {
		if (hauteurPanneauPixels) *hauteurPanneauPixels = 0.f;
		if (!renderer) return 0.f;
		NkTextRenderer *texte = renderer->GetTextRenderer();
		NkRender2D *r2d = renderer->GetRender2D();
		if (!texte || !r2d) return 0.f;

		// Deux coins opposes du panneau, projetes : le rectangle ecran en decoule.
		const float demiL = gLargeur * 0.5f, demiH = gHauteur * 0.5f;
		float ax, ay, bx, by;
		if (!Projeter(vp, gX - demiL, gY + demiH, gZ, x0, largeurOeil, hauteurOeil, ax, ay)) return 0.f;
		if (!Projeter(vp, gX + demiL, gY - demiH, gZ, x0, largeurOeil, hauteurOeil, bx, by)) return 0.f;
		const float gauche = ax < bx ? ax : bx, droite = ax < bx ? bx : ax;
		const float haut = ay < by ? ay : by, bas = ay < by ? by : ay;
		if (gauche < x0 || droite > x0 + largeurOeil || haut < 0.f || bas > hauteurOeil) return 0.f; // doit tenir en entier dans l'oeil
		const float L = droite - gauche, Ht = bas - haut;

		// Taille du texte : une ligne = un pas ; on reduit si la plus longue deborde ; en dessous de 9 px on ne dessine rien.
		const NkFontHandle police = texte->GetDefaultFont();
		const float marge = Ht * 0.08f;
		const float pas = (Ht - 2.f * marge) / float(gNombre);
		float taille = pas * 0.78f;
		float plusLarge = 0.f;
		for (int i = 0; i < gNombre; ++i) {
			const float w = texte->CalcTextWidth(gLignes[i], police, taille);
			if (w > plusLarge) plusLarge = w;
		}
		if (plusLarge > L - 2.f * marge) taille *= (L - 2.f * marge) / plusLarge;
		if (taille < 9.f) return 0.f;

		r2d->FillRect({ gauche, haut, L, Ht }, { 0.04f, 0.06f, 0.10f, 0.88f });
		r2d->DrawRect({ gauche, haut, L, Ht }, { 1.f, 0.85f, 0.20f, 1.f }, 2.f);
		for (int i = 0; i < gNombre; ++i)
			texte->DrawText({ gauche + marge, haut + marge + pas * float(i) + (pas - taille) * 0.5f }, gLignes[i], police, taille, 0xFFFFFFFF);
		if (hauteurPanneauPixels) *hauteurPanneauPixels = Ht;
		return taille;
	}

} // namespace panneau
