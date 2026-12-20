// =============================================================================
//  TRACKER SOLAIRE 2 AXES - ESP32
//
//  0. Crée un réseau WiFi : depuis un téléphone, la page http://192.168.4.1
//     permet de choisir le mode (normal / simulation), la date, l'heure et les
//     coordonnées, puis de lancer ou d'arrêter le tracker.
//  1. Calcule la position du soleil à partir de l'heure et des coordonnées.
//  2. Oriente les 4 panneaux avec deux servos (rotation + inclinaison).
//  3. Mesure la puissance de chaque panneau et intègre l'énergie de la journée,
//     ainsi que celle de 2 cellules fixes (x2 = 4 panneaux fixes équivalents).
//     En suivi du soleil, mesure aussi l'énergie consommée (servos + ESP32).
//  4. Enregistre les données en CSV dans la mémoire flash (mesures.csv pour les
//     panneaux mobiles, mesures_fixes.csv pour les cellules fixes) et les affiche
//     sur le port série (115200 bauds). Commandes série : lire | info | effacer
//     Les fichiers se téléchargent aussi depuis la page web.
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "horloge.h"
#include "position_soleil.h"
#include "geometrie_tracker.h"
#include "monture.h"
#include "compteur_energie.h"
#include "consommation.h"
#include "journal.h"
#include "reglages.h"
#include "serveur_web.h"

Monture         monture;
CompteurEnergie compteur(PINS_PANNEAUX, RESISTANCES_CHARGE_OHM, NB_PANNEAUX);       // panneaux mobiles
CompteurEnergie compteurFixes(PINS_CELLULES_FIXES, RESISTANCES_FIXES_OHM,
                              NB_CELLULES_FIXES, FACTEUR_CELLULES_FIXES);         // cellules fixes x2
CompteurConso   conso;                                                             // consommation du tracker

PositionSoleil soleil{};
bool     actif            = false;  // false : en attente d'un lancement depuis la page web
bool     journee          = false;  // true : soleil levé, mesures en cours (du lever au coucher)
int      jourCourant      = -1;
uint32_t dernierSuiviMs   = 0;
uint32_t derniereMesureMs = 0;
uint32_t dernierLogMs     = 0;

// Test de production (onglet Test moteurs) : panneaux immobiles au milieu (90° / 90°),
// énergie intégrée du lancement jusqu'à l'arrêt. Rien n'est écrit dans les fichiers.
uint32_t debutTestMs      = 0;
uint32_t finTestMs        = 0;
bool     testFait         = false;  // true : valeurs du test (ou du reset) à afficher

// En simulation, le temps défile plus vite : on raccourcit les périodes en conséquence
uint32_t periodeAjustee(uint32_t periodeMs) {
    const Reglages& r = reglages::courants();
    if (!r.simulation) return periodeMs;
    const uint32_t p = static_cast<uint32_t>(periodeMs / r.facteurSimulation);
    return p < 50 ? 50 : p;
}

bool testProd = false;  // test de production en cours (voir plus bas)

// La consommation est mesurée en suivi du soleil, pendant la journée de mesure (du lever
// au coucher du soleil), et pendant un test de production. Jamais en simulation.
bool mesureConso() {
    return (actif && journee && !reglages::courants().simulation) || testProd;
}

// -----------------------------------------------------------------------------

// Simulation : recale l'horloge simulée au lever du soleil du jour (local) de
// "instant", à la position choisie. false si le soleil ne se lève pas ce jour-là
// (nuit polaire).
bool allerAuLeverSimule(time_t instant) {
    const Reglages& r = reglages::courants();
    const time_t decalage = static_cast<time_t>(r.decalageUtc_h * 3600);
    const time_t minuitUtc = static_cast<time_t>(horloge::jourLocal(instant)) * 86400 - decalage;
    auto leve = [&](time_t t) {
        return calculerPositionSoleil(t, r.latitude_deg, r.longitude_deg).elevation_deg >= ELEVATION_MIN_SUIVI_DEG;
    };
    // Recherche par pas de 10 min, puis à la minute près
    for (time_t t = minuitUtc; t < minuitUtc + 86400; t += 600) {
        if (!leve(t)) continue;
        time_t lever = t;
        for (time_t u = (t - 600 > minuitUtc ? t - 600 : minuitUtc); u < t; u += 60) {
            if (leve(u)) { lever = u; break; }
        }
        horloge::regler(lever + decalage);
        return true;
    }
    return false;
}

