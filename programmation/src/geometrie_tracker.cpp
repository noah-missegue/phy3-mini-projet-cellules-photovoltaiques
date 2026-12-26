#include "geometrie_tracker.h"
#include "config.h"
#include <cmath>

namespace {

double normaliser360(double a) {
    a = std::fmod(a, 360.0);
    return a < 0 ? a + 360.0 : a;
}

double borner(double v, double min, double max) {
    return v < min ? min : (v > max ? max : v);
}

}  // namespace

AnglesServos soleilVersServos(double azimutSoleilDeg, double elevationSoleilDeg) {
    // Azimut du soleil relatif à la direction "0°" du servo, dans le sens du servo
    const double relatif = normaliser360(SENS_AZIMUT * (azimutSoleilDeg - AZIMUT_REFERENCE_DEG));

    AnglesServos angles;
    double inclinaison;
    if (relatif <= 180.0) {
        // Soleil devant : on tourne vers lui, panneaux inclinés vers l'avant
        angles.azimut   = relatif;
        inclinaison     = elevationSoleilDeg;
        angles.retourne = false;
    } else {
        // Soleil derrière : on tourne à l'opposé, panneaux basculés vers l'arrière
        angles.azimut   = relatif - 180.0;
        inclinaison     = 180.0 - elevationSoleilDeg;
        angles.retourne = true;
    }

    if (INCLINAISON_INVERSEE) inclinaison = 180.0 - inclinaison;

    // Corrections d'étalonnage : ajoutées dans Monture::ecrireServos()
    angles.azimut      = borner(angles.azimut, 0.0, 180.0);
    angles.inclinaison = borner(inclinaison, 0.0, 180.0);
    return angles;
}
