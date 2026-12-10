#pragma once
// Réglages modifiables depuis la page web, conservés dans la mémoire de l'ESP32
// (ils survivent à une coupure de courant). Valeurs par défaut : config.h.

struct Reglages {
    double latitude_deg;
    double longitude_deg;
    double decalageUtc_h;      // heure locale = UTC + décalage
    bool   simulation;         // true : le temps défile en accéléré
    double facteurSimulation;  // 1 s réelle = facteur s simulées
    double tensionAlim_V;      // tension réglée sur l'alimentation (suivi du soleil)
};

namespace reglages {

void charger();                         // lit la mémoire (ou les valeurs de config.h)
void enregistrer(const Reglages& r);    // applique et sauvegarde
const Reglages& courants();

}  // namespace reglages
