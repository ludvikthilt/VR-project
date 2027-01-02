#include "trajet/Trajet.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <utility>

using interaction::DemiEmprise;
using interaction::Objet;
using interaction::Vec3;

namespace trajet {

	namespace {
		float DistanceRect(float x, float z, float cx, float cz, float hx, float hz) {
			const float dx = std::max(std::fabs(x - cx) - hx, 0.f), dz = std::max(std::fabs(z - cz) - hz, 0.f);
			return std::sqrt(dx * dx + dz * dz);
		}
		bool Haut(const Objet &o) { return !o.petit && !o.bas && o.largeur > 0.f; }

		// Distance au mur : la porte est une ouverture, seuls ses montants comptent.
		float DistanceMurs(float x, float z, const Chambre &c) {
			const float hx = c.largeur * 0.5f, hz = c.longueur * 0.5f;
			float d = std::min({ hx - x, x + hx, z + hz });
			const float g = c.porteCentreX - c.porteLargeur * 0.5f, dr = c.porteCentreX + c.porteLargeur * 0.5f;
			if (x > g && x < dr) {
				const float bord = std::min(x - g, dr - x);
				return std::min(d, std::sqrt(bord * bord + (hz - z) * (hz - z)));
			}
			return std::min(d, hz - z);
		}

		// Le segment a-b (a : la lampe) coupe-t-il la boîte d'un meuble ? Une lampe posée sur un meuble n'est pas cachée par son
		// dossier ou sa tête de lit : la boîte s'arrête alors à la surface de pose.
		bool Coupe(const Vec3 &a, const Vec3 &b, const Objet &o) {
			float hx, hz;
			DemiEmprise(o, o.quarts, hx, hz);
			const bool dessus = o.dessus > 0.f && a.y >= o.dessus && std::fabs(a.x - o.x) <= hx && std::fabs(a.z - o.z) <= hz;
			const float p[3] = { a.x, a.y, a.z }, d[3] = { b.x - a.x, b.y - a.y, b.z - a.z };
			const float lo[3] = { o.x - hx, 0.f, o.z - hz }, hi[3] = { o.x + hx, dessus ? o.dessus : o.hauteur, o.z + hz };
			float t0 = 0.f, t1 = 1.f;
			for (int k = 0; k < 3; ++k) {
				if (std::fabs(d[k]) < 1e-9f) { if (p[k] <= lo[k] || p[k] >= hi[k]) return false; continue; }
				float u = (lo[k] - p[k]) / d[k], v = (hi[k] - p[k]) / d[k];
				if (u > v) std::swap(u, v);
				t0 = std::max(t0, u); t1 = std::min(t1, v);
				if (t0 >= t1) return false;
			}
			return true;
		}
	} // namespace

	int Trajet::NombreObstacles() const {
		int k = 0;
		for (bool b : mObstacle) k += b;
		return k;
	}

