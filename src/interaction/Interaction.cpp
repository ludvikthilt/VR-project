#include "interaction/Interaction.hpp"

namespace interaction {

	namespace {
		constexpr float kEps = 1e-3f; // 1 mm : un meuble colle a un mur ou a un autre meuble reste « libre »

		float Abs(float v) { return v < 0.f ? -v : v; }

		// Rayon contre boite alignee sur les axes (methode des « dalles »). Rend la distance d'entree.
		bool RayonBoite(const Rayon &r, const Vec3 &bmin, const Vec3 &bmax, float &t) {
			float tmin = 0.f, tmax = 1e30f;
			const float o[3] = { r.origine.x, r.origine.y, r.origine.z };
			const float d[3] = { r.direction.x, r.direction.y, r.direction.z };
			const float lo[3] = { bmin.x, bmin.y, bmin.z };
			const float hi[3] = { bmax.x, bmax.y, bmax.z };
			for (int a = 0; a < 3; ++a) {
				if (Abs(d[a]) < 1e-8f) {
					if (o[a] < lo[a] || o[a] > hi[a]) return false; // parallele et dehors
					continue;
				}
				float t1 = (lo[a] - o[a]) / d[a];
				float t2 = (hi[a] - o[a]) / d[a];
				if (t1 > t2) { const float s = t1; t1 = t2; t2 = s; }
				if (t1 > tmin) tmin = t1;
				if (t2 < tmax) tmax = t2;
				if (tmin > tmax) return false;
			}
			t = tmin;
			return true;
		}

		// Direction horizontale (x, z) normee du rayon ; faux s'il est presque vertical.
		bool DirectionSol(const Rayon &r, float &fx, float &fz) {
			const float n = nkentseu::math::NkSqrt(r.direction.x * r.direction.x + r.direction.z * r.direction.z);
			if (n < 0.05f) return false;
			fx = r.direction.x / n;
			fz = r.direction.z / n;
			return true;
		}
	} // namespace

	float RotationDegres(const Objet &o) { return 90.f * float(o.quarts); }

	void DemiEmprise(const Objet &o, int quarts, float &hx, float &hz) {
		// Un quart de tour impair echange la largeur (X) et la profondeur (Z).
		const bool echange = (quarts & 1) != 0;
		hx = 0.5f * (echange ? o.profondeur : o.largeur);
		hz = 0.5f * (echange ? o.largeur : o.profondeur);
	}

	int Viser(const Objet *objets, int n, const Rayon &r, float portee, float &distance) {
		int meilleur = -1;
		distance = portee;
		for (int i = 0; i < n; ++i) {
			float hx, hz;
			DemiEmprise(objets[i], objets[i].quarts, hx, hz);
			// Un tapis de 1 cm se vise mal : sa boite de visee fait au moins 3 cm de haut.
			const float h = objets[i].hauteur < 0.03f ? 0.03f : objets[i].hauteur;
			const float y = objets[i].y;
			float t;
			if (RayonBoite(r, Vec3(objets[i].x - hx, y, objets[i].z - hz), Vec3(objets[i].x + hx, y + h, objets[i].z + hz), t) &&
				t < distance) {
				distance = t;
				meilleur = i;
			}
		}
		return meilleur;
	}

	bool ViserSol(const Rayon &r, float portee, Vec3 &point, float &distance) {
		if (r.direction.y > -1e-3f || r.origine.y <= 0.f) return false; // le rayon ne descend pas
		const float t = -r.origine.y / r.direction.y;
		if (t > portee) return false;
		distance = t;
		point = r.origine + r.direction * t;
		point.y = 0.f;
		return true;
	}

	namespace {
		bool DansZones(const Zone *z, int n, float x, float y) {
			for (int i = 0; i < n; ++i)
				if (x >= z[i].x0 && x <= z[i].x1 && y >= z[i].z0 && y <= z[i].z1) return true;
			return false;
		}
		// De combien le corps est enfoncé dans l'emprise d'un meuble (0 s'il est dehors).
		float Enfoncement(const Objet &o, float x, float z) {
			float hx, hz;
			DemiEmprise(o, o.quarts, hx, hz);
			const float dx = hx + kRayonCorps - Abs(x - o.x), dz = hz + kRayonCorps - Abs(z - o.z);
			if (dx <= 0.f || dz <= 0.f) return 0.f;
			return dx < dz ? dx : dz;
		}
	} // namespace

