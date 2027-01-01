#pragma once

#include "interaction/Interaction.hpp"

#include <cstddef>

namespace sauvegarde {

	enum class Resultat {
		Chargee,
		Absente,
		Erreur
	};

	bool Enregistrer(const char *chemin, const interaction::Objet *objets, int nombre,
					 float largeurPiece, float longueurPiece, char *erreur, std::size_t tailleErreur);
	Resultat Charger(const char *chemin, interaction::Objet *objets, int nombre,
					 float largeurPiece, float longueurPiece, char *erreur, std::size_t tailleErreur);

} // namespace sauvegarde
