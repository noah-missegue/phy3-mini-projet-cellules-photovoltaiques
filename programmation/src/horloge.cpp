#include "horloge.h"
#include "config.h"

namespace horloge {

namespace {

time_t   departUtc_ = 0;  // instant (UTC) correspondant à DATE_HEURE_DEPART
uint32_t departMs_  = 0;  // valeur de millis() à cet instant
uint32_t dernierMs_ = 0;
uint64_t debordements_ = 0;  // millis() repasse à 0 tous les ~49 jours

// Nombre de jours depuis le 1er janvier 1970 (algorithme de H. Hinnant)
long joursDepuis1970(int annee, int mois, int jour) {
    annee -= mois <= 2;
    const long ere = (annee >= 0 ? annee : annee - 399) / 400;
    const long aDansEre = annee - ere * 400;
    const long jDansAnnee = (153 * (mois + (mois > 2 ? -3 : 9)) + 2) / 5 + jour - 1;
    const long jDansEre = aDansEre * 365 + aDansEre / 4 - aDansEre / 100 + jDansAnnee;
    return ere * 146097 + jDansEre - 719468;
}

}  // namespace

void demarrer() {
    int a = 2026, mo = 1, j = 1, h = 0, mi = 0, s = 0;
    sscanf(DATE_HEURE_DEPART, "%d-%d-%d %d:%d:%d", &a, &mo, &j, &h, &mi, &s);

    const time_t departLocal = static_cast<time_t>(joursDepuis1970(a, mo, j)) * 86400
                             + h * 3600 + mi * 60 + s;
    departUtc_ = departLocal - static_cast<time_t>(DECALAGE_UTC_H * 3600);
    departMs_  = millis();
    dernierMs_ = departMs_;

    Serial.printf("# Heure de départ : %s (UTC%+.1f)\n", DATE_HEURE_DEPART, DECALAGE_UTC_H);
    if (SIMULATION) Serial.printf("# MODE SIMULATION : temps accéléré x%.0f\n", SIMULATION_FACTEUR);
}

time_t maintenantUtc() {
    const uint32_t ms = millis();
    if (ms < dernierMs_) ++debordements_;
    dernierMs_ = ms;
    const uint64_t ecouleMs = (debordements_ << 32) + ms - departMs_;
    const double facteur = SIMULATION ? SIMULATION_FACTEUR : 1.0;
    return departUtc_ + static_cast<time_t>(ecouleMs / 1000.0 * facteur);
}

String formaterLocal(time_t instant) {
    const time_t local = instant + static_cast<time_t>(DECALAGE_UTC_H * 3600);
    struct tm t;
    gmtime_r(&local, &t);
    char texte[24];
    strftime(texte, sizeof(texte), "%Y-%m-%d %H:%M:%S", &t);
    return String(texte);
}

int jourLocal(time_t instant) {
    const time_t local = instant + static_cast<time_t>(DECALAGE_UTC_H * 3600);
    return static_cast<int>(local / 86400);
}

}  // namespace horloge
