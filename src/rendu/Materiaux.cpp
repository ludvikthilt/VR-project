#include "rendu/Materiaux.hpp"

#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKLogger/NkLog.h"

#include <cstdio> // snprintf : chemin des textures

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace rendu {

	namespace {
		constexpr int kNb = int(Matiere::Nombre);
		const char *const kNoms[kNb] = { "bois", "metal", "tissu", "coton", "laine", "platre", "papier", "facade" };

		NkMaterial *gMateriaux[2][kNb] = {};
		NkMaterial *gLueurs[2][int(Lueur::Nombre)] = {};
		int gOeil = 0;

		NkTexHandle Charger(NkRenderer *r, const char *nom, const char *carte, bool srgb) {
			char chemin[128];
			snprintf(chemin, sizeof(chemin), "Resources/Textures/%s_%s.png", nom, carte);
			NkLoadOptions opts;
			opts.srgb = srgb;          // la couleur est en sRGB ; normales et ORM sont des données linéaires
			opts.genMipmaps = true;    // sans mips, le grain scintille à distance
			opts.debugName = chemin;
			return r->GetTextures()->Load(NkString(chemin), opts);
		}
	} // namespace

	bool ChargerMateriaux(NkRenderer *r, int oeil) {
		bool tout = true;
		for (int m = 0; m < kNb; ++m) {
			const NkTexHandle albedo = Charger(r, kNoms[m], "albedo", true);
			const NkTexHandle normal = Charger(r, kNoms[m], "normal", false);
			const NkTexHandle orm = Charger(r, kNoms[m], "orm", false);
			if (!albedo.IsValid() || !normal.IsValid() || !orm.IsValid()) {
				logger.Errorf("[ChambreVR] Textures '%s' introuvables (lancez depuis le dossier VR-project)\n", kNoms[m]);
				tout = false;
				continue;
			}
			NkMaterial *mat = NkMaterial::Create(r->GetMaterials(), "Default_PBR");
			if (!mat || !mat->IsValid()) { tout = false; continue; }
			mat->SetAlbedo({ 1.f, 1.f, 1.f })->SetAlbedoMap(albedo)->SetNormalMap(normal, 1.f)->SetORMMap(orm);
			gMateriaux[oeil][m] = mat;
		}
		const NkVec3f couleurs[int(Lueur::Nombre)] = { { 0.10f, 0.75f, 0.25f }, { 1.00f, 0.45f, 0.05f }, { 0.95f, 0.08f, 0.05f }, { 0.05f, 0.45f, 0.80f }, { 1.00f, 0.50f, 0.18f } };
		for (int l = 0; l < int(Lueur::Nombre); ++l) {
			NkMaterial *mat = NkMaterial::Create(r->GetMaterials(), "Default_PBR");
			if (!mat || !mat->IsValid()) { tout = false; continue; }
			mat->SetEmissiveMap(r->GetTextures()->GetWhite1x1())->SetEmissive(couleurs[l], l == int(Lueur::AbatJour) ? 1.1f : 0.7f);
			gLueurs[oeil][l] = mat;
		}
		return tout;
	}

	void LibererMateriaux() {
		for (int e = 0; e < 2; ++e)
			for (int m = 0; m < kNb; ++m)
				if (gMateriaux[e][m]) NkMaterial::Destroy(gMateriaux[e][m]);
		for (int e = 0; e < 2; ++e)
			for (NkMaterial *&l : gLueurs[e])
				if (l) NkMaterial::Destroy(l);
	}

	void PoserLueur(NkDrawCall3D &dc, Lueur l) {
		if (NkMaterial *mat = gLueurs[gOeil][int(l)]) dc.material = mat->GetInstHandle();
	}

	void ChoisirOeil(int oeil) { gOeil = oeil; }
	int OeilCourant() { return gOeil; }

	void PoserTexture(NkDrawCall3D &dc, Matiere m) {
		if (m == kSansTexture) return;
		if (NkMaterial *mat = gMateriaux[gOeil][int(m)]) dc.material = mat->GetInstHandle();
	}

	void AppliquerMatiere(NkDrawCall3D &dc, Matiere m) {
		switch (m) {
			case Matiere::Bois:    dc.roughness = 0.95f; break; // x ORM.g (~0,85) = 0,8 : plus lisse, le bois reflète l'ambiance et grise (D11)
			case Matiere::Metal:   dc.metallic = 1.f; dc.roughness = 0.45f; break;                                 // laiton brossé
			case Matiere::Tissu:   dc.roughness = 1.00f; dc.subsurface = 0.25f; dc.subsurfaceColor = dc.tint; break;
			case Matiere::Literie: dc.roughness = 1.00f; dc.subsurface = 0.35f; dc.subsurfaceColor = dc.tint; break; // coton
			case Matiere::Laine:   dc.roughness = 1.00f; dc.subsurface = 0.15f; dc.subsurfaceColor = dc.tint; break;
			case Matiere::Platre:  dc.roughness = 0.90f; break;
			case Matiere::PapierPeint: dc.roughness = 1.00f; break; // x ORM : rayures mates et satinées
			case Matiere::Facade:  dc.roughness = 1.00f; break;      // x ORM : vitres lisses, enduit mat
			case Matiere::Nombre:  break;
		}
		PoserTexture(dc, m);
	}

} // namespace rendu
