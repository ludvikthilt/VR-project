// Tests hors moteur du trajet lit -> porte (D27).
#include "piece/Exercice.hpp"
#include "trajet/Trajet.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
using namespace interaction;
static int ko = 0;
#define V(c) do { if (!(c)) { printf("ECHEC l.%d : %s\n", __LINE__, #c); ++ko; } } while (0)
static Objet O(float x, float z, int q, float l, float h, float p) { Objet o; o.x = x; o.z = z; o.quarts = q; o.largeur = l; o.hauteur = h; o.profondeur = p; return o; }

int main() {
	const trajet::Chambre c{ 3.0f, 3.1f, -1.1f, 0.8f };
	Objet o[6];
	auto depart = [&] {
		o[0] = O(-1.225f, -0.55f, 1, 2.00f, 2.00f, 0.55f);  // armoire
		o[1] = O(0.75f, 0.60f, 2, 1.50f, 0.95f, 1.90f);     // lit
		o[2] = O(-0.22f, 1.35f, 2, 0.40f, 0.55f, 0.40f); o[2].dessus = 0.55f;  // chevet
		o[3] = O(0.90f, -1.25f, 0, 0.45f, 0.90f, 0.45f);    // chaise
		o[4] = O(-0.50f, 0.50f, 1, 1.20f, 0.012f, 0.80f); o[4].bas = true;     // tapis
		o[5] = O(-0.31f, 1.29f, 0, 0.16f, 0.035f, 0.22f); o[5].petit = true; o[5].support = 2; // livre, sur le chevet
	};
	trajet::Trajet t;
	depart();
	const auto h0 = std::chrono::steady_clock::now();
	V(t.Calculer(o, 6, 1, c));
	const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - h0).count();
	printf("disposition d'origine : %.2f m au plus etroit, en (%.2f ; %.2f), %d points, calcul %.1f ms\n", t.Largeur(), t.Etroit().x, t.Etroit().z, int(t.Points().size()), ms);
	V(std::fabs(t.Largeur() - 0.80f) < 0.03f && t.Etroit().z > 1.4f);                                   // rien ne gêne : c'est la porte (0,80 m)
	V(std::hypot(t.Points().back().x + 1.1f, t.Points().back().z - 1.55f) < 0.03f);
	V(t.Obstacle(4) && !t.Obstacle(5) && t.NombreObstacles() == 1);              // tapis sur le trajet ; livre rangé
	o[4].x = 0.6f; o[4].z = -1.1f; t.Calculer(o, 6, 1, c); V(t.NombreObstacles() == 0);
	o[5].support = -1; o[5].x = -0.9f; o[5].z = 1.1f; t.Calculer(o, 6, 1, c); V(t.Obstacle(5)); // livre tombé devant la porte

	// Un passage connu : la chaise laisse 0,62 m contre le mur de gauche, et le chevet ferme l'autre côté.
	depart();
	o[0] = O(1.0f, -1.27f, 0, 0.9f, 2.0f, 0.55f); o[3] = O(-0.655f, 1.0f, 0, 0.45f, 0.90f, 0.45f); o[2].x = -0.23f; o[2].z = 1.0f;
	t.Calculer(o, 6, 1, c);
	printf("chaise a 0,62 m du mur : %.2f m\n", t.Largeur());
	V(std::fabs(t.Largeur() - 0.62f) < 0.03f && std::fabs(t.Etroit().z - 1.0f) < 0.3f && t.Etroit().x < -0.88f);
	// Bouché : un meuble devant toute la porte.
	depart(); o[3] = O(-1.05f, 1.2f, 0, 0.85f, 0.9f, 0.45f); V(!t.Calculer(o, 6, 1, c) && !t.Passe());

	// La veilleuse : sur le chevet elle voit le trajet ; derrière l'armoire, au fond, non.
	depart(); t.Calculer(o, 6, 1, c);
	const float pres = t.Eclaire(Vec3(-0.15f, 0.88f, 1.40f), o, 6), loin = t.Eclaire(Vec3(1.3f, 0.3f, -1.4f), o, 6);
	printf("eclaire : chevet %.0f %%, fond de la piece %.0f %%\n", 100.f * pres, 100.f * loin);
	V(pres > 0.6f && loin < 0.2f);

	// L'exercice (D29), avec les objets de l'application : long, serré, encombré, mal éclairé... et faisable.
	auto longueur = [&] {
		float l = 0.f;
		for (size_t i = 1; i < t.Points().size(); ++i) l += std::hypot(t.Points()[i].x - t.Points()[i - 1].x, t.Points()[i].z - t.Points()[i - 1].z);
		return l;
	};
	depart(); t.Calculer(o, 6, 1, c);
	const float court = longueur();
	Objet e[exercice::kNombre];
	for (int i = 0; i < 5; ++i) e[i] = o[i];
	e[1].dessus = 0.565f; e[3].dessus = 0.475f; e[4].dessus = 0.012f;
	e[5] = O(0, 0, 0, 0.24f, 0.42f, 0.24f); e[6] = O(0, 0, 0, 0.16f, 0.035f, 0.22f); e[7] = O(0, 0, 0, 1.40f, 0.05f, 0.40f);
	for (int i = 5; i < 8; ++i) e[i].petit = true;
	exercice::Placer(e, exercice::kNombre);
	Manipulateur m(e, exercice::kNombre, c.largeur, c.longueur); // pose les petits objets
	for (int i = 0; i < 5; ++i) V(m.PlaceLibre(i, e[i].x, e[i].z, e[i].quarts));
	for (int i = 0; i < 4; ++i) for (int j = 0; j < i; ++j) {    // aucun meuble dans un autre
		float ax, az, bx, bz; DemiEmprise(e[i], e[i].quarts, ax, az); DemiEmprise(e[j], e[j].quarts, bx, bz);
		V(std::fabs(e[i].x - e[j].x) >= ax + bx - 1e-4f || std::fabs(e[i].z - e[j].z) >= az + bz - 1e-4f);
	}
	auto lampe = [&] { return Vec3(e[5].x, e[5].y + 0.33f, e[5].z); };
	V(t.Calculer(e, 8, 1, c));
	const float nuitAvant = t.Eclaire(lampe(), e, 8);
	printf("exercice : %.2f m de long (origine %.2f), %.2f m au plus etroit en (%.2f ; %.2f), %d obstacles bas, eclaire %.0f %%\n",
		   longueur(), court, t.Largeur(), t.Etroit().x, t.Etroit().z, t.NombreObstacles(), 100.f * nuitAvant);
	V(longueur() > 1.8f * court && t.Points().front().x > 0.8f);   // on part de l'autre côté du lit
	V(t.Largeur() > 0.56f && t.Largeur() < 0.66f);                 // la chaise
	V(std::fabs(t.Etroit().x - 0.35f) < 0.35f && std::fabs(t.Etroit().z - 0.65f) < 0.1f);
	V(t.Obstacle(4) && t.Obstacle(6) && t.Obstacle(7) && t.NombreObstacles() == 3);
	V(nuitAvant < 0.6f);
	// Une solution : le chevet et sa lampe contre le mur de la porte, la chaise dans l'angle du fond, le reste sur ou sous le lit.
	e[2].x = 0.60f; e[2].z = 1.35f; e[5].x = 0.60f; e[5].z = 1.35f; e[3].x = 1.27f; e[3].z = -1.32f; e[6].x = -0.1f; e[6].z = -0.3f; e[7].x = -0.1f; e[7].z = 0.1f;
	e[4].x = -0.1f; e[4].z = -0.6f;
	m.RecalculerSupports();
	V(t.Calculer(e, 8, 1, c));
	printf("exercice resolu : %.2f m, %d obstacle, eclaire %.0f %%\n", t.Largeur(), t.NombreObstacles(), 100.f * t.Eclaire(lampe(), e, 8));
	for (int i = 0; i < 5; ++i) V(m.PlaceLibre(i, e[i].x, e[i].z, e[i].quarts));
	V(t.Largeur() > 0.77f && t.NombreObstacles() == 0 && t.Eclaire(lampe(), e, 8) > 0.75f);
	printf(ko ? "%d ECHEC(S)\n" : "trajet : tout passe\n", ko);
	return ko;
}
