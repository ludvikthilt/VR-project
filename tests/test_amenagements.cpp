// Tests hors moteur des trois aménagements (D25) et de la touche R après un chargement.
#include "piece/Amenagements.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace interaction;
using sauvegarde::Amenagements;

static int ko = 0;
#define V(c) do { if (!(c)) { printf("ECHEC l.%d : %s\n", __LINE__, #c); ++ko; } } while (0)

static void Depart(Objet *o) {
	o[0] = Objet{}; o[0].x = -1.f; o[0].largeur = o[0].profondeur = 0.5f; o[0].hauteur = 0.5f; o[0].dessus = 0.5f;
	o[1] = Objet{}; o[1].x = 1.f;  o[1].largeur = o[1].profondeur = 0.5f; o[1].hauteur = 0.5f;
	o[2] = Objet{}; o[2].x = -1.f; o[2].largeur = o[2].profondeur = 0.1f; o[2].petit = true;
}
static std::string dossier;
static const char *kFichiers[] = { "/room_state.txt", "/room_state_2.txt", "/room_state_3.txt", "/room_state_actif.txt" };
static void Nettoyer() { for (const char *f : kFichiers) std::remove((dossier + f).c_str()); }

int main(int argc, char **argv) {
	if (argc < 2) { printf("usage : test_amenagements <dossier vide>\n"); return 2; }
	dossier = argv[1];
	Nettoyer();
	Objet o[3]; Depart(o);
	{
		Manipulateur m(o, 3, 4.f, 4.f);
		Amenagements a(dossier.c_str(), o, 3, 4.f, 4.f);
		V(!a.Demarrer() && a.Actif() == 1 && !a.Modifie());      // première fois : rien à recharger
		V(a.Garder());                                           // n°1 = avant réaménagement
		o[0].x = 0.f; o[2].x = 0.f; V(a.Modifie());
		V(!a.Choisir(2) && a.Actif() == 2 && o[0].x == 0.f);     // n°2 vide : la disposition reste à l'écran, rien de perdu
		V(a.Garder() && !a.Modifie());                           // n°2 = après
		V(a.Choisir(1) && o[0].x == -1.f);                       // comparer : retour à l'avant
		V(a.Choisir(2) && o[0].x == 0.f);                        // et à l'après
		o[1].z = 1.f;
		V(!a.Choisir(1) && a.Actif() == 2 && o[1].z == 1.f);     // changement non gardé : on prévient, rien ne bouge
		V(a.Choisir(1) && a.Actif() == 1 && o[1].z == 0.f);      // la même touche confirme
		V(a.Choisir(2)); o[1].z = 1.f; V(a.Recharger() && o[1].z == 0.f);
	}
	{	// Nouveau lancement : on retrouve le dernier aménagement utilisé (le n°2), et R revient à la place D'ORIGINE.
		Depart(o);
		Manipulateur m(o, 3, 4.f, 4.f);
		Amenagements a(dossier.c_str(), o, 3, 4.f, 4.f);
		V(a.Demarrer() && a.Actif() == 2 && o[0].x == 0.f);
		m.RecalculerSupports(); V(o[2].support == 0 && o[2].y == 0.5f);
		m.Reinitialiser(); V(o[0].x == -1.f && o[2].x == -1.f && a.Modifie());
	}
	{	// Fichier abîmé : l'aménagement à l'écran et le numéro actif ne changent pas.
		if (FILE *f = std::fopen((dossier + "/room_state_3.txt").c_str(), "w")) { std::fputs("n'importe quoi", f); std::fclose(f); }
		Depart(o);
		Amenagements a(dossier.c_str(), o, 3, 4.f, 4.f);
		a.Demarrer();
		V(!a.Choisir(3) && a.Actif() == 2 && o[0].x == 0.f);
		V(!a.Choisir(0) && !a.Choisir(4));
	}
	Nettoyer();
	printf(ko ? "%d ECHEC(S)\n" : "amenagements : tout passe\n", ko);
	return ko;
}