void suivreSoleil(time_t instant) {
    const Reglages& r = reglages::courants();
    soleil = calculerPositionSoleil(instant, r.latitude_deg, r.longitude_deg);
    if (soleil.elevation_deg >= ELEVATION_MIN_SUIVI_DEG) {
        monture.viser(soleilVersServos(soleil.azimut_deg, soleil.elevation_deg));
    } else {
        monture.allerPositionZero();
    }
}

void enregistrerEnTeteCsv() {
    char ligne[256];
    int n = snprintf(ligne, sizeof(ligne),
                     "heure_locale,azimut_soleil,elevation_soleil,servo_azimut,servo_inclinaison,retourne");
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        n += snprintf(ligne + n, sizeof(ligne) - n, ",U%d_V,P%d_W", i + 1, i + 1);
    }
    snprintf(ligne + n, sizeof(ligne) - n, ",P_tot_W,E_tot_Wh,I_conso_A,P_conso_W,E_conso_Wh");
    journal::ecrireEnTete(journal::FICHIER, ligne);

    // Cellules fixes : P et E déjà multipliées par FACTEUR_CELLULES_FIXES
    const int facteur = static_cast<int>(FACTEUR_CELLULES_FIXES + 0.5);
    n = snprintf(ligne, sizeof(ligne), "heure_locale,azimut_soleil,elevation_soleil");
    for (int i = 0; i < NB_CELLULES_FIXES; ++i) {
        n += snprintf(ligne + n, sizeof(ligne) - n, ",U_F%d_V,P_F%d_x%d_W", i + 1, i + 1, facteur);
    }
    snprintf(ligne + n, sizeof(ligne) - n, ",P_tot_fixes_W,E_tot_fixes_Wh");
    journal::ecrireEnTete(journal::FICHIER_FIXES, ligne);
}

void enregistrerLigneCsv(time_t instant) {
    // Le fichier ne contient que la journée : du lever au coucher du soleil
    if (!journee) return;
    const AnglesServos& c = monture.consigne();
    const horloge::TexteDate date = horloge::formaterLocal(instant);  // même heure pour les 2 fichiers
    char ligne[256];
    int n = snprintf(ligne, sizeof(ligne), "%s,%.2f,%.2f,%.1f,%.1f,%d",
                     date.c_str(),
                     soleil.azimut_deg, soleil.elevation_deg,
                     c.azimut, c.inclinaison, c.retourne ? 1 : 0);
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        n += snprintf(ligne + n, sizeof(ligne) - n, ",%.3f,%.4f",
                      compteur.tension_V(i), compteur.puissance_W(i));
    }
    snprintf(ligne + n, sizeof(ligne) - n, ",%.4f,%.5f,%.4f,%.4f,%.5f",
             compteur.puissanceTotale_W(), compteur.energieTotale_Wh(),
             conso.courantTotal_A(), conso.puissance_W(), conso.energie_Wh());
    journal::ecrire(journal::FICHIER, ligne);

    // Cellules fixes, même instant : U mesurée, P et E x FACTEUR_CELLULES_FIXES
    n = snprintf(ligne, sizeof(ligne), "%s,%.2f,%.2f",
                 date.c_str(), soleil.azimut_deg, soleil.elevation_deg);
    for (int i = 0; i < NB_CELLULES_FIXES; ++i) {
        n += snprintf(ligne + n, sizeof(ligne) - n, ",%.3f,%.4f",
                      compteurFixes.tension_V(i), compteurFixes.puissance_W(i));
    }
    snprintf(ligne + n, sizeof(ligne) - n, ",%.4f,%.5f",
             compteurFixes.puissanceTotale_W(), compteurFixes.energieTotale_Wh());
    journal::ecrire(journal::FICHIER_FIXES, ligne);
}

