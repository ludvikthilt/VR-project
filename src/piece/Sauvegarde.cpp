#include "piece/Sauvegarde.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace sauvegarde {
	namespace {
		constexpr int kNombreMax = 32;
		constexpr float kMarge = 1e-3f;
		const char *kSignature = "VR_ROOM_SAVE";

		struct Pose {
			float x;
			float z;
			int quarts;
		};

		void DefinirErreur(char *erreur, std::size_t taille, const char *message) {
			if (erreur && taille) std::snprintf(erreur, taille, "%s", message);
		}

		bool Valider(const interaction::Objet *objets, const Pose *poses, int nombre,
					 float largeurPiece, float longueurPiece, char *erreur, std::size_t tailleErreur) {
			if (!objets || !poses || nombre <= 0 || nombre > kNombreMax ||
				!std::isfinite(largeurPiece) || !std::isfinite(longueurPiece) ||
				largeurPiece <= 0.f || longueurPiece <= 0.f) {
				DefinirErreur(erreur, tailleErreur, "dimensions ou nombre d'objets invalides");
				return false;
			}

			for (int i = 0; i < nombre; ++i) {
				if (!std::isfinite(poses[i].x) || !std::isfinite(poses[i].z) ||
					poses[i].quarts < 0 || poses[i].quarts > 3) {
					DefinirErreur(erreur, tailleErreur, "position ou rotation invalide");
					return false;
				}
				float hx, hz;
				interaction::DemiEmprise(objets[i], poses[i].quarts, hx, hz);
				if (std::fabs(poses[i].x) + hx > largeurPiece * 0.5f + kMarge ||
					std::fabs(poses[i].z) + hz > longueurPiece * 0.5f + kMarge) {
					DefinirErreur(erreur, tailleErreur, "un objet depasse les murs de la piece");
					return false;
				}
			}

			for (int i = 0; i < nombre; ++i) {
				if (objets[i].petit || objets[i].bas) continue;
				float hxi, hzi;
				interaction::DemiEmprise(objets[i], poses[i].quarts, hxi, hzi);
				for (int j = i + 1; j < nombre; ++j) {
					if (objets[j].petit || objets[j].bas) continue;
					float hxj, hzj;
					interaction::DemiEmprise(objets[j], poses[j].quarts, hxj, hzj);
					if (std::fabs(poses[i].x - poses[j].x) < hxi + hxj - kMarge &&
						std::fabs(poses[i].z - poses[j].z) < hzi + hzj - kMarge) {
						DefinirErreur(erreur, tailleErreur, "deux meubles hauts se chevauchent");
						return false;
					}
				}
			}
			return true;
		}

		bool EcrireFichier(const char *chemin, const interaction::Objet *objets, int nombre,
						   char *erreur, std::size_t tailleErreur) {
			char temporaire[1024];
			const int n = std::snprintf(temporaire, sizeof(temporaire), "%s.tmp", chemin);
			if (n < 0 || static_cast<std::size_t>(n) >= sizeof(temporaire)) {
				DefinirErreur(erreur, tailleErreur, "chemin de sauvegarde trop long");
				return false;
			}

			FILE *f = std::fopen(temporaire, "wb");
			if (!f) {
				if (erreur && tailleErreur) std::snprintf(erreur, tailleErreur, "ouverture impossible : %s", std::strerror(errno));
				return false;
			}

			bool ok = std::fprintf(f, "%s 1\n%d\n", kSignature, nombre) >= 0;
			for (int i = 0; ok && i < nombre; ++i)
				ok = std::fprintf(f, "%d %.9g %.9g %d\n", i, objets[i].x, objets[i].z, objets[i].quarts) >= 0;
			if (ok) ok = std::fflush(f) == 0;
			if (std::fclose(f) != 0) ok = false;
			if (!ok) {
				const int code = errno;
				std::remove(temporaire);
				if (erreur && tailleErreur) std::snprintf(erreur, tailleErreur, "ecriture impossible : %s", std::strerror(code));
				return false;
			}

#ifdef _WIN32
			if (!MoveFileExA(temporaire, chemin, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
				if (erreur && tailleErreur) std::snprintf(erreur, tailleErreur, "remplacement impossible (Windows %lu)",
														 static_cast<unsigned long>(GetLastError()));
				std::remove(temporaire);
				return false;
			}
#else
			if (std::rename(temporaire, chemin) != 0) {
				const int code = errno;
				std::remove(temporaire);
				if (erreur && tailleErreur) std::snprintf(erreur, tailleErreur, "remplacement impossible : %s", std::strerror(code));
				return false;
			}
#endif
			return true;
		}
	} // namespace

	bool Enregistrer(const char *chemin, const interaction::Objet *objets, int nombre,
					 float largeurPiece, float longueurPiece, char *erreur, std::size_t tailleErreur) {
		if (!chemin || !*chemin || !objets || nombre <= 0 || nombre > kNombreMax) {
			DefinirErreur(erreur, tailleErreur, "chemin ou nombre d'objets invalide");
			return false;
		}
		Pose poses[kNombreMax]{};
		for (int i = 0; i < nombre; ++i) poses[i] = { objets[i].x, objets[i].z, objets[i].quarts };
		if (!Valider(objets, poses, nombre, largeurPiece, longueurPiece, erreur, tailleErreur)) return false;
		if (!EcrireFichier(chemin, objets, nombre, erreur, tailleErreur)) return false;
		return true;
	}

	Resultat Charger(const char *chemin, interaction::Objet *objets, int nombre,
					 float largeurPiece, float longueurPiece, char *erreur, std::size_t tailleErreur) {
		if (!chemin || !*chemin || !objets || nombre <= 0 || nombre > kNombreMax) {
			DefinirErreur(erreur, tailleErreur, "chemin ou nombre d'objets invalide");
			return Resultat::Erreur;
		}

		FILE *f = std::fopen(chemin, "rb");
		if (!f) {
			if (errno == ENOENT) return Resultat::Absente;
			if (erreur && tailleErreur) std::snprintf(erreur, tailleErreur, "lecture impossible : %s", std::strerror(errno));
			return Resultat::Erreur;
		}

		char signature[32]{};
		unsigned int version = 0;
		int nombreFichier = 0;
		bool ok = std::fscanf(f, "%31s %u", signature, &version) == 2 &&
				  std::strcmp(signature, kSignature) == 0 && version == 1 &&
				  std::fscanf(f, "%d", &nombreFichier) == 1 && nombreFichier == nombre;

		Pose poses[kNombreMax]{};
		for (int i = 0; ok && i < nombre; ++i) {
			int index = -1;
			ok = std::fscanf(f, "%d %f %f %d", &index, &poses[i].x, &poses[i].z, &poses[i].quarts) == 4 &&
				 index == i;
		}
		char extra;
		if (ok && std::fscanf(f, " %c", &extra) == 1) ok = false;
		if (std::ferror(f)) ok = false;
		if (std::fclose(f) != 0) ok = false;

		if (!ok) {
			DefinirErreur(erreur, tailleErreur, "format de sauvegarde absent, invalide ou incompatible");
			return Resultat::Erreur;
		}
		if (!Valider(objets, poses, nombre, largeurPiece, longueurPiece, erreur, tailleErreur))
			return Resultat::Erreur;

		for (int i = 0; i < nombre; ++i) {
			objets[i].x = poses[i].x;
			objets[i].z = poses[i].z;
			objets[i].quarts = poses[i].quarts;
		}
		return Resultat::Chargee;
	}
} // namespace sauvegarde
