// =============================================================================
//  TRACKER SOLAIRE 2 AXES - ESP32
//
//  1. Calcule la position du soleil à partir de l'heure et de la position GPS
//     du tracker (config.h).
//  2. Oriente les 4 panneaux avec deux servos (rotation + inclinaison).
//  3. Mesure la puissance de chaque panneau et intègre l'énergie de la journée.
//  4. Enregistre les données en CSV dans la mémoire flash et les affiche sur le
//     port série (115200 bauds). Commandes série : lire | info | effacer
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "horloge.h"
#include "position_soleil.h"
#include "geometrie_tracker.h"
#include "monture.h"
#include "compteur_energie.h"
#include "journal.h"

Monture         monture;
CompteurEnergie compteur;

PositionSoleil soleil{};
int      jourCourant      = -1;
uint32_t dernierSuiviMs   = 0;
uint32_t derniereMesureMs = 0;
uint32_t dernierLogMs     = 0;

// En simulation, le temps défile plus vite : on raccourcit les périodes en conséquence
uint32_t periodeAjustee(uint32_t periodeMs) {
    if (!SIMULATION) return periodeMs;
    const uint32_t p = static_cast<uint32_t>(periodeMs / SIMULATION_FACTEUR);
    return p < 50 ? 50 : p;
}

// -----------------------------------------------------------------------------

void suivreSoleil(time_t instant) {
    soleil = calculerPositionSoleil(instant, LATITUDE_DEG, LONGITUDE_DEG);

    if (soleil.elevation_deg >= ELEVATION_MIN_SUIVI_DEG) {
        monture.viser(soleilVersServos(soleil.azimut_deg, soleil.elevation_deg));
    } else {
        monture.allerPositionNuit();
    }
}

void enregistrerEnTeteCsv() {
    char ligne[256];
    int n = snprintf(ligne, sizeof(ligne),
                     "heure_locale,azimut_soleil,elevation_soleil,servo_azimut,servo_inclinaison,retourne");
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        n += snprintf(ligne + n, sizeof(ligne) - n, ",U%d_V,P%d_W", i + 1, i + 1);
    }
    snprintf(ligne + n, sizeof(ligne) - n, ",P_tot_W,E_tot_Wh");
    journal::ecrireEnTete(ligne);
}

void enregistrerLigneCsv(time_t instant) {
    const AnglesServos& c = monture.consigne();
    char ligne[256];
    int n = snprintf(ligne, sizeof(ligne), "%s,%.2f,%.2f,%.1f,%.1f,%d",
                     horloge::formaterLocal(instant).c_str(),
                     soleil.azimut_deg, soleil.elevation_deg,
                     c.azimut, c.inclinaison, c.retourne ? 1 : 0);
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        n += snprintf(ligne + n, sizeof(ligne) - n, ",%.3f,%.4f",
                      compteur.tension_V(i), compteur.puissance_W(i));
    }
    snprintf(ligne + n, sizeof(ligne) - n, ",%.4f,%.5f",
             compteur.puissanceTotale_W(), compteur.energieTotale_Wh());
    journal::ecrire(ligne);
}

void enregistrerBilanJournee() {
    char ligne[96];
    journal::ecrire("# ===== Bilan de la journée =====");
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        snprintf(ligne, sizeof(ligne), "# Panneau %d : %.4f Wh (%.1f J)",
                 i + 1, compteur.energie_Wh(i), compteur.energie_Wh(i) * 3600.0);
        journal::ecrire(ligne);
    }
    snprintf(ligne, sizeof(ligne), "# TOTAL     : %.4f Wh (%.1f J)",
             compteur.energieTotale_Wh(), compteur.energieTotale_Wh() * 3600.0);
    journal::ecrire(ligne);
}

// Nouvelle journée (minuit local) : bilan de la veille puis remise à zéro
void verifierChangementDeJour(time_t instant) {
    const int jour = horloge::jourLocal(instant);
    if (jourCourant != -1 && jour != jourCourant) {
        enregistrerBilanJournee();
        compteur.remettreAZero();
    }
    jourCourant = jour;
}

// -----------------------------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n# Tracker solaire - démarrage");
    Serial.printf("# Position : lat %.4f, lon %.4f\n", LATITUDE_DEG, LONGITUDE_DEG);

    journal::demarrer();
    horloge::demarrer();
    monture.demarrer();
    compteur.demarrer();

    const time_t maintenant = horloge::maintenantUtc();
    jourCourant = horloge::jourLocal(maintenant);
    suivreSoleil(maintenant);

    // Repère dans le fichier : permet de voir un redémarrage (l'heure repart de zéro)
    char repere[64];
    snprintf(repere, sizeof(repere), "# Démarrage à %s", DATE_HEURE_DEPART);
    enregistrerEnTeteCsv();
    journal::ecrire(repere);
    enregistrerLigneCsv(maintenant);
}

void loop() {
    const uint32_t ms = millis();

    if (ms - dernierSuiviMs >= periodeAjustee(PERIODE_SUIVI_MS)) {
        dernierSuiviMs = ms;
        const time_t maintenant = horloge::maintenantUtc();
        verifierChangementDeJour(maintenant);
        suivreSoleil(maintenant);
    }

    if (ms - derniereMesureMs >= PERIODE_MESURE_MS) {
        derniereMesureMs = ms;
        compteur.mesurer();
    }

    if (ms - dernierLogMs >= periodeAjustee(PERIODE_LOG_MS)) {
        dernierLogMs = ms;
        enregistrerLigneCsv(horloge::maintenantUtc());
    }

    journal::traiterCommandes();
    monture.mettreAJour();
}
