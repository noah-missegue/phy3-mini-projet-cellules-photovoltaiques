#include "compteur_energie.h"
#include <Arduino.h>

CompteurEnergie::CompteurEnergie(const int* pins, const double* resistances_ohm, int nombre, double facteur)
    : pins_(pins), resistances_(resistances_ohm),
      nombre_(nombre < MAX_VOIES ? nombre : MAX_VOIES), facteur_(facteur) {}

void CompteurEnergie::demarrer() {
    analogReadResolution(12);
    for (int i = 0; i < nombre_; ++i) {
        pinMode(pins_[i], INPUT);
        analogSetPinAttenuation(pins_[i], ADC_0db);  // plage ~0..0.95 V (cellule 0.5 V)
    }
    remettreAZero();
}

double CompteurEnergie::lireTension(int pin) const {
    uint32_t somme_mV = 0;
    for (int k = 0; k < ECHANTILLONS_ADC; ++k) {
        somme_mV += analogReadMilliVolts(pin);  // valeur corrigée par l'étalonnage d'usine
    }
    const double tensionAdc_V = somme_mV / (1000.0 * ECHANTILLONS_ADC);
    return tensionAdc_V * RAPPORT_DIVISEUR;
}

void CompteurEnergie::mesurer() {
    const uint32_t maintenant = millis();
    const double dt_s = (maintenant - derniereMesureMs_) / 1000.0;
    derniereMesureMs_ = maintenant;

    for (int i = 0; i < nombre_; ++i) {
        const double puissancePrecedente = puissance_[i];
        tension_[i]   = lireTension(pins_[i]);
        puissance_[i] = facteur_ * tension_[i] * tension_[i] / resistances_[i];  // P = U²/R (x facteur)

        if (!premiereMesure_) {
            energie_J_[i] += 0.5 * (puissancePrecedente + puissance_[i]) * dt_s;
        }
    }
    premiereMesure_ = false;
}

void CompteurEnergie::remettreAZero() {
    for (int i = 0; i < nombre_; ++i) energie_J_[i] = 0.0;
    premiereMesure_ = true;
    derniereMesureMs_ = millis();
}

double CompteurEnergie::puissanceTotale_W() const {
    double total = 0.0;
    for (int i = 0; i < nombre_; ++i) total += puissance_[i];
    return total;
}

double CompteurEnergie::energieTotale_Wh() const {
    double total = 0.0;
    for (int i = 0; i < nombre_; ++i) total += energie_Wh(i);
    return total;
}