	Vec3 Marcher(const Zone *zones, int nZones, const Objet *objets, int n, int tenu, const Vec3 &avant, const Vec3 &voulu, bool &bloque) {
		bloque = false;
		if (!DansZones(zones, nZones, avant.x, avant.z)) return voulu; // départ hors des zones (pose figée) : on ne retient pas
		auto libre = [&](float ax, float az, float x, float z) {
			if (!DansZones(zones, nZones, x, z)) return false;
			for (int i = 0; i < n; ++i) {
				if (i == tenu || objets[i].bas || objets[i].petit) continue;
				// Déjà contre un meuble (on part au bord du lit) : on peut s'en écarter ou le longer, pas s'y enfoncer.
				if (Enfoncement(objets[i], x, z) > Enfoncement(objets[i], ax, az) + 1e-5f) return false;
			}
			return true;
		};
		const float dx = voulu.x - avant.x, dz = voulu.z - avant.z;
		const float longueur = nkentseu::math::NkSqrt(dx * dx + dz * dz);
		const int pas = 1 + int(longueur / 0.05f);
		Vec3 p = avant;
		p.y = voulu.y;
		for (int k = 0; k < pas; ++k) {
			const float x = p.x + dx / pas, z = p.z + dz / pas;
			if (libre(p.x, p.z, x, z)) { p.x = x; p.z = z; continue; }
			bloque = true;
			if (libre(p.x, p.z, x, p.z)) p.x = x;
			else if (libre(p.x, p.z, p.x, z)) p.z = z;
		}
		return p;
	}

	Manipulateur::Manipulateur(Objet *objets, int n, float largeurPiece, float longueurPiece)
		: mObjets(objets), mN(n < kMaxObjets ? n : kMaxObjets),
		  mDemiLargeur(0.5f * largeurPiece), mDemiLongueur(0.5f * longueurPiece) {
		RecalculerSupports();
		for (int i = 0; i < mN; ++i) mDepart[i] = mObjets[i];
	}

	void Manipulateur::RecalculerSupports() {
		for (int i = 0; i < mN; ++i) if (mObjets[i].petit) Poser(i);
	}

	void Manipulateur::AnnulerSaisie() {
		mTenu = -1;
		mRefus = false;
	}

	void Manipulateur::Poser(int i) {
		Objet &o = mObjets[i];
		o.y = 0.f;
		o.support = -1;
		for (int j = 0; j < mN; ++j) {
			const Objet &s = mObjets[j];
			if (j == i || s.petit || s.dessus <= o.y) continue;
			float hx, hz;
			DemiEmprise(s, s.quarts, hx, hz);
			if (Abs(o.x - s.x) <= hx && Abs(o.z - s.z) <= hz) { o.y = s.dessus; o.support = j; }
		}
	}

	void Manipulateur::Emporter(int i, float dx, float dz, int dq) {
		const Objet &s = mObjets[i];
		for (int j = 0; j < mN; ++j) {
			Objet &o = mObjets[j];
			if (!o.petit || o.support != i) continue;
			// Position relative à l'ANCIEN centre du porteur, tournée de dq quarts de tour autour de Y :
			// (x, z) -> (z, -x) par quart, comme NkMat4f::RotationY.
			float ox = o.x - (s.x - dx), oz = o.z - (s.z - dz);
			for (int q = 0; q < (dq + 4) % 4; ++q) { const float t = ox; ox = oz; oz = -t; }
			o.x = s.x + ox;
			o.z = s.z + oz;
			o.quarts = (o.quarts + dq + 4) % 4;
		}
	}

	void Manipulateur::Reinitialiser() {
		for (int i = 0; i < mN; ++i) mObjets[i] = mDepart[i];
		mTenu = -1;
		mRefus = false;
	}

	bool Manipulateur::DansPiece(int i, float x, float z, int quarts) const {
		float hx, hz;
		DemiEmprise(mObjets[i], quarts, hx, hz);
		return Abs(x) + hx <= mDemiLargeur + kEps && Abs(z) + hz <= mDemiLongueur + kEps;
	}

	bool Manipulateur::Chevauche(int i, float x, float z, int quarts, int j) const {
		if (i == j || mObjets[i].bas || mObjets[j].bas) return false; // un tapis passe sous les meubles
		if (mObjets[i].petit || mObjets[j].petit) return false;       // un petit objet se pose dessus, il ne bloque rien
		float hxi, hzi, hxj, hzj;
		DemiEmprise(mObjets[i], quarts, hxi, hzi);
		DemiEmprise(mObjets[j], mObjets[j].quarts, hxj, hzj);
		return Abs(x - mObjets[j].x) < hxi + hxj - kEps && Abs(z - mObjets[j].z) < hzi + hzj - kEps;
	}

	bool Manipulateur::PlaceLibre(int i, float x, float z, int quarts) const {
		if (!DansPiece(i, x, z, quarts)) return false;
		const Objet &o = mObjets[i];
		for (int j = 0; j < mN; ++j)
			if (Chevauche(i, x, z, quarts, j) && !Chevauche(i, o.x, o.z, o.quarts, j)) return false;
		return true;
	}

