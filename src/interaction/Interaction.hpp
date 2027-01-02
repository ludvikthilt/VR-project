// Module Interaction — TETKA Ludovic Thibaud (23P003), jalon S3.
// Viser un meuble, le saisir, le deplacer, le tourner, le poser ; se teleporter au sol.
// Aucune dependance au rendu ni a NKXR : uniquement de la geometrie dans le repere de la piece
// (origine = centre du sol, +Y haut, X = largeur, Z = longueur), en metres.
#pragma once

#include "NKMath/NKMath.h"

namespace interaction {

	using Vec3 = nkentseu::math::NkVec3f;

	// Un objet saisissable, toujours pose au sol. (x, z) = centre du DESSOUS.
	// La rotation se fait par quarts de tour : l'emprise au sol reste un rectangle aligne sur les murs,
	// ce qui garde exacts les tests « dans la piece » et « contre un autre meuble ».
	struct Objet {
		float x = 0.f, z = 0.f;
		int quarts = 0;                                        // rotation autour de Y = quarts * 90 degres (0..3)
		float largeur = 0.f, hauteur = 0.f, profondeur = 0.f;  // X, Y, Z du meuble non tourne
		bool bas = false;                                      // obstacle bas (tapis) : un meuble peut le recouvrir
		float dessus = 0.f;   // hauteur de la surface où l'on pose un petit objet (0 = on n'y pose rien)
		bool petit = false;   // petit objet (lampe, livre, plaid) : posé SUR un meuble ou au sol, sans collision
		float y = 0.f;        // hauteur du dessous (0 au sol ; le dessus du meuble porteur pour un petit objet)
		int support = -1;     // meuble qui porte le petit objet (-1 = le sol) : le petit objet suit ce meuble
	};

	struct Rayon {
		Vec3 origine;
		Vec3 direction; // normee
	};

	float RotationDegres(const Objet &o);
	// Demi-etendues de l'emprise au sol, apres rotation.
	void DemiEmprise(const Objet &o, int quarts, float &hx, float &hz);

	// Le premier objet touche par le rayon (-1 si aucun) et la distance jusqu'au point touche.
	int Viser(const Objet *objets, int n, const Rayon &r, float portee, float &distance);
	// Le point du sol (y = 0) vise, si le rayon descend et l'atteint avant 'portee'.
	bool ViserSol(const Rayon &r, float portee, Vec3 &point, float &distance);

	// Une zone du sol où la tête peut se trouver, DÉJÀ réduite du rayon du corps (murs, montants de porte).
	struct Zone { float x0, x1, z0, z1; };
	constexpr float kRayonCorps = 0.20f; // demi-largeur d'une personne : on s'arrête à 20 cm d'un mur ou d'un meuble

	// Déplacement continu retenu par les murs et les meubles (D22) : avance de 'avant' vers 'voulu' par pas de 5 cm
	// (aucune vitesse ne fait sauter un mur), en glissant le long de l'obstacle. Un tapis ou un petit objet ne bloque
	// pas ; le meuble 'tenu' non plus. Seuls x et z sont traités. 'bloque' : le chemin n'a pas pu être suivi en entier.
	Vec3 Marcher(const Zone *zones, int nZones, const Objet *objets, int n, int tenu, const Vec3 &avant, const Vec3 &voulu, bool &bloque);

	class Manipulateur {
		public:
			static constexpr float kPortee = 6.f;           // longueur du rayon de visee (m)
			static constexpr float kDistanceMin = 0.40f;    // un meuble porte reste au moins a 40 cm de la main
			static constexpr float kVitessePousser = 1.0f;  // m/s pour rapprocher / eloigner le meuble tenu
			static constexpr float kMargeTeleport = 0.25f;  // on n'atterrit pas a moins de 25 cm d'un mur

			Manipulateur(Objet *objets, int n, float largeurPiece, float longueurPiece);

