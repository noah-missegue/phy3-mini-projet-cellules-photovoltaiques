#pragma once
// Horloge : part de la date/heure donnée dans config.h, puis avance avec millis().
#include <Arduino.h>
#include <ctime>

namespace horloge {

void demarrer();

time_t maintenantUtc();               // temps Unix (UTC) utilisé pour les calculs
String formaterLocal(time_t instant); // "AAAA-MM-JJ HH:MM:SS" en heure locale
int jourLocal(time_t instant);        // numéro du jour local (pour détecter minuit)

}  // namespace horloge
