#pragma once
// Conversion "direction du soleil" -> "angles des deux servos".
//
// Les servos ne font que 180° : le servo d'azimut couvre la moitié du ciel
// (de AZIMUT_REFERENCE à 180° plus loin, dans le sens SENS_AZIMUT). Quand le soleil est dans l'autre
// moitié, le tracker tourne de 180° de moins et les panneaux basculent "en
// arrière" (inclinaison = 180° - élévation). On couvre ainsi tout le ciel.

struct AnglesServos {
    double azimut;       // consigne du servo de rotation (0..180°)
    double inclinaison;  // consigne du servo des panneaux (0..180°)
    bool   retourne;     // true si les panneaux visent "par l'arrière"
};

AnglesServos soleilVersServos(double azimutSoleilDeg, double elevationSoleilDeg);
