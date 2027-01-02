// Trajet.hpp - le coeur de VR-10 (D27) : le chemin du lit à la porte, sa largeur libre la plus étroite, les obstacles bas
// posés dessus, et la part du chemin que la veilleuse éclaire. Que de la géométrie : ni rendu ni casque, donc testable.
#pragma once

#include "interaction/Interaction.hpp"

#include <vector>

namespace trajet {

	struct Chambre { float largeur, longueur, porteCentreX, porteLargeur; }; // la porte est dans le mur +Z

	// Un point du chemin et la largeur libre à cet endroit (deux fois la distance au mur ou au meuble le plus proche).
	struct Point { float x, z, largeur; };

	constexpr float kPas = 0.02f;             // maille de la recherche : la largeur est juste à 2 cm près
	constexpr float kLever = 0.30f;           // on se lève à 30 cm du bord, au milieu d'un long côté du lit
	constexpr float kPassageMin = 2.f * interaction::kRayonCorps; // en dessous, une personne ne passe plus
	// Seuils CHOISIS par l'équipe pour colorer le chemin ; ce ne sont pas des normes.
	constexpr float kConfortable = 0.80f, kSerre = 0.60f;
	constexpr float kDemiMarche = 0.25f;      // un objet bas à moins de 25 cm du chemin est « sur » le trajet
	constexpr float kPorteeVeilleuse = 2.0f;  // au-delà, on considère le sol mal éclairé

	class Trajet {
		public:
			// Cherche, parmi tous les chemins, celui dont le passage le plus étroit est le plus LARGE ; puis le plus court à
			// largeur égale. 'lit' est l'indice du lit. Faux si une personne ne passe nulle part.
			bool Calculer(const interaction::Objet *objets, int n, int lit, const Chambre &c);

			bool Passe() const { return mPasse; }
			float Largeur() const { return mLargeur; }          // la plus étroite, en mètres (0 : aucun chemin)
			const Point &Etroit() const { return mEtroit; }     // où elle se trouve
			const std::vector<Point> &Points() const { return mPoints; } // un point tous les ~10 cm, du lit à la porte
			bool Obstacle(int i) const { return i >= 0 && i < kMax && mObstacle[i]; } // l'objet i est bas, au sol et sur le trajet
			int NombreObstacles() const;

			// Part du chemin (0 à 1) à moins de kPorteeVeilleuse de la lampe et sans meuble haut entre les deux.
			float Eclaire(const interaction::Vec3 &lampe, const interaction::Objet *objets, int n) const;

		private:
			static constexpr int kMax = 32;
			bool mPasse = false;
			float mLargeur = 0.f;
			Point mEtroit{ 0.f, 0.f, 0.f };
			std::vector<Point> mPoints;
			bool mObstacle[kMax] = {};
	};

} // namespace trajet
