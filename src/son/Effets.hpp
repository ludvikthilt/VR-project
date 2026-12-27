// Effets.hpp - les sons des gestes : saisir, poser, faire glisser, heurter, marcher, se teleporter.
// Le moteur audio est demarre et arrete par SonPlace (Son.hpp) : Demarrer apres lui, Arreter AVANT lui.
#pragma once

#include "NKAudio/NkAudio.h"
#include "NKMath/NKMath.h"

namespace son {

	class Effets {
	public:
		using Vec3 = nkentseu::math::NkVec3f;

		void Demarrer();
		void Arreter();

		void Prise(const Vec3 &ou);
		void Pose(const Vec3 &ou, bool petit);
		void Choc(const Vec3 &ou);
		void Teleportation(const Vec3 &ou);
		// A chaque image : 'distance' marchee depuis la precedente (m) ; un pas tous les 65 cm, etouffe sur le tapis.
		void Marcher(const Vec3 &pieds, float distance, bool surTapis);
		// A chaque image : le meuble tenu glisse-t-il ? Le frottement commence et s'arrete en fondu.
		void Glisser(bool glisse, const Vec3 &ou);

	private:
		void Jouer(const nkentseu::audio::AudioSample &s, const Vec3 &ou, float volume, float hauteur = 1.f);

		bool mActif = false;
		nkentseu::audio::AudioSample mPrise, mPoseBois, mPoseDouce, mChoc, mPas, mPasTapis, mFrottement, mSouffle;
		nkentseu::audio::AudioHandle mGlisse;
		bool mGlisseEnCours = false;
		int mImagesSansGlisser = 0;
		float mDepuisPas = 0.f;
		unsigned int mNumeroPas = 0;
		unsigned long long mDernierChoc = 0;
	};

} // namespace son