	void Manipulateur::Deplacer(int i, float x, float z) {
		Objet &o = mObjets[i];
		const float ax = o.x, az = o.z;
		PlacerSeul(i, x, z);
		if (o.petit) Poser(i);
		else Emporter(i, o.x - ax, o.z - az, 0);
	}

	void Manipulateur::PlacerSeul(int i, float x, float z) {
		Objet &o = mObjets[i];
		// D'abord la place demandee ; sinon on glisse le long de l'obstacle (un seul axe), comme une main
		// qui pousse un meuble contre un mur.
		if (PlaceLibre(i, x, z, o.quarts)) { o.x = x; o.z = z; mRefus = false; return; }
		mRefus = true;
		if (PlaceLibre(i, x, o.z, o.quarts)) { o.x = x; return; }
		if (PlaceLibre(i, o.x, z, o.quarts)) { o.z = z; return; }
	}

	void Manipulateur::MettreAJour(const Rayon &r, bool saisir, int tourner, float pousser, float dt) {
		// 1) Ce que vise le rayon : le meuble le plus proche, sinon le sol.
		float dMeuble = kPortee, dSol = kPortee;
		Vec3 pSol;
		const int vise = Viser(mObjets, mN, r, kPortee, dMeuble);
		const bool sol = ViserSol(r, kPortee, pSol, dSol);
		mVise = (mTenu < 0) ? vise : mTenu;
		if (vise >= 0 && (!sol || dMeuble <= dSol)) { mTouche = true; mLongueur = dMeuble; mPoint = r.origine + r.direction * dMeuble; }
		else if (sol) { mTouche = true; mLongueur = dSol; mPoint = pSol; }
		else { mTouche = false; mLongueur = kPortee; }

		float fx, fz;
		const bool horizontal = DirectionSol(r, fx, fz);

		// 2) Prendre : au premier appui, sur le meuble vise. On retient ou est son centre dans le repere du rayon,
		// pour qu'il ne saute pas au moment de la prise.
		if (saisir && mTenu < 0 && vise >= 0 && horizontal) {
			mTenu = vise;
			const float dx = mObjets[vise].x - r.origine.x, dz = mObjets[vise].z - r.origine.z;
			mAvant = dx * fx + dz * fz;
			mCote = dx * -fz + dz * fx;
			if (mAvant < kDistanceMin) mAvant = kDistanceMin;
			mRefus = false;
		}
		// 3) Poser : au relache. Le meuble reste a la derniere place libre ou il est passe.
		if (!saisir && mTenu >= 0) {
			mTenu = -1;
			mRefus = false;
		}
		if (mTenu < 0) return;

		// 4) Porter : rapprocher / eloigner, tourner d'un quart de tour, suivre le rayon.
		mAvant += pousser * kVitessePousser * dt;
		if (mAvant < kDistanceMin) mAvant = kDistanceMin;
		if (mAvant > kPortee) mAvant = kPortee;

		Objet &o = mObjets[mTenu];
		if (tourner != 0) {
			const int q = (o.quarts + tourner + 4) % 4;
			if (PlaceLibre(mTenu, o.x, o.z, q)) {
				o.quarts = q;
				mRefus = false;
				if (!o.petit) Emporter(mTenu, 0.f, 0.f, tourner); // la lampe tourne avec le chevet
			}
			else mRefus = true;
		}
		if (horizontal)
			Deplacer(mTenu, r.origine.x + fx * mAvant - fz * mCote, r.origine.z + fz * mAvant + fx * mCote);
		mVise = mTenu;
	}

	bool Manipulateur::Teleportation(const Rayon &r, Vec3 &destination) const {
		float dSol, dMeuble;
		Vec3 p;
		if (!ViserSol(r, kPortee, p, dSol)) return false;
		const int devant = Viser(mObjets, mN, r, kPortee, dMeuble);
		if (devant >= 0 && !mObjets[devant].bas && !mObjets[devant].petit && dMeuble < dSol) return false; // un meuble haut cache le sol
		// Dans la piece, a distance des murs.
		const float mx = mDemiLargeur - kMargeTeleport, mz = mDemiLongueur - kMargeTeleport;
		if (Abs(p.x) > mx || Abs(p.z) > mz) return false;
		// Pas a l'interieur d'un meuble haut (on peut se poser sur le tapis).
		for (int j = 0; j < mN; ++j) {
			if (mObjets[j].bas || mObjets[j].petit) continue;
			float hx, hz;
			DemiEmprise(mObjets[j], mObjets[j].quarts, hx, hz);
			if (Abs(p.x - mObjets[j].x) < hx && Abs(p.z - mObjets[j].z) < hz) return false;
		}
		destination = p;
		return true;
	}

} // namespace interaction
