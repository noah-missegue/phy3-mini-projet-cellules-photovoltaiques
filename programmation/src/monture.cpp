#include "monture.h"
#include "config.h"
#include <Preferences.h>
#include <cmath>

namespace {

constexpr const char* ESPACE = "monture";           // mémoire de l'ESP32 (survit à une coupure)
constexpr double   ECART_SAUVEGARDE_DEG  = 1.0;     // sauvegarde si un servo a bougé d'au moins 1°...
constexpr uint32_t PERIODE_SAUVEGARDE_MS = 500;     // ... et au plus 2 fois par seconde
constexpr double   DT_MAX_S              = 0.05;    // programme bloqué un instant : pas de rattrapage brusque

bool angleValide(double a) { return a >= 0.0 && a <= 180.0; }  // false aussi si NaN

// Avance "actuel" vers "cible" d'au plus "pasMax" degrés
double approcher(double actuel, double cible, double pasMax) {
    const double ecart = cible - actuel;
    if (ecart > pasMax) return actuel + pasMax;
    if (ecart < -pasMax) return actuel - pasMax;
    return cible;
}

// Angle (degrés, réel) -> largeur d'impulsion (µs) : meilleure résolution que write(int)
int angleVersImpulsion(double angle) {
    angle = angle < 0.0 ? 0.0 : (angle > 180.0 ? 180.0 : angle);  // butées du servo
    return SERVO_IMPULSION_MIN_US
         + static_cast<int>(angle / 180.0 * (SERVO_IMPULSION_MAX_US - SERVO_IMPULSION_MIN_US) + 0.5);
}

// Direction voulue du tracker -> angle à envoyer au servo de rotation, d'après les
// 3 points mesurés (droite entre deux points, prolongée au-delà des extrêmes)
double etalonnerAzimut(double direction) {
    const int i = direction < ETALONNAGE_AZIMUT[1][0] ? 0 : 1;
    const double* a = ETALONNAGE_AZIMUT[i];
    const double* b = ETALONNAGE_AZIMUT[i + 1];
    return a[1] + (direction - a[0]) * (b[1] - a[1]) / (b[0] - a[0]);
}

}  // namespace

void Monture::demarrer() {
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    servoAzimut_.setPeriodHertz(50);
    servoInclinaison_.setPeriodHertz(50);
    servoAzimut_.attach(PIN_SERVO_AZIMUT, SERVO_IMPULSION_MIN_US, SERVO_IMPULSION_MAX_US);
    servoInclinaison_.attach(PIN_SERVO_INCLINAISON, SERVO_IMPULSION_MIN_US, SERVO_IMPULSION_MAX_US);

    // Un servo ne dit pas où il est, et il saute à pleine vitesse vers le premier angle reçu.
    // On lui envoie donc d'abord la dernière position enregistrée (celle où il est resté),
    // puis mettreAJour() l'amène lentement en position 0.
    allerPositionZero();
    actuel_ = consigne_;  // jamais rien enregistré : position 0 supposée
    Preferences p;
    if (p.begin(ESPACE, true)) {
        const double az  = p.getDouble("az", -1.0);
        const double inc = p.getDouble("inc", -1.0);
        p.end();
        if (angleValide(az) && angleValide(inc)) {
            actuel_.azimut      = az;
            actuel_.inclinaison = inc;
            enregistre_ = actuel_;
        }
    }
    demarrage_ = true;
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
    double dt = (maintenant - dernierInstantMs_) / 1000.0;
    if (dt < 0.02) return;  // ~50 Hz suffit
    dernierInstantMs_ = maintenant;
    if (dt > DT_MAX_S) dt = DT_MAX_S;

    actuel_.retourne = consigne_.retourne;
    if (actuel_.azimut == consigne_.azimut && actuel_.inclinaison == consigne_.inclinaison) {
        demarrage_ = false;  // arrivé : vitesse normale pour la suite
        sauvegarderPosition();
        if (!arrive_) {
            arrive_ = true;
            arriveeMs_ = maintenant;
        }
        couperSignalAuRepos();
        return;
    }
    arrive_ = false;

    const double pasMax = (demarrage_ ? VITESSE_DEMARRAGE_DEG_S : VITESSE_SERVO_DEG_S) * dt;
    actuel_.azimut      = approcher(actuel_.azimut, consigne_.azimut, pasMax);
    actuel_.inclinaison = approcher(actuel_.inclinaison, consigne_.inclinaison, pasMax);
    ecrireServos();
    sauvegarderPosition();
}

// Garde la position en mémoire pour le prochain démarrage (écritures espacées)
void Monture::sauvegarderPosition() {
    if (std::fabs(actuel_.azimut - enregistre_.azimut) < ECART_SAUVEGARDE_DEG
        && std::fabs(actuel_.inclinaison - enregistre_.inclinaison) < ECART_SAUVEGARDE_DEG) return;
    const uint32_t maintenant = millis();
    if (maintenant - derniereSauvegardeMs_ < PERIODE_SAUVEGARDE_MS) return;
    derniereSauvegardeMs_ = maintenant;

    Preferences p;
    if (!p.begin(ESPACE, false)) return;
    p.putDouble("az", actuel_.azimut);
    p.putDouble("inc", actuel_.inclinaison);
    p.end();
    enregistre_ = actuel_;
}

// En position 0 (nuit, attente, arrêt), les servos n'ont rien à tenir : on coupe leur
// signal peu après l'arrivée, pour qu'ils ne forcent pas. ecrireServos() le rétablit.
void Monture::couperSignalAuRepos() {
    if (signalCoupe_ || millis() - arriveeMs_ < DELAI_COUPURE_SERVOS_MS) return;
    if (actuel_.azimut != ZERO_AZIMUT_SERVO_DEG || actuel_.inclinaison != ZERO_INCLINAISON_SERVO_DEG) return;
    servoAzimut_.release();
    servoInclinaison_.release();
    signalCoupe_ = true;
}

void Monture::ecrireServos() {
    signalCoupe_ = false;
    servoAzimut_.writeMicroseconds(angleVersImpulsion(etalonnerAzimut(actuel_.azimut)));
    servoInclinaison_.writeMicroseconds(angleVersImpulsion(actuel_.inclinaison + CORRECTION_INCLINAISON_DEG));
}
