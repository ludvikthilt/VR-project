// Exercice.hpp - la disposition d'exercice (D29, touche F4) : les MÊMES objets que la chambre, rangés de façon à compliquer
// le trajet du lit à la porte. Le lit est au fond, collé à l'armoire : on se lève côté mur de droite, on longe le lit, on
// tourne à son pied, puis on traverse la pièce. Ce n'est pas la chambre mesurée : celle-ci reste la disposition de départ.
#pragma once

#include "interaction/Interaction.hpp"

namespace exercice {

	struct Place { float x, z; int quarts; };

	// Dans l'ordre de kMeubles (piece.cpp) : x, z en mètres, rotation en quarts de tour.
	constexpr Place kPlaces[] = {
		{ -1.225f, -0.55f, 1 },  // armoire : elle ne bouge pas
		{ -0.10f, -0.60f, 0 },   // lit : tête sous la fenêtre ; 85 cm libres à droite, 10 cm à gauche
		{  0.87f, -1.34f, 0 },   // chevet : à la tête du lit, côté où l'on se lève
		{  0.35f,  1.18f, 2 },   // chaise : laissée au milieu, 60 cm entre elle et le pied du lit
		{  1.07f, -0.50f, 1 },   // tapis : descente de lit, on pose le pied dessus
		{  0.87f, -1.39f, 0 },   // lampe, sur le chevet : le lit cache sa lumière à la moitié du trajet
		{ -0.55f,  0.80f, 1 },   // livre : tombé par terre, sur le passage
		{  0.79f,  0.66f, 0 },   // plaid : glissé au sol, au tournant du pied du lit
	};
	constexpr int kNombre = int(sizeof(kPlaces) / sizeof(kPlaces[0]));

	// Après l'appel, recalculer les supports des petits objets (Manipulateur::RecalculerSupports).
	inline void Placer(interaction::Objet *objets, int n) {
		for (int i = 0; i < n && i < kNombre; ++i) {
			objets[i].x = kPlaces[i].x;
			objets[i].z = kPlaces[i].z;
			objets[i].quarts = kPlaces[i].quarts;
		}
	}

} // namespace exercice
