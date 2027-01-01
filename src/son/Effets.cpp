#include "son/Effets.hpp"
#include "son/Synthese.hpp"

#include "NKTime/NkChrono.h"

using namespace nkentseu;

namespace son {

	void Effets::Demarrer() {
		if (mActif) return;
		mPrise = son::Prise();
		mPoseBois = PoseBois();
		mPoseDouce = PoseDouce();
		mChoc = son::Choc();
		mPas = Pas(false);
		mPasTapis = Pas(true);
		mFrottement = Frottement();
		mSouffle = Souffle();
		mActif = true;
	}

	void Effets::Arreter() {
		if (!mActif) return;
		mActif = false;
		audio::AudioEngine::Instance().StopAll(); // aucune voix ne doit lire un tampon libere
		for (audio::AudioSample *s : { &mPrise, &mPoseBois, &mPoseDouce, &mChoc, &mPas, &mPasTapis, &mFrottement, &mSouffle })
			if (s->IsValid()) audio::AudioLoader::Free(*s);
	}

	void Effets::Jouer(const audio::AudioSample &s, const Vec3 &ou, float volume, float hauteur) {
		if (!mActif || !s.IsValid()) return;
		audio::VoiceParams v;
		v.volume = volume;
		v.pitch = hauteur;
		v.source3d.positional = true;
		v.source3d.position[0] = ou.x;
		v.source3d.position[1] = ou.y;
		v.source3d.position[2] = ou.z;
		v.source3d.minDistance = 0.8f;
		v.source3d.maxDistance = 8.f;
		audio::AudioEngine::Instance().Play(s, v);
	}

	void Effets::Prise(const Vec3 &ou) { Jouer(mPrise, ou, 0.7f); }
	void Effets::Pose(const Vec3 &ou, bool petit) { Jouer(petit ? mPoseDouce : mPoseBois, ou, petit ? 0.8f : 0.9f); }
	void Effets::Teleportation(const Vec3 &ou) { mDepuisPas = 0.f; Jouer(mSouffle, ou, 0.5f); }

	void Effets::Choc(const Vec3 &ou) {
		// On reste souvent appuye contre un mur : au plus un choc toutes les 0,5 s.
		const unsigned long long t = (unsigned long long)NkChrono::Now().nanoseconds;
		if (t - mDernierChoc < 500000000ull) return;
		mDernierChoc = t;
		Jouer(mChoc, ou, 0.6f);
	}

	void Effets::Marcher(const Vec3 &pieds, float distance, bool surTapis) {
		mDepuisPas += distance;
		if (mDepuisPas < 0.65f) return;
		mDepuisPas = 0.f;
		const float variation[4] = { 1.00f, 0.94f, 1.05f, 0.97f }; // deux pas de suite ne sonnent pas pareil
		Jouer(surTapis ? mPasTapis : mPas, pieds, 0.45f, variation[mNumeroPas++ % 4]);
	}

	void Effets::Glisser(bool glisse, const Vec3 &ou) {
		if (!mActif || !mFrottement.IsValid()) return;
		audio::AudioEngine &moteur = audio::AudioEngine::Instance();
		if (glisse) {
			mImagesSansGlisser = 0;
			if (!mGlisseEnCours) {
				audio::VoiceParams v;
				v.volume = 0.5f;
				v.looping = true;
				v.fadeInTime = 0.05f;
				v.source3d.positional = true;
				v.source3d.position[0] = ou.x;
				v.source3d.position[1] = ou.y;
				v.source3d.position[2] = ou.z;
				v.source3d.minDistance = 0.8f;
				v.source3d.maxDistance = 8.f;
				mGlisse = moteur.Play(mFrottement, v);
				mGlisseEnCours = true;
			}
		} else if (mGlisseEnCours && ++mImagesSansGlisser > 4) { // une main qui hesite une image ne coupe pas le son
			moteur.Stop(mGlisse, 0.12f);
			mGlisseEnCours = false;
		}
	}

} // namespace son