void enregistrerBilanJournee() {
    char ligne[112];
    journal::ecrireTous("# ===== Bilan de la journée =====");
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        snprintf(ligne, sizeof(ligne), "# Panneau %d : %.4f Wh (%.1f J)",
                 i + 1, compteur.energie_Wh(i), compteur.energie_Wh(i) * 3600.0);
        journal::ecrire(journal::FICHIER, ligne);
    }
    snprintf(ligne, sizeof(ligne), "# TOTAL     : %.4f Wh (%.1f J)",
             compteur.energieTotale_Wh(), compteur.energieTotale_Wh() * 3600.0);
    journal::ecrire(journal::FICHIER, ligne);
    if (!reglages::courants().simulation) {
        snprintf(ligne, sizeof(ligne), "# Consommation (U_alim %.2f V) : %.4f Wh (%.1f J)",
                 reglages::courants().tensionAlim_V, conso.energie_Wh(), conso.energie_Wh() * 3600.0);
        journal::ecrire(journal::FICHIER, ligne);
        const double net_Wh = compteur.energieTotale_Wh() - conso.energie_Wh();
        snprintf(ligne, sizeof(ligne), "# Bilan net (production - consommation) : %.4f Wh (%.1f J)",
                 net_Wh, net_Wh * 3600.0);
        journal::ecrire(journal::FICHIER, ligne);
    }

    for (int i = 0; i < NB_CELLULES_FIXES; ++i) {
        snprintf(ligne, sizeof(ligne), "# Cellule fixe %d (x%.0f) : %.4f Wh (%.1f J)",
                 i + 1, FACTEUR_CELLULES_FIXES, compteurFixes.energie_Wh(i), compteurFixes.energie_Wh(i) * 3600.0);
        journal::ecrire(journal::FICHIER_FIXES, ligne);
    }
    snprintf(ligne, sizeof(ligne), "# TOTAL FIXES (4 panneaux équivalents) : %.4f Wh (%.1f J)",
             compteurFixes.energieTotale_Wh(), compteurFixes.energieTotale_Wh() * 3600.0);
    journal::ecrire(journal::FICHIER_FIXES, ligne);
}

// Minuit local pendant une journée de mesure (seulement possible près des pôles,
// où le soleil ne se couche pas) : bilan puis remise à zéro
void verifierChangementDeJour(time_t instant) {
    const int jour = horloge::jourLocal(instant);
    if (journee && jourCourant != -1 && jour != jourCourant) {
        enregistrerBilanJournee();
        compteur.remettreAZero();
        compteurFixes.remettreAZero();
        conso.remettreAZero();
    }
    jourCourant = jour;
}

// Début de la journée de mesure : au lever du soleil, ou tout de suite si le
// tracker est lancé alors que le soleil est déjà levé. Les énergies partent de zéro.
void debuterJournee(time_t instant, bool dejaLeve) {
    compteur.remettreAZero();
    compteurFixes.remettreAZero();
    conso.remettreAZero();
    journee = true;
    jourCourant = horloge::jourLocal(instant);

    char repere[96];
    snprintf(repere, sizeof(repere), "# Début des mesures à %s (%s)",
             horloge::formaterLocal(instant).c_str(),
             dejaLeve ? "soleil déjà levé au lancement" : "lever du soleil");
    journal::ecrireTous(repere);
    enregistrerLigneCsv(instant);
    dernierLogMs = millis();
}

void arreter();
void arreterTestProduction();

// Lever et coucher du soleil, aux coordonnées choisies :
//  - soleil levé, journée pas commencée -> début des mesures ;
//  - soleil couché, journée en cours    -> bilan, position 0, le tracker s'arrête.
void verifierLeverCoucher(time_t instant, bool auLancement) {
    const bool leve = soleil.elevation_deg >= ELEVATION_MIN_SUIVI_DEG;
    if (!journee && leve) {
        debuterJournee(instant, auLancement && !reglages::courants().simulation);
    } else if (journee && !leve) {
        Serial.println("# Coucher du soleil : fin des mesures, position 0.");
        arreter();
    }
}

