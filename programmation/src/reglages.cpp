#include "reglages.h"
#include "config.h"
#include <Preferences.h>

namespace reglages {

namespace {
Reglages courants_{LATITUDE_DEG, LONGITUDE_DEG, DECALAGE_UTC_H, false, SIMULATION_FACTEUR, TENSION_ALIM_V};
constexpr const char* ESPACE = "tracker";
}  // namespace

void charger() {
    Preferences p;
    if (!p.begin(ESPACE, true)) return;  // rien d'enregistré : valeurs de config.h
    courants_.latitude_deg      = p.getDouble("lat", LATITUDE_DEG);
    courants_.longitude_deg     = p.getDouble("lon", LONGITUDE_DEG);
    courants_.decalageUtc_h     = p.getDouble("utc", DECALAGE_UTC_H);
    courants_.simulation        = p.getBool("sim", false);
    courants_.facteurSimulation = p.getDouble("fact", SIMULATION_FACTEUR);
    courants_.tensionAlim_V     = p.getDouble("ualim", TENSION_ALIM_V);
    p.end();
}

void enregistrer(const Reglages& r) {
    courants_ = r;
    Preferences p;
    if (!p.begin(ESPACE, false)) return;
    p.putDouble("lat", r.latitude_deg);
    p.putDouble("lon", r.longitude_deg);
    p.putDouble("utc", r.decalageUtc_h);
    p.putBool("sim", r.simulation);
    p.putDouble("fact", r.facteurSimulation);
    p.putDouble("ualim", r.tensionAlim_V);
    p.end();
}

const Reglages& courants() { return courants_; }

}  // namespace reglages
