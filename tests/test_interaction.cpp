// Tests hors moteur du module interaction : que de la géométrie, ni fenêtre ni casque.
// Compiler et lancer : voir README.md, « Tests ». Code de sortie = nombre d'échecs.
#include "interaction/Interaction.hpp"
#include <cstdio>
using namespace interaction;

static int ko = 0;
#define V(c) do { if (!(c)) { printf("ECHEC l.%d : %s\n", __LINE__, #c); ++ko; } } while (0)

static Vec3 N(Vec3 v) { const float n = nkentseu::math::NkSqrt(v.x * v.x + v.y * v.y + v.z * v.z); return Vec3(v.x / n, v.y / n, v.z / n); }
static Objet O(float x, float z, int q, float l, float h, float p) { Objet o; o.x = x; o.z = z; o.quarts = q; o.largeur = l; o.hauteur = h; o.profondeur = p; return o; }

// La chambre de piece.cpp : armoire, lit, chevet, chaise, tapis.
static void Chambre(Objet *o) {
	o[0] = O(-1.225f, -0.55f, 1, 2.00f, 2.00f, 0.55f);
	o[1] = O(0.75f, 0.60f, 2, 1.50f, 0.95f, 1.90f);
	o[2] = O(-0.22f, 1.35f, 2, 0.40f, 0.55f, 0.40f);
	o[3] = O(0.90f, -1.25f, 0, 0.45f, 0.90f, 0.45f);
	o[4] = O(-0.50f, 0.50f, 1, 1.20f, 0.012f, 0.80f); o[4].bas = true;
}

static void TestSaisie() {
	Objet o[5]; Chambre(o);
	Manipulateur m(o, 5, 3.0f, 3.1f);
	for (int i = 0; i < 5; ++i) V(m.PlaceLibre(i, o[i].x, o[i].z, o[i].quarts));
	Rayon r{ Vec3(0.9f, 1.35f, -0.2f), N(Vec3(0.f, -0.5f, -1.f)) };
	m.MettreAJour(r, false, 0, 0, 0.016f); V(m.Vise() == 3);
	m.MettreAJour(r, true, 0, 0, 0.016f); V(m.Tenu() == 3);
	V(o[3].x > 0.89f && o[3].x < 0.91f && o[3].z > -1.26f && o[3].z < -1.24f);          // pas de saut à la prise
	r.direction = N(Vec3(-0.5f, -0.5f, -1.f));
	for (int k = 0; k < 200; ++k) m.MettreAJour(r, true, 0, 1.f, 0.05f);                // poussée longue
	V(o[3].x < 0.9f && o[3].z - 0.225f >= -1.551f && o[3].x - 0.225f >= -0.951f);       // ni dans le mur, ni dans l'armoire
	m.MettreAJour(r, false, 0, 0, 0.016f); V(m.Tenu() == -1);
	m.Reinitialiser(); V(o[3].x == 0.90f && o[3].quarts == 0);
}

static void TestTeleportation() {
	Objet o[5]; Chambre(o);
	Manipulateur m(o, 5, 3.0f, 3.1f);
	Vec3 d;
	V(m.Teleportation(Rayon{ Vec3(-0.3f, 1.6f, 1.0f), N(Vec3(0.f, -1.6f, -0.8f)) }, d) && d.z > 0.1f && d.z < 0.3f); // sur le tapis
	V(!m.Teleportation(Rayon{ Vec3(-0.2f, 1.6f, 0.6f), N(Vec3(1.f, -1.f, 0.f)) }, d));   // le lit
	V(!m.Teleportation(Rayon{ Vec3(0.f, 1.6f, 0.f), N(Vec3(0.f, 0.05f, -1.f)) }, d));    // en l'air
}