// -----------------------------------------------------------------------------
//  Commandes venant de la page web

bool auMilieu(double angle);
bool enPositionZero();

// Lancement seulement à l'arrêt et en position 0 (consigne atteinte) : chaque série
// de mesures part de la même position de départ.
const char* lancer(const Reglages& r, time_t departLocal) {
    if (actif)    return "Le tracker tourne déjà : appuyer d'abord sur Arrêter.";
    if (testProd) return "Un test de production est en cours : appuyer d'abord sur Arrêter.";
    if (!enPositionZero())
        return "Mettre d'abord le tracker en position 0 (bouton Position 0) et attendre qu'il y soit.";
    testFait = false;  // les compteurs repartent : le dernier test n'est plus affiché
    journee = false;

    reglages::enregistrer(r);
    horloge::regler(departLocal);
    if (r.simulation) allerAuLeverSimule(horloge::maintenantUtc());  // la journée démarre au lever
    compteur.remettreAZero();
    compteurFixes.remettreAZero();
    conso.remettreAZero();

    const time_t maintenant = horloge::maintenantUtc();
    jourCourant = horloge::jourLocal(maintenant);
    suivreSoleil(maintenant);
    actif = true;

    // Repère dans le fichier : début d'une nouvelle série de mesures
    char repere[128];
    if (r.simulation) {
        snprintf(repere, sizeof(repere), "# Démarrage à %s (SIMULATION x%.0f, lat %.4f, lon %.4f, UTC%+.1f)",
                 horloge::formaterLocal(maintenant).c_str(), r.facteurSimulation,
                 r.latitude_deg, r.longitude_deg, r.decalageUtc_h);
    } else {
        snprintf(repere, sizeof(repere), "# Démarrage à %s (lat %.4f, lon %.4f, UTC%+.1f, U_alim %.2f V)",
                 horloge::formaterLocal(maintenant).c_str(),
                 r.latitude_deg, r.longitude_deg, r.decalageUtc_h, r.tensionAlim_V);
    }
    enregistrerEnTeteCsv();
    journal::ecrireTous(repere);
    dernierSuiviMs = dernierLogMs = millis();

    if (soleil.elevation_deg >= ELEVATION_MIN_SUIVI_DEG) {
        verifierLeverCoucher(maintenant, true);
    } else if (r.simulation) {
        // Simulation sans lever du soleil ce jour-là (nuit polaire) : rien à simuler
        Serial.println("# Simulation : le soleil ne se lève pas ce jour-là.");
        arreter();
    } else {
        Serial.println("# En attente du lever du soleil.");
    }
    return nullptr;
}

// Fin des mesures : bouton Arrêter, ou coucher du soleil
void arreter() {
    if (testProd) { arreterTestProduction(); return; }
    if (!actif) return;
    const time_t maintenant = horloge::maintenantUtc();
    if (journee) {
        enregistrerLigneCsv(maintenant);
        enregistrerBilanJournee();
    }
    char repere[64];
    snprintf(repere, sizeof(repere), "# Arrêt à %s%s", horloge::formaterLocal(maintenant).c_str(),
             journee && soleil.elevation_deg < ELEVATION_MIN_SUIVI_DEG ? " (coucher du soleil)" : "");
    journal::ecrireTous(repere);
    actif = false;
    journee = false;
    monture.allerPositionZero();
}

// Test des moteurs depuis la page : seulement quand le tracker est en attente,
// pour ne pas perturber une série de mesures. Le déplacement reste progressif.
bool testerServos(double azimut, double inclinaison) {
    if (actif || testProd) return false;
    monture.viser({azimut, inclinaison, false});
    return true;
}

bool auMilieu(double angle) { return angle > 89.5 && angle < 90.5; }
bool proche(double angle, double cible) { return angle > cible - 0.5 && angle < cible + 0.5; }

