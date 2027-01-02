// Module Rendu — TETKA Ludovic Thibaud (23P003).
// Ce qui rend la chambre crédible sans changer ses cotes : parquet, plinthes, porte et couloir, appui de fenêtre,
// vitre, murs (soubassement, cimaise, corniche, rideaux, tableau), plafonnier, interrupteur, prise ; le jardin dehors ;
// et l'éclairage (jour par la fenêtre + plafonnier).
// Les cotes viennent de namespace piece (main.cpp, décision D1) : ce module les reçoit, il n'en invente aucune.
#pragma once

#include "NKRenderer/Core/NkSceneContext.h"
#include "rendu/Materiaux.hpp"

namespace nkentseu { namespace renderer { class NkRender3D; class NkMeshSystem; } }

namespace rendu {

	struct Cotes {
		float largeur, longueur, hauteur, epaisseurMur;
		float porteCentreX, porteLargeur, porteHauteur;
		float fenetreLargeur, fenetreHauteur, fenetreAllege;
	};

	// Les surfaces de la pièce, ses détails et l'extérieur. Le dessus du parquet est à y = 0 (le sol mesuré).
	void SoumettreDecor(nkentseu::renderer::NkRender3D *r3d, nkentseu::renderer::NkMeshSystem *meshes, const Cotes &c);

	// Les lumières de la scène : le jour entre par la fenêtre du mur du fond, le plafonnier éclaire du centre.
	void AjouterLumieres(nkentseu::renderer::NkSceneContext &sctx, const Cotes &c, bool plafonnierAllume);

	// La nuit (D28) : tout est éteint, seule la veilleuse éclaire, là où on l'a posée. Elle porte ombre.
	void AjouterNuit(nkentseu::renderer::NkSceneContext &sctx, const nkentseu::math::NkVec3f &veilleuse);

	// Position du plafonnier (centre de la pièce, sous le plafond).
	nkentseu::math::NkVec3f PositionPlafonnier(const Cotes &c);

} // namespace rendu
