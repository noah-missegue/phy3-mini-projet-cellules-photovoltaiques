#include "consommation.h"
#include "config.h"
#include <Arduino.h>

void CompteurConso::demarrer() {
    pinMode(PIN_CONSO, INPUT);
    analogSetPinAttenuation(PIN_CONSO, ADC_0db);  // plage ~0..0.95 V, comme les cellules
    remettreAZero();
}

void CompteurConso::mesurer(double tensionAlim_V) {
    const uint32_t maintenant = millis();
    const double dt_s = (maintenant - derniereMesureMs_) / 1000.0;
    derniereMesureMs_ = maintenant;

    uint32_t somme_mV = 0;
    for (int k = 0; k < ECHANTILLONS_ADC; ++k) {
        somme_mV += analogReadMilliVolts(PIN_CONSO);  // valeur corrigée par l'étalonnage d'usine
    }
    const double tension_V = somme_mV / (1000.0 * ECHANTILLONS_ADC);

    const double puissancePrecedente = puissance_W_;
    courantServos_A_ = tension_V / R_MESURE_CONSO_OHM;
    puissance_W_     = tensionAlim_V * courantTotal_A();

    if (!premiereMesure_) {
        energie_J_ += 0.5 * (puissancePrecedente + puissance_W_) * dt_s;
    }
    premiereMesure_ = false;
}

void CompteurConso::remettreAZero() {
    energie_J_ = 0.0;
    premiereMesure_ = true;
    derniereMesureMs_ = millis();
}

double CompteurConso::courantTotal_A() const {
    return courantServos_A_ + COURANT_ESP32_A;
}
