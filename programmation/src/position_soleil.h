#pragma once
// Calcul astronomique de la position du soleil (algorithme NOAA).
// Précision ~0.1°, largement suffisante pour orienter des panneaux.
#include <ctime>

struct PositionSoleil {
    double azimut_deg;     // 0 = Nord, 90 = Est, 180 = Sud, 270 = Ouest
    double elevation_deg;  // hauteur au-dessus de l'horizon (< 0 : nuit)
};

// instantUtc : temps Unix (secondes depuis 1970, UTC)
PositionSoleil calculerPositionSoleil(time_t instantUtc, double latitudeDeg, double longitudeDeg);
