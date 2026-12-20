// Panneau.hpp - le panneau lisible dans l'espace (jalon S3).
// Un rectangle de taille reelle ancre dans la piece : on projette ses coins avec la matrice de CHAQUE oeil, donc il
// suit la tete, grandit quand on s'approche et se voit a un endroit different dans chaque oeil. Pas d'occlusion.
#pragma once

#include "NKMath/NKMath.h"
#include "NKRenderer/NkRenderer.h"

namespace panneau {

	// Centre du panneau (repere de la piece, en metres) et taille reelle.
	void Placer(float x, float y, float z, float largeur, float hauteur);

	// Remplace le texte. Le tableau doit rester valide (tableau statique) ; la police integree n'a pas d'accents garantis.
	void DefinirLignes(const char *const *lignes, int nombre);

	// Dessine le panneau pour UN oeil : 'vueProjection' est la matrice vue-projection de cet oeil, (x0, largeurOeil,
	// hauteurOeil) est la zone de l'ecran occupee par cet oeil. A appeler pendant l'overlay, apres l'image des yeux.
	void Dessiner(nkentseu::renderer::NkRenderer *renderer, const nkentseu::math::NkMat4f &vueProjection,
				  float x0, float largeurOeil, float hauteurOeil);

} // namespace panneau
