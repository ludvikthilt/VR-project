#include "piece/Amenagements.hpp"

#include <cmath>
#include <cstdio>

namespace sauvegarde {

	Amenagements::Amenagements(const char *dossier, interaction::Objet *objets, int n, float largeurPiece, float longueurPiece)
		: mObjets(objets), mN(n < kMax ? n : kMax), mLargeur(largeurPiece), mLongueur(longueurPiece) {
		std::snprintf(mDossier, sizeof(mDossier), "%s", dossier);
		Dire("F1 F2 F3 : amenagement 1, 2, 3 | F5 : garder | F9 : recharger%s", 0);
		Retenir();
	}

	void Amenagements::Chemin(int numero, char *chemin, std::size_t taille) const {
		if (numero == 1) std::snprintf(chemin, taille, "%s/room_state.txt", mDossier);
		else std::snprintf(chemin, taille, "%s/room_state_%d.txt", mDossier, numero);
	}

	void Amenagements::Dire(const char *format, int numero, const char *detail) {
		if (numero > 0) std::snprintf(mMessage, sizeof(mMessage), format, numero, detail);
		else std::snprintf(mMessage, sizeof(mMessage), format, detail);
	}

	void Amenagements::Retenir() {
		for (int i = 0; i < mN; ++i) mGarde[i] = { mObjets[i].x, mObjets[i].z, mObjets[i].quarts };
		mAConfirmer = 0;
	}

	bool Amenagements::Modifie() const {
		for (int i = 0; i < mN; ++i)
			if (std::fabs(mObjets[i].x - mGarde[i].x) > 1e-3f || std::fabs(mObjets[i].z - mGarde[i].z) > 1e-3f ||
				mObjets[i].quarts != mGarde[i].quarts) return true;
		return false;
	}

	void Amenagements::NoterActif() const {
		char chemin[300];
		std::snprintf(chemin, sizeof(chemin), "%s/room_state_actif.txt", mDossier);
		if (FILE *f = std::fopen(chemin, "w")) { std::fprintf(f, "%d\n", mActif); std::fclose(f); }
	}

	bool Amenagements::Lire(int numero, bool auDemarrage) {
		char chemin[300], erreur[120]{};
		Chemin(numero, chemin, sizeof(chemin));
		const Resultat r = Charger(chemin, mObjets, mN, mLargeur, mLongueur, erreur, sizeof(erreur));
		if (r == Resultat::Chargee) {
			Retenir();
			Dire("Amenagement %d recharge%s", numero);
			return true;
		}
		if (r == Resultat::Erreur) Dire("Amenagement %d illisible : %.90s", numero, erreur);
		else if (!auDemarrage) Dire("Amenagement %d vide : F5 pour y garder cette disposition%s", numero);
		return false;
	}

	bool Amenagements::Demarrer() {
		char chemin[300];
		std::snprintf(chemin, sizeof(chemin), "%s/room_state_actif.txt", mDossier);
		if (FILE *f = std::fopen(chemin, "r")) {
			int numero = 0;
			if (std::fscanf(f, "%d", &numero) == 1 && numero >= 1 && numero <= kNombre) mActif = numero;
			std::fclose(f);
		}
		return Lire(mActif, true);
	}

	bool Amenagements::Garder() {
		char chemin[300], erreur[120]{};
		Chemin(mActif, chemin, sizeof(chemin));
		if (!Enregistrer(chemin, mObjets, mN, mLargeur, mLongueur, erreur, sizeof(erreur))) {
			Dire("Amenagement %d NON garde : %.90s", mActif, erreur);
			return false;
		}
		Retenir();
		NoterActif();
		Dire("Amenagement %d garde%s", mActif);
		return true;
	}

	bool Amenagements::Recharger() {
		mAConfirmer = 0;
		return Lire(mActif, false);
	}

	bool Amenagements::Choisir(int numero) {
		if (numero < 1 || numero > kNombre) return false;
		if (numero == mActif) { mAConfirmer = 0; Dire("Amenagement %d deja a l'ecran%s", numero); return false; }
		char chemin[300];
		Chemin(numero, chemin, sizeof(chemin));
		FILE *f = std::fopen(chemin, "rb");
		const bool existe = f != nullptr;
		if (f) std::fclose(f);
		// Passer à un aménagement vide ne perd rien : la disposition reste à l'écran. Sinon, on prévient une fois.
		if (existe && Modifie() && mAConfirmer != numero) {
			mAConfirmer = numero;
			Dire("Changements non gardes : F5 pour les garder, ou encore F%d pour les abandonner%s", numero);
			return false;
		}
		mAConfirmer = 0;
		const int avant = mActif;
		const bool lu = Lire(numero, false);
		if (existe && !lu) { mActif = avant; return false; } // fichier abîmé : on reste où l'on était
		mActif = numero;
		NoterActif();
		return lu;
	}

} // namespace sauvegarde
