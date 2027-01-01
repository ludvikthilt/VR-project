// Synthese.hpp - fabrique les sons de la chambre par le calcul (aucun fichier audio, donc aucune licence).
// Chaque son est une somme de resonances amorties (le corps de l'objet) et de bruit filtre (le contact).
// A liberer avec audio::AudioLoader::Free.
#pragma once

#include "NKAudio/NkAudio.h"

namespace son {

	nkentseu::audio::AudioSample BattementReveil(bool tic);   // tic / toc : echappement metallique dans un boitier
	nkentseu::audio::AudioSample PoseBois();                  // un meuble repose sur le parquet
	nkentseu::audio::AudioSample PoseDouce();                 // un petit objet ou un tissu qu'on pose
	nkentseu::audio::AudioSample Prise();                     // la main saisit
	nkentseu::audio::AudioSample Frottement();                // un meuble glisse sur le parquet (boucle sans raccord)
	nkentseu::audio::AudioSample Choc();                      // on touche un mur, ou la place est prise
	nkentseu::audio::AudioSample Pas(bool tapis);             // un pas, sonore sur le parquet, etouffe sur le tapis
	nkentseu::audio::AudioSample Souffle();                   // teleportation

} // namespace son