			// Une image.
			//   saisir  : etat (niveau) du bouton de saisie ; appui = prendre, relache = poser
			//   tourner : -1, 0 ou +1, un FRONT (un quart de tour par appui)
			//   pousser : -1..+1, rapproche (<0) ou eloigne (>0) le meuble tenu
			//   dt      : duree de l'image en secondes
			void MettreAJour(const Rayon &r, bool saisir, int tourner, float pousser, float dt);

			// Destination de teleportation visee : un point du sol dans la piece, hors d'un meuble haut.
			bool Teleportation(const Rayon &r, Vec3 &destination) const;

			// Remet chaque objet a la place qu'il avait a la construction.
			void Reinitialiser();
			// Recalcule la hauteur et le support des petits objets après un chargement.
			void RecalculerSupports();
			// Relâche l'objet tenu après un rechargement de l'aménagement.
			void AnnulerSaisie();

			int Vise() const { return mVise; }
			int Tenu() const { return mTenu; }
			bool Refuse() const { return mRefus; }       // la derniere place demandee etait prise : le meuble n'a pas suivi
			bool Touche() const { return mTouche; }       // le rayon touche un meuble ou le sol
			const Vec3 &PointVise() const { return mPoint; }
			float LongueurRayon() const { return mLongueur; }

			// Place libre pour l'objet i en (x, z, quarts) : dans la piece, et sans NOUVEAU chevauchement
			// avec un meuble haut (un chevauchement deja present ne bloque pas, sinon le meuble resterait coince).
			bool PlaceLibre(int i, float x, float z, int quarts) const;

		private:
			bool Chevauche(int i, float x, float z, int quarts, int j) const;
			bool DansPiece(int i, float x, float z, int quarts) const;
			void Deplacer(int i, float x, float z);      // déplace i, puis ce qu'il porte
			void PlacerSeul(int i, float x, float z);    // la place de i : demandée, sinon glissée le long de l'obstacle
			void Poser(int i);                           // petit objet : sur la plus haute surface sous lui, sinon au sol
			void Emporter(int i, float dx, float dz, int dq); // les petits objets posés sur i suivent son déplacement

			static constexpr int kMaxObjets = 32;

			Objet *mObjets;
			int mN;
			float mDemiLargeur, mDemiLongueur;
			Objet mDepart[kMaxObjets];

			int mVise = -1;
			int mTenu = -1;
			bool mRefus = false;
			bool mTouche = false;
			Vec3 mPoint{ 0.f, 0.f, 0.f };
			float mLongueur = kPortee;
			// Le meuble tenu suit la main dans un repere horizontal lie au rayon : 'avant' le long du rayon, 'cote' a sa droite.
			float mAvant = 0.f, mCote = 0.f;
			// Baisser le rayon rapproche l'objet, le lever l'éloigne : 'avant' = mAvantBase + (distance visée - mVisee0), la
			// distance visée étant celle où le rayon coupe le plan horizontal de hauteur mPlan.
			float mAvantBase = 0.f, mVisee0 = 0.f, mPlan = 0.f;
			float DistanceVisee(const Rayon &r) const;
	};

	// Ce qu'on VOIT, séparé de la place exacte (D26) : chaque objet rejoint sa place en douceur, les meubles plus lentement
	// que les petits objets ; un petit objet tenu est soulevé. Les collisions, la pose et la sauvegarde restent sur Objet.
	struct Pose { float x = 0.f, y = 0.f, z = 0.f, degres = 0.f; };

	class Affichage {
		public:
			static constexpr float kSoulever = 0.06f;    // un petit objet porté flotte 6 cm au-dessus de sa surface de pose
			void MettreAJour(const Objet *objets, int n, int tenu, float dt);
			const Pose &operator[](int i) const { return mVue[i]; }

		private:
			static constexpr int kMax = 32;
			Pose mVue[kMax];
			Pose mEcart[kMax];                           // vue - cible, qui s'éteint avec le temps
			int mSupport[kMax];
			bool mPret = false;
	};

} // namespace interaction
