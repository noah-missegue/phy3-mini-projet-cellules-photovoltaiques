#include "serveur_web.h"
#include "config.h"
#include "horloge.h"
#include "journal.h"
#include "page_web.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

namespace serveur_web {

namespace {

WebServer serveur(80);
ActionsTracker actions_;

void erreur(const char* message) {
    serveur.send(400, "text/plain; charset=utf-8", message);
}

// Lit un nombre du formulaire et vérifie qu'il est dans [min, max]
bool lireNombre(const char* nom, double min, double max, double& valeur) {
    if (!serveur.hasArg(nom)) return false;
    const String texte = serveur.arg(nom);
    char* fin = nullptr;
    valeur = strtod(texte.c_str(), &fin);
    return fin != texte.c_str() && *fin == '\0' && valeur >= min && valeur <= max;
}

void pageAccueil() {
    serveur.sendHeader("Cache-Control", "no-store");  // toujours la page du firmware actuel
    serveur.send_P(200, "text/html; charset=utf-8", PAGE_WEB);
}

void etat() {
    serveur.sendHeader("Cache-Control", "no-store");
    serveur.send(200, "application/json", actions_.etatJson());
}

void lancer() {
    Reglages r = reglages::courants();
    r.simulation = serveur.arg("mode") == "simulation";

    if (!lireNombre("lat", -90, 90, r.latitude_deg))      return erreur("Latitude invalide (-90 à 90).");
    if (!lireNombre("lon", -180, 180, r.longitude_deg))   return erreur("Longitude invalide (-180 à 180).");
    if (!lireNombre("utc", -12, 14, r.decalageUtc_h))     return erreur("Décalage UTC invalide (-12 à 14).");
    if (r.simulation && !lireNombre("facteur", 1, 10000, r.facteurSimulation))
        return erreur("Facteur de simulation invalide (1 à 10000).");
    // Tension de l'alimentation : seulement pour le suivi du soleil (mesure de la consommation)
    if (!r.simulation && !lireNombre("ualim", 3, 7, r.tensionAlim_V))
        return erreur("Tension de l'alimentation invalide (3 à 7 V).");

    time_t departLocal;
    if (!horloge::lireDateHeure(serveur.arg("date").c_str(), departLocal))
        return erreur("Date ou heure invalide.");

    const char* refus = actions_.lancer(r, departLocal);
    if (refus) return erreur(refus);
    etat();
}

void arreter() {
    actions_.arreter();
    etat();
}

void servos() {
    double azimut, inclinaison;
    if (!lireNombre("az", 0, 180, azimut))       return erreur("Angle de rotation invalide (0 à 180).");
    if (!lireNombre("inc", 0, 180, inclinaison)) return erreur("Angle d'inclinaison invalide (0 à 180).");
    if (!actions_.testerServos(azimut, inclinaison))
        return erreur("Le tracker tourne : appuyer d'abord sur Arrêter pour tester les moteurs.");
    etat();
}

// Bouton Position 0 (onglets Suivi du soleil et Simulation)
void positionZero() {
    if (!actions_.testerServos(ZERO_AZIMUT_SERVO_DEG, ZERO_INCLINAISON_SERVO_DEG))
        return erreur("Le tracker tourne : appuyer d'abord sur Arrêter.");
    etat();
}

void testProduction() {
    double tensionAlim_V;
    if (!lireNombre("ualim", 3, 7, tensionAlim_V))
        return erreur("Tension de l'alimentation invalide (3 à 7 V).");
    const char* refus = actions_.lancerTestProduction(tensionAlim_V);
    if (refus) return erreur(refus);
    etat();
}

void resetTest() {
    const char* refus = actions_.resetTestProduction();
    if (refus) return erreur(refus);
    etat();
}

// fichier : chemin dans la mémoire, par ex. "/mesures.csv" (nom téléchargé sans le "/")
void envoyerFichier(const char* fichier) {
    File f = LittleFS.open(fichier, "r");
    if (!f) {
        serveur.send(404, "text/plain; charset=utf-8", "Aucune mesure enregistrée.");
        return;
    }
    serveur.sendHeader("Content-Disposition", String("attachment; filename=\"") + (fichier + 1) + "\"");
    serveur.streamFile(f, "text/csv");
    f.close();
}

void telecharger()      { envoyerFichier(journal::FICHIER); }        // panneaux mobiles
void telechargerFixes() { envoyerFichier(journal::FICHIER_FIXES); }  // cellules fixes

void effacer() {
    journal::effacer();
    etat();
}

}  // namespace

void demarrer(const ActionsTracker& actions) {
    actions_ = actions;

    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_NOM, WIFI_MOT_DE_PASSE);
    WiFi.setSleep(false);  // page plus réactive

    serveur.on("/", HTTP_GET, pageAccueil);
    serveur.on("/etat", HTTP_GET, etat);
    serveur.on("/lancer", HTTP_POST, lancer);
    serveur.on("/arreter", HTTP_POST, arreter);
    serveur.on("/servos", HTTP_POST, servos);
    serveur.on("/position0", HTTP_POST, positionZero);
    serveur.on("/test_production", HTTP_POST, testProduction);
    serveur.on("/test_reset", HTTP_POST, resetTest);
    serveur.on("/mesures.csv", HTTP_GET, telecharger);
    serveur.on("/mesures_fixes.csv", HTTP_GET, telechargerFixes);
    serveur.on("/effacer", HTTP_POST, effacer);
    serveur.onNotFound(pageAccueil);
    serveur.begin();

    Serial.printf("# WiFi \"%s\" (mot de passe \"%s\") -> page http://%s\n",
                  WIFI_NOM, WIFI_MOT_DE_PASSE, WiFi.softAPIP().toString().c_str());
}

void traiter() {
    serveur.handleClient();
}

}  // namespace serveur_web
