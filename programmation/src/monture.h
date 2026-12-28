#pragma once
// Pilotage des deux servomoteurs, avec déplacement progressif (vitesse limitée).
#include <ESP32Servo.h>
#include "geometrie_tracker.h"

class Monture {
public:
    void demarrer();

    // Fixe la nouvelle consigne (le mouvement se fait ensuite dans mettreAJour)
    void viser(const AnglesServos& consigne);
    void allerPositionZero();  // position 0 : nuit, attente, arrêt

    // À appeler le plus souvent possible dans loop() : rapproche les servos de la consigne
    void mettreAJour();

    const AnglesServos& consigne() const { return consigne_; }
    const AnglesServos& positionActuelle() const { return actuel_; }

private:
    Servo servoAzimut_;
    Servo servoInclinaison_;
    AnglesServos consigne_{};
    AnglesServos actuel_{};
    AnglesServos enregistre_{-1000.0, -1000.0, false};  // dernière position en mémoire (aucune au départ)
    bool     demarrage_ = false;           // true : premier retour en position 0, à vitesse lente
    bool     arrive_ = false;              // true : consigne atteinte
    bool     signalCoupe_ = false;         // true : servos au repos en position 0, sans signal
    uint32_t arriveeMs_ = 0;               // instant d'arrivée à la consigne
    uint32_t dernierInstantMs_ = 0;
    uint32_t derniereSauvegardeMs_ = 0;

    void ecrireServos();
    void couperSignalAuRepos();
    void sauvegarderPosition();
};
