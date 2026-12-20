// Son.hpp - un son place dans la piece (jalon S3).
// Un tic-tac de reveil, synthetise par le moteur (un « tic » aigu, un « toc » plus grave, une fois par seconde),
// joue depuis un point de la piece. Les oreilles suivent la tete a chaque image.
#pragma once

#include "NKAudio/NkAudio.h"
#include "NKMath/NKMath.h"

namespace son {

	class SonPlace {
	public:
		SonPlace() = default;
		~SonPlace() { Arreter(); }
		SonPlace(const SonPlace &) = delete;
		SonPlace &operator=(const SonPlace &) = delete;

		// Demarre le moteur audio et fabrique les deux notes. Faux si aucune sortie audio : la scene continue sans son.
		bool Demarrer();

		// Arrete les voix, le moteur et libere les notes. Sans effet si le son n'a pas demarre.
		void Arreter();

		// A appeler a chaque image, dans le repere de la scene : oreilles = centre de la tete, devant/haut = orientation
		// de la tete, source = ou se trouve le reveil (il suit le meuble qui le porte).
		void MettreAJour(const nkentseu::math::NkVec3f &oreilles, const nkentseu::math::NkVec3f &devant,
						 const nkentseu::math::NkVec3f &haut, const nkentseu::math::NkVec3f &source);

		bool Actif() const { return mActif; }

	private:
		bool mActif = false;
		bool mProchainTic = true;                 // alterne tic / toc
		unsigned long long mDernier = 0;          // instant du dernier battement, en nanosecondes
		nkentseu::audio::AudioSample mTic, mToc;  // doivent rester valides pendant la lecture
	};

} // namespace son
