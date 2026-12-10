#include "monture.h"
#include "config.h"

namespace {

// Avance "actuel" vers "cible" d'au plus "pasMax" degrés
double approcher(double actuel, double cible, double pasMax) {
    const double ecart = cible - actuel;
    if (ecart > pasMax) return actuel + pasMax;
    if (ecart < -pasMax) return actuel - pasMax;
    return cible;
}

// Angle (degrés, réel) -> largeur d'impulsion (µs) : meilleure résolution que write(int)
int angleVersImpulsion(double angle) {
    return SERVO_IMPULSION_MIN_US
         + static_cast<int>(angle / 180.0 * (SERVO_IMPULSION_MAX_US - SERVO_IMPULSION_MIN_US) + 0.5);
}

}  // namespace

void Monture::demarrer() {
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    servoAzimut_.setPeriodHertz(50);
    servoInclinaison_.setPeriodHertz(50);
    servoAzimut_.attach(PIN_SERVO_AZIMUT, SERVO_IMPULSION_MIN_US, SERVO_IMPULSION_MAX_US);
    servoInclinaison_.attach(PIN_SERVO_INCLINAISON, SERVO_IMPULSION_MIN_US, SERVO_IMPULSION_MAX_US);

    // Au démarrage on ne connaît pas la position réelle : on part de la position 0
    allerPositionZero();
    actuel_ = consigne_;
    ecrireServos();
    dernierInstantMs_ = millis();
}

void Monture::viser(const AnglesServos& consigne) {
    consigne_ = consigne;
}

void Monture::allerPositionZero() {
    consigne_ = {ZERO_AZIMUT_SERVO_DEG, ZERO_INCLINAISON_SERVO_DEG, false};
}

void Monture::mettreAJour() {
    const uint32_t maintenant = millis();
    const double dt = (maintenant - dernierInstantMs_) / 1000.0;
    if (dt < 0.02) return;  // ~50 Hz suffit
    dernierInstantMs_ = maintenant;

    actuel_.retourne = consigne_.retourne;
    if (actuel_.azimut == consigne_.azimut && actuel_.inclinaison == consigne_.inclinaison) return;  // déjà en place

    const double pasMax = VITESSE_SERVO_DEG_S * dt;
    actuel_.azimut      = approcher(actuel_.azimut, consigne_.azimut, pasMax);
    actuel_.inclinaison = approcher(actuel_.inclinaison, consigne_.inclinaison, pasMax);
    ecrireServos();
}

void Monture::ecrireServos() {
    servoAzimut_.writeMicroseconds(angleVersImpulsion(actuel_.azimut));
    servoInclinaison_.writeMicroseconds(angleVersImpulsion(actuel_.inclinaison));
}