static void TestPetitsObjets() {
	Objet o[3];
	o[0] = O(0.f, 0.f, 0, 0.4f, 0.55f, 0.4f); o[0].dessus = 0.55f;
	o[1] = O(0.05f, 0.05f, 0, 0.24f, 0.42f, 0.24f); o[1].petit = true;
	o[2] = O(1.f, 1.f, 0, 0.16f, 0.035f, 0.22f); o[2].petit = true;
	Manipulateur m(o, 3, 3.0f, 3.1f);
	V(o[1].y > 0.549f && o[1].support == 0 && o[2].y == 0.f && o[2].support == -1);
	Rayon r{ Vec3(1.f, 0.3f, 0.f), N(Vec3(-1.f, 0.f, 0.f)) };
	m.MettreAJour(r, false, 0, 0, 0.016f); m.MettreAJour(r, true, 0, 0, 0.016f); V(m.Tenu() == 0);
	r.origine.x = 0.5f; m.MettreAJour(r, true, 0, 0, 0.016f);
	V(o[0].x < -0.45f && o[1].x - o[0].x > 0.049f && o[1].x - o[0].x < 0.051f);          // la lampe suit le chevet
	m.MettreAJour(r, true, 1, 0, 0.016f);
	V(o[0].quarts == 1 && o[1].quarts == 1 && o[1].z - o[0].z < -0.049f);                // et tourne avec lui
}

static void TestMarche() {
	const float r = kRayonCorps;
	const Zone z[3] = { { -1.5f + r, 1.5f - r, -1.55f + r, 1.55f - r }, { -1.5f + r, -0.7f - r, 1.55f - r - .01f, 1.75f + r + .01f }, { -2.7f + r, 1.5f - r, 1.75f + r, 2.95f - r } };
	Objet o[6]; Chambre(o);
	o[5] = O(-0.5f, -0.8f, 0, 0.2f, 0.1f, 0.2f); o[5].petit = true;
	bool b; Vec3 p;
	auto va = [&](float ax, float az, float bx, float bz, int tenu) { p = Marcher(z, 3, o, 6, tenu, Vec3(ax, 1.6f, az), Vec3(bx, 1.6f, bz), b); };
	va(.3f, -1.f, .3f, -9.f, -1);     V(b && p.z >= -1.351f);              // mur du fond, même très vite
	va(.3f, -.6f, 9.f, -.6f, -1);     V(b && p.x <= 1.301f);               // mur de droite
	va(.2f, -1.2f, .4f, -1.6f, -1);   V(b && p.x > .3f && p.z >= -1.351f); // glisse le long du mur
	va(-.4f, -1.f, -.4f, .9f, -1);    V(!b && p.z > .89f);                 // le tapis et le petit objet ne bloquent pas
	va(-.4f, -.5f, -1.3f, -.5f, -1);  V(b && p.x >= -.76f);                // l'armoire
	va(-.4f, -.5f, -1.2f, -.5f, 0);   V(!b && p.x < -1.19f);               // ... sauf si on la porte
	va(0.f, .65f, .8f, .65f, -1);     V(b && p.x < .02f);                  // départ au bord du lit : pas dedans
	va(0.f, .65f, -.4f, .65f, -1);    V(!b && p.x < -.39f);                // on s'en écarte
	va(-1.1f, 1.f, -1.1f, 2.4f, -1);  V(!b && p.z > 2.39f);                // par la porte
	va(-.65f, 1.f, -.65f, 2.4f, -1);  V(b && p.z <= 1.351f);               // à côté de la porte : le mur
	va(0.f, 2.3f, 0.f, 0.f, -1);      V(b && p.z >= 1.949f);               // depuis le couloir : le mur
	va(0.f, 2.3f, 0.f, 9.f, -1);      V(b && p.z <= 2.751f);               // fond du couloir
}

