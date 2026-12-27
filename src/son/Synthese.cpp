#include "son/Synthese.hpp"

#include <cmath>

using namespace nkentseu;

namespace son {

	namespace {
		constexpr float kPi2 = 6.2831853f;

		// Une resonance amortie : frequence (Hz), amplitude, duree de vie (s).
		struct Mode { float f, a, vie; };

		struct Bruit {
			uint32 g = 0x1234567u;
			float Suivant() { g ^= g << 13; g ^= g >> 17; g ^= g << 5; return float(g & 0xFFFFFFu) / 8388608.f - 1.f; }
		};

		// Le moteur alloue le tampon (il saura le liberer) ; on en remplace le contenu par f(numero d'echantillon, t).
		template <typename F> audio::AudioSample Fabriquer(float duree, F f) {
			audio::AudioSample s = audio::AudioGenerator::GenerateNoise(duree);
			if (!s.IsValid()) return s;
			for (usize i = 0; i < s.frameCount; ++i) {
				float v = f(i, float(i) / float(s.sampleRate));
				v = v > 1.f ? 1.f : (v < -1.f ? -1.f : v);
				for (int32 c = 0; c < s.channels; ++c) s.data[i * usize(s.channels) + usize(c)] = v;
			}
			return s;
		}

		// Contact : resonances + bruit passe-bas (coupure 0..1), attaque de 1 ms, extinction forcee en fin de son (pas de clic).
		template <int N>
		audio::AudioSample Contact(float duree, const Mode (&modes)[N], float bruitAmpl, float bruitVie, float coupure, uint32 graine) {
			Bruit b; b.g = graine;
			float bas = 0.f;
			return Fabriquer(duree, [&](usize, float t) {
				float v = 0.f;
				for (const Mode &m : modes) v += m.a * std::sin(kPi2 * m.f * t) * std::exp(-t / m.vie);
				bas += coupure * (b.Suivant() - bas);
				v += bruitAmpl * bas * std::exp(-t / bruitVie);
				const float attaque = t < 0.001f ? t / 0.001f : 1.f;
				const float reste = duree - t, fin = reste < 0.01f ? reste / 0.01f : 1.f;
				return v * attaque * fin;
			});
		}
	} // namespace

	audio::AudioSample BattementReveil(bool tic) {
		const float k = tic ? 1.f : 0.80f; // le « toc » est le meme choc, plus grave
		const Mode m[4] = { { 3150.f * k, 0.30f, 0.006f }, { 4700.f * k, 0.16f, 0.004f }, { 1250.f * k, 0.28f, 0.012f }, { 420.f * k, 0.20f, 0.022f } };
		return Contact(0.12f, m, 0.55f, 0.0025f, 0.75f, tic ? 0x51F3u : 0x9A17u);
	}
	audio::AudioSample PoseBois() {
		const Mode m[4] = { { 88.f, 0.55f, 0.070f }, { 163.f, 0.32f, 0.050f }, { 312.f, 0.16f, 0.030f }, { 640.f, 0.07f, 0.016f } };
		return Contact(0.45f, m, 0.60f, 0.018f, 0.18f, 0x7731u);
	}
	audio::AudioSample PoseDouce() {
		const Mode m[2] = { { 145.f, 0.22f, 0.030f }, { 290.f, 0.08f, 0.018f } };
		return Contact(0.25f, m, 0.85f, 0.030f, 0.10f, 0x2B8Du);
	}
	audio::AudioSample Prise() {
		const Mode m[2] = { { 520.f, 0.14f, 0.014f }, { 980.f, 0.07f, 0.008f } };
		return Contact(0.14f, m, 0.45f, 0.016f, 0.30f, 0x6C21u);
	}
	audio::AudioSample Choc() {
		const Mode m[3] = { { 118.f, 0.55f, 0.045f }, { 205.f, 0.24f, 0.030f }, { 455.f, 0.08f, 0.012f } };
		return Contact(0.30f, m, 0.40f, 0.010f, 0.22f, 0x4E09u);
	}
	audio::AudioSample Pas(bool tapis) {
		if (tapis) {
			const Mode m[1] = { { 74.f, 0.30f, 0.040f } };
			return Contact(0.22f, m, 0.55f, 0.035f, 0.05f, 0x3D55u);
		}
		const Mode m[3] = { { 96.f, 0.42f, 0.045f }, { 230.f, 0.18f, 0.025f }, { 780.f, 0.05f, 0.010f } };
		return Contact(0.28f, m, 0.50f, 0.012f, 0.25f, 0x18E3u);
	}
	audio::AudioSample Frottement() {
		// Boucle de 1 s : le dernier dixieme est fondu dans le premier, la reprise ne s'entend pas.
		constexpr int kFe = audio::AUDIO_DEFAULT_SAMPLE_RATE, kFondu = kFe / 10;
		static float brut[kFe + kFondu];
		Bruit b;
		float bas = 0.f, lent = 0.f;
		for (int i = 0; i < kFe + kFondu; ++i) {
			const float x = b.Suivant();
			bas += 0.09f * (x - bas);
			lent += 0.0012f * (x - lent);                 // irregularite de l'effort
			brut[i] = (bas - 0.6f * lent) * (1.f + 14.f * lent);
		}
		return Fabriquer(1.f, [&](usize i, float) {
			if (i >= usize(kFe)) return 0.f;
			float v = brut[i];
			if (i < usize(kFondu)) { const float k = float(i) / kFondu; v = v * k + brut[kFe + int(i)] * (1.f - k); }
			return 1.6f * v;
		});
	}
	audio::AudioSample Souffle() {
		Bruit b;
		float bas = 0.f, bas2 = 0.f;
		return Fabriquer(0.38f, [&](usize, float t) {
			const float u = t / 0.38f, enveloppe = std::sin(0.5f * kPi2 * u);
			const float coupure = 0.04f + 0.20f * enveloppe;  // le timbre s'ouvre puis se referme
			bas += coupure * (b.Suivant() - bas);
			bas2 += coupure * (bas - bas2);
			return 1.8f * bas2 * enveloppe * enveloppe;
		});
	}

} // namespace son