// Servos arrivés en position 0 (consigne et position réelle)
bool enPositionZero() {
    const AnglesServos& c = monture.consigne();
    const AnglesServos& a = monture.positionActuelle();
    return proche(c.azimut, ZERO_AZIMUT_SERVO_DEG) && proche(a.azimut, ZERO_AZIMUT_SERVO_DEG)
        && proche(c.inclinaison, ZERO_INCLINAISON_SERVO_DEG) && proche(a.inclinaison, ZERO_INCLINAISON_SERVO_DEG);
}

const char* lancerTestProduction(double tensionAlim_V) {
    if (actif)    return "Le tracker tourne : appuyer d'abord sur Arrêter.";
    if (testProd) return "Le test de production est déjà lancé.";
    const AnglesServos& c = monture.consigne();
    const AnglesServos& a = monture.positionActuelle();
    if (!auMilieu(c.azimut) || !auMilieu(c.inclinaison) || !auMilieu(a.azimut) || !auMilieu(a.inclinaison))
        return "Mettre d'abord les panneaux au milieu (bouton Milieu) et attendre qu'ils y soient.";
    Reglages r = reglages::courants();   // tension de l'alimentation : pour l'énergie consommée
    r.tensionAlim_V = tensionAlim_V;
    reglages::enregistrer(r);
    compteur.remettreAZero();
    compteurFixes.remettreAZero();
    conso.remettreAZero();
    testProd = true;
    testFait = true;
    debutTestMs = finTestMs = millis();
    Serial.println("# Test de production lancé (panneaux au milieu).");
    return nullptr;
}

// Reset : temps du test et énergies à zéro. Pendant un test, il continue depuis zéro.
const char* resetTestProduction() {
    if (actif) return "Le tracker tourne : appuyer d'abord sur Arrêter.";
    compteur.remettreAZero();
    compteurFixes.remettreAZero();
    conso.remettreAZero();
    debutTestMs = finTestMs = millis();
    testFait = true;
    Serial.println("# Test de production remis à zéro.");
    return nullptr;
}

void arreterTestProduction() {
    testProd = false;
    finTestMs = millis();
    Serial.printf("# Test de production arrêté après %.0f s :", (finTestMs - debutTestMs) / 1000.0);
    for (int i = 0; i < NB_PANNEAUX; ++i) Serial.printf(" P%d %.5f Wh", i + 1, compteur.energie_Wh(i));
    Serial.printf(" | total %.5f Wh | consommé %.5f Wh (U_alim %.2f V) | net %.5f Wh\n",
                  compteur.energieTotale_Wh(), conso.energie_Wh(), reglages::courants().tensionAlim_V,
                  compteur.energieTotale_Wh() - conso.energie_Wh());
}

