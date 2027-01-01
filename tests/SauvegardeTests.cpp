#include "piece/Sauvegarde.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#ifdef _WIN32
#include <process.h>
#define TEST_PROCESS_ID _getpid
#else
#include <unistd.h>
#define TEST_PROCESS_ID getpid
#endif

namespace {
	bool Egale(float a, float b) { return std::fabs(a - b) < 1e-5f; }

	bool EcrireTexte(const char *chemin, const char *texte) {
		std::ofstream fichier(chemin, std::ios::trunc);
		fichier << texte;
		return fichier.good();
	}
}

int main() {
	const char *dossierTemp = std::getenv("TEMP");
	if (!dossierTemp) dossierTemp = std::getenv("TMPDIR");
	if (!dossierTemp) dossierTemp = ".";
	char chemin[512];
#ifdef _WIN32
	const char *separateur = "\\";
#else
	const char *separateur = "/";
#endif
	if (std::snprintf(chemin, sizeof(chemin), "%s%sVRProjectSaveTest_%u.txt", dossierTemp, separateur,
					  static_cast<unsigned int>(TEST_PROCESS_ID())) >=
		static_cast<int>(sizeof(chemin))) return 1;
	struct Nettoyage {
		const char *chemin;
		~Nettoyage() { std::remove(chemin); }
	} nettoyage{ chemin };
	char erreur[256]{};

	interaction::Objet depart[8]{};
	const float positions[8][3] = {
		{ -1.225f, -0.55f, 2.f }, { 0.75f, 0.60f, 1.5f }, { -0.22f, 1.35f, 0.4f },
		{ 0.90f, -1.25f, 0.45f }, { -0.50f, 0.50f, 1.20f }, { -0.15f, 1.40f, 0.24f },
		{ -0.31f, 1.29f, 0.16f }, { 0.75f, -0.10f, 1.40f }
	};
	const float profondeurs[8] = { 0.55f, 1.90f, 0.40f, 0.45f, 0.80f, 0.24f, 0.22f, 0.40f };
	const int rotations[8] = { 1, 2, 2, 0, 1, 0, 0, 0 };
	for (int i = 0; i < 8; ++i) {
		depart[i].x = positions[i][0];
		depart[i].z = positions[i][1];
		depart[i].quarts = rotations[i];
		depart[i].largeur = positions[i][2];
		depart[i].profondeur = profondeurs[i];
		depart[i].bas = i == 4;
		depart[i].petit = i >= 5;
	}
	if (!sauvegarde::Enregistrer(chemin, depart, 8, 3.f, 3.1f, erreur, sizeof(erreur))) {
		std::fprintf(stderr, "L'amenagement initial n'est pas sauvegardable : %s\n", erreur);
		return 1;
	}

	interaction::Objet objets[3]{};
	objets[0].largeur = objets[0].profondeur = 0.5f;
	objets[1].largeur = objets[1].profondeur = 0.5f;
	objets[2].largeur = objets[2].profondeur = 0.2f;
	objets[2].petit = true;
	objets[0].dessus = 0.7f;
	objets[0].x = -0.5f; objets[0].z = 0.25f; objets[0].quarts = 1;
	objets[1].x = 0.5f; objets[1].z = -0.25f; objets[1].quarts = 2;
	objets[2].x = -0.5f; objets[2].z = 0.25f; objets[2].quarts = 3;

	if (!sauvegarde::Enregistrer(chemin, objets, 3, 4.f, 4.f, erreur, sizeof(erreur))) {
		std::fprintf(stderr, "Enregistrer a echoue : %s\n", erreur);
		return 1;
	}
	for (int i = 0; i < 3; ++i) objets[i] = interaction::Objet{};
	objets[0].largeur = objets[0].profondeur = 0.5f;
	objets[1].largeur = objets[1].profondeur = 0.5f;
	objets[2].largeur = objets[2].profondeur = 0.2f;
	objets[2].petit = true;
	objets[0].dessus = 0.7f;
	if (sauvegarde::Charger(chemin, objets, 3, 4.f, 4.f, erreur, sizeof(erreur)) != sauvegarde::Resultat::Chargee ||
		!Egale(objets[0].x, -0.5f) || !Egale(objets[0].z, 0.25f) || objets[0].quarts != 1 ||
		!Egale(objets[1].x, 0.5f) || !Egale(objets[1].z, -0.25f) || objets[1].quarts != 2 ||
		!Egale(objets[2].x, -0.5f) || !Egale(objets[2].z, 0.25f) || objets[2].quarts != 3) {
		std::fprintf(stderr, "Le cycle sauvegarde/rechargement n'a pas restitue les poses.\n");
		return 1;
	}
	interaction::Manipulateur manip(objets, 3, 4.f, 4.f);
	if (!Egale(objets[2].y, 0.7f) || objets[2].support != 0) {
		std::fprintf(stderr, "Le petit objet recharge n'a pas retrouve son support.\n");
		return 1;
	}

	if (!EcrireTexte(chemin, "VR_ROOM_SAVE 1\n3\n0 4 0 0\n1 0 0 0\n2 0 0 0\n")) return 1;
	const float xAvant = objets[0].x;
	if (sauvegarde::Charger(chemin, objets, 3, 4.f, 4.f, erreur, sizeof(erreur)) != sauvegarde::Resultat::Erreur ||
		!Egale(objets[0].x, xAvant)) {
		std::fprintf(stderr, "Une pose hors piece n'a pas ete rejetee atomiquement.\n");
		return 1;
	}

	if (!EcrireTexte(chemin, "VR_ROOM_SAVE 1\n3\n0 0 0 0\n1 0 0 0\n2 0 0 0\n")) return 1;
	if (sauvegarde::Charger(chemin, objets, 3, 4.f, 4.f, erreur, sizeof(erreur)) != sauvegarde::Resultat::Erreur) {
		std::fprintf(stderr, "Deux meubles qui se chevauchent n'ont pas ete rejetes.\n");
		return 1;
	}

	std::puts("Tests de sauvegarde/rechargement passes.");
	return 0;
}
