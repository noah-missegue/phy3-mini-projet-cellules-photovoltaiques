#pragma once
// Point d'accès WiFi + page web de commande (http://192.168.4.1).
// Le serveur ne connaît pas le tracker : il appelle les actions qu'on lui donne.
#include <Arduino.h>
#include <ctime>
#include <functional>
#include "reglages.h"

struct ActionsTracker {
    std::function<String()> etatJson;                               // état en direct
    std::function<void(const Reglages&, time_t departLocal)> lancer;
    std::function<void()> arreter;
    // Test des moteurs : envoie les servos aux angles donnés. false si le tracker tourne.
    std::function<bool(double azimut, double inclinaison)> testerServos;
};

namespace serveur_web {

void demarrer(const ActionsTracker& actions);
void traiter();  // à appeler dans loop()

}  // namespace serveur_web