String etatJson() {
    const Reglages& r = reglages::courants();
    const AnglesServos& c = monture.consigne();
    const AnglesServos& a = monture.positionActuelle();
    size_t utilise = 0, total = 0;
    journal::memoire(utilise, total);

    String json;
    json.reserve(1024);
    char tampon[160];
    snprintf(tampon, sizeof(tampon), "{\"actif\":%s,\"journee\":%s,\"simulation\":%s,\"facteur\":%.0f,",
             actif ? "true" : "false", journee ? "true" : "false",
             r.simulation ? "true" : "false", r.facteurSimulation);
    json += tampon;
    if (actif) {
        snprintf(tampon, sizeof(tampon), "\"heure\":\"%s\",\"soleil_az\":%.2f,\"soleil_el\":%.2f,",
                 horloge::formaterLocal(horloge::maintenantUtc()).c_str(),
                 soleil.azimut_deg, soleil.elevation_deg);
    } else {
        snprintf(tampon, sizeof(tampon), "\"heure\":null,\"soleil_az\":null,\"soleil_el\":null,");
    }
    json += tampon;
    snprintf(tampon, sizeof(tampon),
             "\"servo_az\":%.1f,\"servo_inc\":%.1f,\"consigne_az\":%.1f,\"consigne_inc\":%.1f,\"retourne\":%s,",
             a.azimut, a.inclinaison, c.azimut, c.inclinaison, c.retourne ? "true" : "false");
    json += tampon;
    json += "\"panneaux\":[";
    for (int i = 0; i < NB_PANNEAUX; ++i) {
        snprintf(tampon, sizeof(tampon), "%s{\"u\":%.3f,\"p\":%.4f,\"e\":%.5f}",
                 i ? "," : "", compteur.tension_V(i), compteur.puissance_W(i), compteur.energie_Wh(i));
        json += tampon;
    }
    snprintf(tampon, sizeof(tampon), "],\"p_tot\":%.4f,\"e_tot\":%.5f,\"facteur_fixes\":%.1f,\"fixes\":[",
             compteur.puissanceTotale_W(), compteur.energieTotale_Wh(), FACTEUR_CELLULES_FIXES);
    json += tampon;
    for (int i = 0; i < NB_CELLULES_FIXES; ++i) {
        snprintf(tampon, sizeof(tampon), "%s{\"u\":%.3f,\"p\":%.4f,\"e\":%.5f}",
                 i ? "," : "", compteurFixes.tension_V(i), compteurFixes.puissance_W(i), compteurFixes.energie_Wh(i));
        json += tampon;
    }
    snprintf(tampon, sizeof(tampon),
             "],\"p_tot_fixes\":%.4f,\"e_tot_fixes\":%.5f,\"memoire_utilisee\":%u,\"memoire_totale\":%u,",
             compteurFixes.puissanceTotale_W(), compteurFixes.energieTotale_Wh(),
             static_cast<unsigned>(utilise), static_cast<unsigned>(total));
    json += tampon;
    snprintf(tampon, sizeof(tampon),
             "\"pos0\":%s,\"test_prod\":%s,\"test_fait\":%s,\"test_duree\":%.0f,",
             enPositionZero() ? "true" : "false",
             testProd ? "true" : "false", testFait ? "true" : "false",
             ((testProd ? millis() : finTestMs) - debutTestMs) / 1000.0);
    json += tampon;
    snprintf(tampon, sizeof(tampon),
             "\"conso\":%s,\"ualim\":%.2f,\"i_conso\":%.4f,\"p_conso\":%.4f,\"e_conso\":%.5f,",
             mesureConso() ? "true" : "false", r.tensionAlim_V,
             conso.courantTotal_A(), conso.puissance_W(), conso.energie_Wh());
    json += tampon;
    // Le décalage UTC n'est pas renvoyé : la page le reprend du téléphone
    snprintf(tampon, sizeof(tampon), "\"lat\":%.6f,\"lon\":%.6f}", r.latitude_deg, r.longitude_deg);
    json += tampon;
    return json;
}

// -----------------------------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n# Tracker solaire - démarrage");

    reglages::charger();
    journal::demarrer();
    monture.demarrer();
    compteur.demarrer();
    compteurFixes.demarrer();
    conso.demarrer();
    serveur_web::demarrer({etatJson, lancer, arreter, testerServos, lancerTestProduction, resetTestProduction});

    Serial.println("# En attente : lancer le tracker depuis la page web.");
}

void loop() {
    const uint32_t ms = millis();

    if (actif && ms - dernierSuiviMs >= periodeAjustee(PERIODE_SUIVI_MS)) {
        dernierSuiviMs = ms;
        const time_t maintenant = horloge::maintenantUtc();
        verifierChangementDeJour(maintenant);
        suivreSoleil(maintenant);
        verifierLeverCoucher(maintenant, false);
    }

    // Mesure aussi en attente, pour voir les panneaux en direct sur la page ;
    // l'énergie n'avance que pendant le suivi, la simulation ou un test de production
    if (ms - derniereMesureMs >= PERIODE_MESURE_MS) {
        derniereMesureMs = ms;
        const bool integrer = actif || testProd;
        compteur.mesurer(integrer);
        compteurFixes.mesurer(integrer);
        if (mesureConso()) conso.mesurer(reglages::courants().tensionAlim_V);
    }

    if (actif && ms - dernierLogMs >= periodeAjustee(PERIODE_LOG_MS)) {
        dernierLogMs = ms;
        enregistrerLigneCsv(horloge::maintenantUtc());
    }

    serveur_web::traiter();
    journal::traiterCommandes();
    monture.mettreAJour();
}