static void TestPorter() {
	Objet o[5]; Chambre(o);
	Manipulateur m(o, 5, 3.0f, 3.1f);
	// Viser plus bas rapproche la chaise, plus haut l'éloigne ; aucun saut à la prise.
	Rayon r{ Vec3(0.9f, 1.35f, 0.9f), N(Vec3(0.f, -0.45f, -1.f)) };
	o[1].x = -0.3f; o[1].z = 0.2f; o[0].x = -1.225f;      // le lit écarté, pour laisser la place devant
	o[3].x = 0.9f; o[3].z = -0.9f;
	m.MettreAJour(r, false, 0, 0, 0.016f); V(m.Vise() == 3);
	m.MettreAJour(r, true, 0, 0, 0.016f); const float z0 = o[3].z; V(z0 > -0.901f && z0 < -0.899f);
	r.direction = N(Vec3(0.f, -0.65f, -1.f)); m.MettreAJour(r, true, 0, 0, 0.016f); const float z1 = o[3].z; V(z1 > z0 + 0.2f);
	r.direction = N(Vec3(0.f, -0.45f, -1.f)); m.MettreAJour(r, true, 0, 0, 0.016f); V(o[3].z > z0 - 0.01f && o[3].z < z0 + 0.01f); // on revient
	// Un geste vif ne fait pas passer la chaise de l'autre côté du lit.
	Objet p[2]; p[0] = O(0.f, 0.f, 0, 0.5f, 0.5f, 3.0f); p[1] = O(1.f, 0.f, 0, 0.4f, 0.9f, 0.4f);
	Manipulateur n(p, 2, 3.0f, 3.1f);
	Rayon s{ Vec3(1.f, 0.3f, 1.2f), N(Vec3(0.f, 0.f, -1.f)) };
	n.MettreAJour(s, false, 0, 0, 0.016f); n.MettreAJour(s, true, 0, 0, 0.016f); V(n.Tenu() == 1);
	s.origine.x = -1.f; n.MettreAJour(s, true, 0, 0, 0.016f); V(p[1].x >= 0.449f && n.Refuse());
}

static void TestAffichage() {
	Objet o[2]; o[0] = O(0.f, 0.f, 0, 0.4f, 0.55f, 0.4f); o[0].dessus = 0.55f;
	o[1] = O(0.1f, 0.f, 0, 0.1f, 0.1f, 0.1f); o[1].petit = true; o[1].y = 0.55f; o[1].support = 0;
	Affichage a; a.MettreAJour(o, 2, -1, 0.016f);
	V(a[0].x == 0.f && a[1].y == 0.55f);                                                   // rien ne bouge au départ
	o[0].x = 1.f; o[1].x = 1.1f; a.MettreAJour(o, 2, 0, 0.016f);
	V(a[0].x > 0.05f && a[0].x < 0.5f);                                                    // en chemin, pas d'un coup
	V(a[1].x - a[0].x > 0.099f && a[1].x - a[0].x < 0.101f);                               // la lampe ne glisse pas sur le chevet
	float avant = a[0].x; bool depasse = false;
	for (int k = 0; k < 90; ++k) { a.MettreAJour(o, 2, 0, 0.016f); depasse = depasse || a[0].x < avant - 1e-5f || a[0].x > 1.0001f; avant = a[0].x; }
	V(!depasse && a[0].x > 0.999f);                                                        // arrive, sans rebond
	o[0].quarts = 3; o[1].quarts = 3; o[1].x = 1.f; o[1].z = 0.1f;                          // -90 degrés : par le plus court
	for (int k = 0; k < 4; ++k) {
		a.MettreAJour(o, 2, 0, 0.016f);
		const float dx = a[1].x - a[0].x, dz = a[1].z - a[0].z, d = nkentseu::math::NkSqrt(dx * dx + dz * dz);
		V(d > 0.099f && d < 0.101f);                                                       // elle tourne avec lui, à la même distance
	}
	V(a[0].degres > 270.f && a[0].degres < 361.f);
	a.MettreAJour(o, 2, 1, 1.f); for (int k = 0; k < 60; ++k) a.MettreAJour(o, 2, 1, 0.016f);
	V(a[1].y > 0.55f + Affichage::kSoulever - 0.002f);                                     // porté : soulevé
}

int main() {
	TestSaisie(); TestTeleportation(); TestPetitsObjets(); TestMarche(); TestPorter(); TestAffichage();
	printf(ko ? "%d ECHEC(S)\n" : "interaction : tout passe\n", ko);
	return ko;
}
