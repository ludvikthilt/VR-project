// Module Rendu — TETKA Ludovic Thibaud (23P003).
// Les matières de la chambre : bois, métal, tissu, literie, laine, plâtre. Chacune a ses textures de détail
// (Resources/Textures, produites par generer_textures.py) : grain en niveaux de gris, carte de normales (relief),
// carte ORM (rugosité). La COULEUR reste la teinte du drawcall : le shader fait texture x teinte.
#pragma once

#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu { namespace renderer { class NkRenderer; } }

namespace rendu {

	enum class Matiere { Bois, Metal, Tissu, Literie, Laine, Platre, PapierPeint, Facade, Nombre };
	constexpr Matiere kSansTexture = Matiere::Nombre; // teinte et réglages seuls (le parquet en lames)

	// Charge les textures et crée les matériaux d'un œil (chaque œil a son renderer, donc ses ressources).
	// Rend faux si une texture manque : les drawcalls restent alors sans texture, comme avant.
	bool ChargerMateriaux(nkentseu::renderer::NkRenderer *r, int oeil);
	void LibererMateriaux();

	// L'œil dont on soumet les drawcalls : à appeler avant de remplir la scène de cet œil.
	void ChoisirOeil(int oeil);
	int OeilCourant();

	// Pose la texture de la matière sur le drawcall (dc.material), sans toucher aux réglages.
	void PoserTexture(nkentseu::renderer::NkDrawCall3D &dc, Matiere m);
	// Réglages PBR de la matière (rugosité, métal, diffusion) ET sa texture.
	void AppliquerMatiere(nkentseu::renderer::NkDrawCall3D &dc, Matiere m);

	// Matières qui éclairent d'elles-mêmes : le tracé du trajet (visible aussi la nuit) et l'abat-jour allumé.
	enum class Lueur { Vert, Orange, Rouge, Bleu, AbatJour, Nombre };
	void PoserLueur(nkentseu::renderer::NkDrawCall3D &dc, Lueur l);

} // namespace rendu
