#include "journal.h"
#include "reglages.h"
#include <Arduino.h>
#include <LittleFS.h>

namespace journal {

namespace {

constexpr size_t MARGE_OCTETS = 4096;  // on arrête d'écrire avant que la mémoire soit pleine

bool memoireOk_ = false;
bool memoirePleineSignalee_ = false;
String commande_;

void afficherInfo() {
    const size_t total = LittleFS.totalBytes();
    const size_t utilise = LittleFS.usedBytes();
    Serial.printf("# Mémoire : %u / %u ko utilisés (environ %u jours restants)\n",
                  utilise / 1024, total / 1024,
                  (total - utilise) / (1440 * 120));  // ~120 octets par ligne, 1 ligne/min
}

void lireFichier() {
    File f = LittleFS.open(FICHIER, "r");
    if (!f) {
        Serial.println("# Aucun fichier de mesures.");
        return;
    }
    Serial.println("# ----- DEBUT DU FICHIER -----");
    while (f.available()) Serial.write(f.read());
    f.close();
    Serial.println("# ----- FIN DU FICHIER -----");
}

void executer(const String& cmd) {
    if (cmd == "lire") {
        lireFichier();
    } else if (cmd == "info") {
        afficherInfo();
    } else if (cmd == "effacer") {
        effacer();
    } else if (cmd.length() > 0) {
        Serial.println("# Commandes : lire | info | effacer");
    }
}

}  // namespace

void demarrer() {
    memoireOk_ = LittleFS.begin(true);  // true : formate la mémoire si elle est vierge
    if (!memoireOk_) {
        Serial.println("# ERREUR : mémoire flash inaccessible, aucun enregistrement.");
        return;
    }
    afficherInfo();
}

void ecrire(const char* ligne) {
    Serial.println(ligne);

    // En simulation on n'enregistre pas, pour ne pas mélanger avec les vraies mesures
    if (!memoireOk_ || reglages::courants().simulation) return;

    if (LittleFS.totalBytes() - LittleFS.usedBytes() < MARGE_OCTETS) {
        if (!memoirePleineSignalee_) Serial.println("# ATTENTION : mémoire pleine, enregistrement arrêté.");
        memoirePleineSignalee_ = true;
        return;
    }

    File f = LittleFS.open(FICHIER, "a");
    if (f) {
        f.println(ligne);
        f.close();  // fermer à chaque fois : rien n'est perdu si le courant est coupé
    }
}

bool memoire(size_t& utilise, size_t& total) {
    if (!memoireOk_) return false;
    utilise = LittleFS.usedBytes();
    total = LittleFS.totalBytes();
    return true;
}

void effacer() {
    if (memoireOk_) LittleFS.remove(FICHIER);
    memoirePleineSignalee_ = false;
    Serial.println("# Fichier de mesures effacé.");
}

void ecrireEnTete(const char* ligne) {
    bool fichierVide = true;
    if (memoireOk_ && LittleFS.exists(FICHIER)) {
        File f = LittleFS.open(FICHIER, "r");
        fichierVide = !f || f.size() == 0;
        f.close();
    }
    if (fichierVide) {
        ecrire(ligne);
    } else {
        Serial.println(ligne);
    }
}

void traiterCommandes() {
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            commande_.trim();
            executer(commande_);
            commande_ = "";
        } else if (commande_.length() < 32) {
            commande_ += c;
        }
    }
}

}  // namespace journal
