#pragma once
// Horloge : part de la date/heure donnée depuis la page web, puis avance avec millis().
// En simulation, le temps avance "facteurSimulation" fois plus vite.
#include <ctime>

namespace horloge {

// Lit "AAAA-MM-JJ HH:MM:SS" (heure locale). Renvoie false si le texte est invalide.
bool lireDateHeure(const char* texte, time_t& local);

// Démarre l'horloge à cette heure locale (utilise les réglages courants)
void regler(time_t departLocal);
// Texte de date dans un tampon fixe (pas d'allocation dynamique)
struct TexteDate {
    char texte[20];
    const char* c_str() const { return texte; }
};

time_t maintenantUtc();                  // temps Unix (UTC) utilisé pour les calculs
TexteDate formaterLocal(time_t instant); // "AAAA-MM-JJ HH:MM:SS" en heure locale
int jourLocal(time_t instant);        // numéro du jour local (pour détecter minuit)

}  // namespace horloge
