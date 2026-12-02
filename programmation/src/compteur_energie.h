#pragma once
// Mesure de la puissance des panneaux et intégration de l'énergie captée.
#include "config.h"

class CompteurEnergie {
public:
    void demarrer();

    // Mesure les tensions et ajoute l'énergie depuis la mesure précédente (méthode des trapèzes)
    void mesurer();
    void remettreAZero();

    double tension_V(int panneau) const   { return tension_[panneau]; }
    double puissance_W(int panneau) const { return puissance_[panneau]; }
    double energie_Wh(int panneau) const  { return energie_J_[panneau] / 3600.0; }
    double puissanceTotale_W() const;
    double energieTotale_Wh() const;

private:
    double tension_[NB_PANNEAUX]   = {};
    double puissance_[NB_PANNEAUX] = {};
    double energie_J_[NB_PANNEAUX] = {};
    uint32_t derniereMesureMs_ = 0;
    bool premiereMesure_ = true;

    double lireTension(int pin) const;
};