	bool Trajet::Calculer(const Objet *objets, int n, int lit, const Chambre &c) {
		mPasse = false; mLargeur = 0.f; mPoints.clear();
		std::fill(mObstacle, mObstacle + kMax, false);
		if (lit < 0 || lit >= n || n > kMax) return false;

		const float hx = c.largeur * 0.5f, hz = c.longueur * 0.5f;
		const int nx = int(c.largeur / kPas + 0.5f) + 1, nz = int(c.longueur / kPas + 0.5f) + 1, total = nx * nz;
		auto X = [&](int k) { return -hx + float(k % nx) * kPas; };
		auto Z = [&](int k) { return -hz + float(k / nx) * kPas; };
		auto Case = [&](float x, float z) {
			const int i = std::clamp(int((x + hx) / kPas + 0.5f), 0, nx - 1), j = std::clamp(int((z + hz) / kPas + 0.5f), 0, nz - 1);
			return j * nx + i;
		};
		// Distance aux murs et aux meubles hauts SAUF le lit : celui-ci dépend du départ (on part contre lui).
		std::vector<float> base(total), libre(total), atteint(total);
		for (int k = 0; k < total; ++k) {
			float d = DistanceMurs(X(k), Z(k), c);
			for (int i = 0; i < n; ++i) {
				if (i == lit || !Haut(objets[i])) continue;
				float ox, oz;
				DemiEmprise(objets[i], objets[i].quarts, ox, oz);
				d = std::min(d, DistanceRect(X(k), Z(k), objets[i].x, objets[i].z, ox, oz));
			}
			base[k] = d;
		}
		float lx, lz;
		DemiEmprise(objets[lit], objets[lit].quarts, lx, lz);
		const int arrivee = Case(c.porteCentreX, hz);
		static const int dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dz[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
		auto Voisin = [&](int k, int v) {
			const int i = k % nx + dx[v], j = k / nx + dz[v];
			return (i < 0 || j < 0 || i >= nx || j >= nz) ? -1 : j * nx + i;
		};

		// Départs : le milieu de chaque long côté du lit ; à défaut, plus près de la tête ou du pied.
		float meilleur = 0.f;
		int depart = -1;
		std::vector<float> retenu;
		for (float decalage : { 0.f, 0.45f, -0.45f }) {
			for (int cote = -1; cote <= 1; cote += 2) {
				float ox = float(cote) * (objets[lit].largeur * 0.5f + kLever), oz = decalage; // repère du lit
				for (int q = 0; q < objets[lit].quarts; ++q) { const float t = ox; ox = oz; oz = -t; }
				const float sx = objets[lit].x + ox, sz = objets[lit].z + oz;
				if (std::fabs(sx) >= hx || std::fabs(sz) >= hz) continue;
				for (int k = 0; k < total; ++k) {
					// Près du départ, le lit d'où l'on se lève ne compte pas comme un passage étroit.
					const float eloignement = std::hypot(X(k) - sx, Z(k) - sz);
					const float auLit = DistanceRect(X(k), Z(k), objets[lit].x, objets[lit].z, lx, lz);
					libre[k] = auLit <= 0.f ? 0.f : std::min(base[k], auLit + std::max(0.55f - eloignement, 0.f));
				}
				// Passage le plus large : on avance toujours par la case la plus dégagée (Dijkstra sur le minimum).
				const int s = Case(sx, sz);
				std::fill(atteint.begin(), atteint.end(), 0.f);
				std::priority_queue<std::pair<float, int>> file;
				atteint[s] = libre[s];
				file.push({ libre[s], s });
				while (!file.empty()) {
					const auto [d, k] = file.top();
					file.pop();
					if (k == arrivee) break;
					if (d < atteint[k]) continue;
					for (int v = 0; v < 8; ++v) {
						const int w = Voisin(k, v);
						if (w < 0) continue;
						const float e = std::min(d, libre[w]);
						if (e > atteint[w]) { atteint[w] = e; file.push({ e, w }); }
					}
				}
				if (atteint[arrivee] > meilleur + 1e-4f) { meilleur = atteint[arrivee]; depart = s; retenu = libre; }
			}
			if (2.f * meilleur >= kPassageMin) break;
		}
		if (depart < 0) return false;
		mLargeur = 2.f * meilleur;
		mPasse = mLargeur >= kPassageMin;

		// Le plus court à cette largeur (à une demi-maille près). Sous la largeur confortable, chaque pas coûte plus cher : on ne
		// rase un meuble ou un montant que si l'on n'a pas le choix.
		const float seuil = meilleur - 0.5f * kPas;
		std::vector<float> cout(total, 1e30f);
		std::vector<int> venu(total, -1);
		std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<std::pair<float, int>>> file;
		cout[depart] = 0.f;
		file.push({ 0.f, depart });
		while (!file.empty()) {
			const auto [d, k] = file.top();
			file.pop();
			if (k == arrivee) break;
			if (d > cout[k]) continue;
			for (int v = 0; v < 8; ++v) {
				const int w = Voisin(k, v);
				if (w < 0 || retenu[w] < seuil || retenu[w] <= 0.f) continue;
				const float e = d + kPas * (v < 4 ? 1.f : 1.41421f) * (1.f + 0.12f / std::max(retenu[w], 0.02f) + 12.f * std::max(0.5f * kConfortable - retenu[w], 0.f));
				if (e < cout[w]) { cout[w] = e; venu[w] = k; file.push({ e, w }); }
			}
		}
		std::vector<int> chemin;
		for (int k = arrivee; k >= 0; k = venu[k]) chemin.push_back(k);
		std::reverse(chemin.begin(), chemin.end());
		if (chemin.front() != depart) { mPasse = false; mLargeur = 0.f; return false; }

		mEtroit = { X(depart), Z(depart), 1e30f };
		for (int k : chemin) mEtroit.largeur = std::min(mEtroit.largeur, 2.f * retenu[k]);
		// À largeur égale (2 cm près), le dernier passage rencontré : la porte plutôt qu'un coin de meuble contourné.
		for (int k : chemin) if (2.f * retenu[k] <= mEtroit.largeur + 0.02f) { mEtroit.x = X(k); mEtroit.z = Z(k); }

		// Un point tous les ~10 cm, moyenné avec ses voisins pour effacer les marches de la grille.
		const int m = int(chemin.size());
		for (int i = 0;; i += 5) {
			const int a = std::min(i, m - 1), r = std::min({ 8, a, m - 1 - a });
			float x = 0.f, z = 0.f;
			for (int k = a - r; k <= a + r; ++k) { x += X(chemin[k]); z += Z(chemin[k]); }
			x /= float(2 * r + 1); z /= float(2 * r + 1);
			mPoints.push_back({ x, z, 2.f * retenu[Case(x, z)] });
			if (a == m - 1) break;
		}

		for (int i = 0; i < n; ++i) {
			const Objet &o = objets[i];
			const bool auSol = o.bas || (o.petit && (o.support < 0 || (o.support < n && objets[o.support].bas)));
			if (!auSol || o.largeur <= 0.f) continue;
			float ox, oz;
			DemiEmprise(o, o.quarts, ox, oz);
			for (const Point &p : mPoints)
				if (DistanceRect(p.x, p.z, o.x, o.z, ox, oz) < kDemiMarche) { mObstacle[i] = true; break; }
		}
		return mPasse;
	}

	float Trajet::Eclaire(const Vec3 &lampe, const Objet *objets, int n) const {
		if (mPoints.empty()) return 0.f;
		int vus = 0;
		for (const Point &p : mPoints) {
			const Vec3 sol(p.x, 0.01f, p.z);
			const float ex = sol.x - lampe.x, ey = sol.y - lampe.y, ez = sol.z - lampe.z;
			bool ok = ex * ex + ey * ey + ez * ez <= kPorteeVeilleuse * kPorteeVeilleuse;
			for (int i = 0; ok && i < n; ++i) ok = !Haut(objets[i]) || !Coupe(lampe, sol, objets[i]);
			vus += ok;
		}
		return float(vus) / float(mPoints.size());
	}

} // namespace trajet
