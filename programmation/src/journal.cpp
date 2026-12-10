#include "journal.h"
#include "reglages.h"
#include <Arduino.h>
#include <LittleFS.h>

namespace journal {

namespace {

constexpr size_t MARGE_OCTETS = 4096;  // on arrête d'écrire avant que la mémoire soit pleine

bool memoireOk_ = false;
bool memoirePleineSignalee_ = false;
char   commande_[33];
size_t longueurCommande_ = 0;

// Occupation de la mémoire, gardée en cache : usedBytes() parcourt tout le
// système de fichiers (lent), on ne la relit qu'après une écriture/effacement.
size_t total_   = 0;
size_t utilise_ = 0;
void majOccupation() { utilise_ = LittleFS.usedBytes(); }

void afficherInfo() {
    Serial.printf("# Mémoire : %u / %u ko utilisés (environ %u jours restants)\n",
                  utilise_ / 1024, total_ / 1024,
                  (total_ - utilise_) / (1440 * 200));  // ~130 + ~70 octets par minute (2 fichiers)
}

void lireFichier(const char* fichier) {
    File f = LittleFS.open(fichier, "r");
    if (!f) {
        Serial.printf("# Aucun fichier %s.\n", fichier);
        return;
    }
    Serial.printf("# ----- DEBUT DU FICHIER %s -----\n", fichier);
    while (f.available()) Serial.write(f.read());
    f.close();
    Serial.printf("# ----- FIN DU FICHIER %s -----\n", fichier);
}

void enregistrer(const char* fichier, const char* ligne) {
    // En simulation on n'enregistre pas, pour ne pas mélanger avec les vraies mesures
    if (!memoireOk_ || reglages::courants().simulation) return;

    if (total_ - utilise_ < MARGE_OCTETS) {
        if (!memoirePleineSignalee_) Serial.println("# ATTENTION : mémoire pleine, enregistrement arrêté.");
        memoirePleineSignalee_ = true;
        return;
    }

    File f = LittleFS.open(fichier, "a");
    if (f) {
        f.println(ligne);
        f.close();  // fermer à chaque fois : rien n'est perdu si le courant est coupé
        majOccupation();
    }
}

void executer(const char* cmd) {
    if (strcmp(cmd, "lire") == 0) {
        lireFichier(FICHIER);
        lireFichier(FICHIER_FIXES);
    } else if (strcmp(cmd, "info") == 0) {
        afficherInfo();
    } else if (strcmp(cmd, "effacer") == 0) {
        effacer();
    } else if (cmd[0] != '\0') {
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
    total_ = LittleFS.totalBytes();
    majOccupation();
    afficherInfo();
}

void ecrire(const char* fichier, const char* ligne) {
    Serial.println(ligne);
    enregistrer(fichier, ligne);
}

void ecrireTous(const char* ligne) {
    Serial.println(ligne);
    enregistrer(FICHIER, ligne);
    enregistrer(FICHIER_FIXES, ligne);
}

bool memoire(size_t& utilise, size_t& total) {
    if (!memoireOk_) return false;
    utilise = utilise_;
    total = total_;
    return true;
}

void effacer() {
    if (memoireOk_) {
        LittleFS.remove(FICHIER);
        LittleFS.remove(FICHIER_FIXES);
        majOccupation();
    }
    memoirePleineSignalee_ = false;
    Serial.println("# Fichiers de mesures effacés.");
}

void ecrireEnTete(const char* fichier, const char* ligne) {
    bool fichierVide = true;
    if (memoireOk_ && LittleFS.exists(fichier)) {
        File f = LittleFS.open(fichier, "r");
        fichierVide = !f || f.size() == 0;
        f.close();
    }
    if (fichierVide) {
        ecrire(fichier, ligne);
    } else {
        Serial.println(ligne);
    }
}

void traiterCommandes() {
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            commande_[longueurCommande_] = '\0';
            executer(commande_);
            longueurCommande_ = 0;
        } else if (c != ' ' && c != '\t' && longueurCommande_ < sizeof(commande_) - 1) {
            commande_[longueurCommande_++] = c;  // espaces ignorés (équivaut à trim)
        }
    }
}

}  // namespace journal
