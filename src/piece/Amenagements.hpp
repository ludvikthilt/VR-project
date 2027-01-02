// Amenagements.hpp - TETKA Ludovic Thibaud (23P003), jalon S5 (D25).
// Trois aménagements gardés côte à côte, pour comparer la chambre avant et après l'avoir réaménagée. L'écriture et la
// validation d'un fichier sont celles de Sauvegarde.hpp (NOUHOUM NZOUPE Siméon) ; ici : lequel est actif, ce qui a changé
// depuis, et ne jamais perdre sans prévenir une disposition qu'on n'a pas gardée.
#pragma once

#include "piece/Sauvegarde.hpp"

namespace sauvegarde {

	class Amenagements {
		public:
			static constexpr int kNombre = 3;

			// 'dossier' reçoit room_state.txt (le n°1, même fichier qu'avant), room_state_2.txt, room_state_3.txt et
			// room_state_actif.txt. 'objets' doit vivre plus longtemps que cet objet.
			Amenagements(const char *dossier, interaction::Objet *objets, int n, float largeurPiece, float longueurPiece);

			// Au lancement : reprend le dernier aménagement utilisé. Vrai si les objets ont bougé.
			bool Demarrer();
			// F5 : garde la disposition actuelle dans l'aménagement actif.
			bool Garder();
			// F9 : relit l'aménagement actif et abandonne les changements. Vrai si les objets ont bougé.
			bool Recharger();
			// F1 à F3 : passe à l'aménagement 'numero' (1 à 3). S'il est vide, la disposition à l'écran reste, prête à y être
			// gardée. S'il y a des changements non gardés, le premier appel prévient, le second confirme. Vrai si les objets ont bougé.
			bool Choisir(int numero);

			bool Modifie() const;                      // la disposition diffère-t-elle de ce qui est gardé ?
			int Actif() const { return mActif; }
			const char *Message() const { return mMessage; }

		private:
			struct Place { float x, z; int quarts; };
			static constexpr int kMax = 32;

			void Chemin(int numero, char *chemin, std::size_t taille) const;
			void Retenir();                            // la disposition actuelle devient la référence de Modifie()
			void NoterActif() const;
			bool Lire(int numero, bool auDemarrage);
			void Dire(const char *format, int numero, const char *detail = "");

			char mDossier[260];
			interaction::Objet *mObjets;
			int mN;
			float mLargeur, mLongueur;
			int mActif = 1;
			int mAConfirmer = 0;                       // aménagement demandé une première fois malgré des changements
			Place mGarde[kMax]{};
			char mMessage[160];
	};

} // namespace sauvegarde
