#pragma once
namespace piece {

	// --- Volume intérieur (mur à mur, sol à plafond) ---------------------------
	constexpr float kLargeur   = 3.00f;  
	constexpr float kLongueur  = 3.10f;  
	constexpr float kHauteur   = 3.00f;  
	constexpr float kEpaisseurMur = 0.20f;

	// --- Porte, dans le mur d'entrée (côté +Z) ---------------------------------
	constexpr float kPorteCentreX  = 0.00f; 
	constexpr float kPorteLargeur  = 0.80f; 
	constexpr float kPorteHauteur  = 2.00f;        

	// --- Le mètre virtuel posé dans la scène (preuve visuelle des cotes) ------
	constexpr float kMetreHauteur  = 1.00f;

} // namespace piece
