#pragma once
// Point d'accès WiFi + page web de commande (http://192.168.4.1).
// Le serveur ne connaît pas le tracker : il appelle les actions qu'on lui donne.
#include <Arduino.h>
#include <ctime>
#include "reglages.h"

struct ActionsTracker {
    String (*etatJson)();                                  // état en direct
    // Suivi du soleil / simulation. Renvoie nullptr si lancé, sinon le message d'erreur
    // (le tracker doit être arrêté et arrivé en position 0).
    const char* (*lancer)(const Reglages&, time_t departLocal);
    void (*arreter)();
    // Test des moteurs : envoie les servos aux angles donnés. false si le tracker tourne.
    bool (*testerServos)(double azimut, double inclinaison);
    // Test de production : intègre l'énergie des panneaux jusqu'à « arreter ».
    // Renvoie nullptr si lancé, sinon le message d'erreur.
    const char* (*lancerTestProduction)(double tensionAlim_V);
    const char* (*resetTestProduction)();  // temps et énergies du test à zéro
};

namespace serveur_web {

void demarrer(const ActionsTracker& actions);
void traiter();  // à appeler dans loop()

}  // namespace serveur_web
