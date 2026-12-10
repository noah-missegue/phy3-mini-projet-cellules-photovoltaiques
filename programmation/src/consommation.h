#pragma once
// Consommation du tracker : énergie tirée à l'alimentation.
// Même principe que les cellules : la tension aux bornes de R mesure (dans le
// fil de masse des servos) est lue directement par l'ADC.
//   I = U / R_MESURE_CONSO_OHM
//   P = U_alim x (I + COURANT_ESP32_A)     U_alim : entrée sur la page web
//   E = intégrale de P dt (méthode des trapèzes)
#include <cstdint>

class CompteurConso {
public:
    void demarrer();

    // Mesure le courant des servos et ajoute l'énergie depuis la mesure précédente
    void mesurer(double tensionAlim_V);
    void remettreAZero();

    double courantServos_A() const { return courantServos_A_; }
    double courantTotal_A() const;   // servos + ESP32
    double puissance_W() const     { return puissance_W_; }
    double energie_Wh() const      { return energie_J_ / 3600.0; }

private:
    double courantServos_A_ = 0.0;
    double puissance_W_     = 0.0;
    double energie_J_       = 0.0;
    uint32_t derniereMesureMs_ = 0;
    bool premiereMesure_ = true;
};
