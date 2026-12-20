#include "son/Son.hpp"

#include "NKLogger/NkLog.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;

namespace son {

	bool SonPlace::Demarrer() {
		if (mActif) return true;
		audio::AudioEngine &moteur = audio::AudioEngine::Instance();
		if (!moteur.Initialize(audio::AudioEngineConfig{})) {
			logger.Error("[Son] Moteur audio non demarre : la scene continue sans son");
			return false;
		}
		mTic = audio::AudioGenerator::GenerateTone(1400.f, 0.05f); // « tic » : note aigue breve
		mToc = audio::AudioGenerator::GenerateTone(900.f, 0.05f);  // « toc » : note plus grave
		mDernier = 0;
		mProchainTic = true;
		mActif = true;
		logger.Infof("[Son] Moteur audio demarre : tic-tac place dans la piece\n");
		return true;
	}

	void SonPlace::Arreter() {
		if (!mActif) return;
		audio::AudioEngine &moteur = audio::AudioEngine::Instance();
		moteur.StopAll();
		moteur.Shutdown();
		if (mTic.IsValid()) audio::AudioLoader::Free(mTic);
		if (mToc.IsValid()) audio::AudioLoader::Free(mToc);
		mActif = false;
	}

	void SonPlace::MettreAJour(const math::NkVec3f &oreilles, const math::NkVec3f &devant,
							   const math::NkVec3f &haut, const math::NkVec3f &source) {
		if (!mActif) return;
		audio::AudioEngine &moteur = audio::AudioEngine::Instance();
		moteur.SetListenerPosition(oreilles.x, oreilles.y, oreilles.z);
		moteur.SetListenerOrientation(devant.x, devant.y, devant.z, haut.x, haut.y, haut.z);

		const unsigned long long maintenant = (unsigned long long)NkChrono::Now().nanoseconds;
		if (maintenant - mDernier < 1000000000ull) return; // un battement par seconde
		mDernier = maintenant;

		audio::VoiceParams voix;
		voix.volume = 1.0f;
		voix.source3d.positional = true;
		voix.source3d.position[0] = source.x;
		voix.source3d.position[1] = source.y;
		voix.source3d.position[2] = source.z;
		voix.source3d.minDistance = 0.3f;
		voix.source3d.maxDistance = 6.0f;
		moteur.Play(mProchainTic ? mTic : mToc, voix);
		mProchainTic = !mProchainTic;
	}

} // namespace son
