#pragma once
// Mesure de la puissance d'un groupe de cellules et intégration de l'énergie captée.
// Deux groupes dans le tracker : les 4 panneaux mobiles et les 2 cellules fixes.
#include "config.h"

// Tension moyenne (ECHANTILLONS_ADC lectures) à une broche ADC, en volts.
// Partagée avec la mesure de consommation.
double lireTensionAdc_V(int pin);

class CompteurEnergie {
public:
    static constexpr int MAX_VOIES = 4;
    static_assert(NB_PANNEAUX <= MAX_VOIES && NB_CELLULES_FIXES <= MAX_VOIES,
                  "Augmenter MAX_VOIES");

    // facteur : chaque cellule compte pour "facteur" panneaux identiques
    // (cellules fixes : 2 cellules x 2 = 4 panneaux fixes équivalents).
    // La tension reste celle mesurée ; puissance et énergie sont multipliées.
    CompteurEnergie(const int* pins, const double* resistances_ohm, int nombre, double facteur = 1.0);

    void demarrer();

    // Mesure les tensions et, si integrer, ajoute l'énergie depuis la mesure précédente
    // (méthode des trapèzes). Sans intégration, U et P sont à jour mais E reste figée.
    void mesurer(bool integrer = true);
    void remettreAZero();

    double tension_V(int voie) const      { return tension_[voie]; }
    double puissance_W(int voie) const    { return puissance_[voie]; }      // déjà x facteur
    double energie_Wh(int voie) const     { return energie_J_[voie] / 3600.0; }  // déjà x facteur
    double puissanceTotale_W() const;
    double energieTotale_Wh() const;

private:
    const int*    pins_;
    const double* resistances_;
    int    nombre_;
    double facteur_;

    double tension_[MAX_VOIES]   = {};
    double puissance_[MAX_VOIES] = {};
    double energie_J_[MAX_VOIES] = {};
    uint32_t derniereMesureMs_ = 0;
    bool premiereMesure_ = true;
};
