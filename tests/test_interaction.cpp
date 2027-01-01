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

int main() {
	TestSaisie(); TestTeleportation(); TestPetitsObjets(); TestMarche();
	printf(ko ? "%d ECHEC(S)\n" : "interaction : tout passe\n", ko);
	return ko;
}
