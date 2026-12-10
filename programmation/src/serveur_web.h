#pragma once
// Point d'accès WiFi + page web de commande (http://192.168.4.1).
// Le serveur ne connaît pas le tracker : il appelle les actions qu'on lui donne.
#include <Arduino.h>
#include <ctime>
#include "reglages.h"

struct ActionsTracker {
    String (*etatJson)();                                  // état en direct
    void (*lancer)(const Reglages&, time_t departLocal);
    void (*arreter)();
    // Test des moteurs : envoie les servos aux angles donnés. false si le tracker tourne.
    bool (*testerServos)(double azimut, double inclinaison);
};

namespace serveur_web {

void demarrer(const ActionsTracker& actions);
void traiter();  // à appeler dans loop()

}  // namespace serveur_web
