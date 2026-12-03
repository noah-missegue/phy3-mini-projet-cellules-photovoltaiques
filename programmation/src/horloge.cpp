#include "horloge.h"
#include "reglages.h"

namespace horloge {

namespace {

bool     reglee_   = false;
time_t   departUtc_ = 0;  // instant (UTC) de départ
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

time_t decalage_s() {
    return static_cast<time_t>(reglages::courants().decalageUtc_h * 3600);
}

}  // namespace

bool lireDateHeure(const char* texte, time_t& local) {
    int a, mo, j, h, mi, s;
    if (sscanf(texte, "%d-%d-%d %d:%d:%d", &a, &mo, &j, &h, &mi, &s) != 6) return false;
    if (a < 2000 || a > 2100 || mo < 1 || mo > 12 || j < 1 || j > 31 ||
        h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) return false;
    local = static_cast<time_t>(joursDepuis1970(a, mo, j)) * 86400 + h * 3600 + mi * 60 + s;
    return true;
}

void regler(time_t departLocal) {
    departUtc_ = departLocal - decalage_s();
    departMs_  = millis();
    dernierMs_ = departMs_;
    debordements_ = 0;
    reglee_ = true;
}

bool estReglee() { return reglee_; }

time_t maintenantUtc() {
    const uint32_t ms = millis();
    if (ms < dernierMs_) ++debordements_;
    dernierMs_ = ms;
    const uint64_t ecouleMs = (debordements_ << 32) + ms - departMs_;
    const Reglages& r = reglages::courants();
    const double facteur = r.simulation ? r.facteurSimulation : 1.0;
    return departUtc_ + static_cast<time_t>(ecouleMs / 1000.0 * facteur);
}

String formaterLocal(time_t instant) {
    const time_t local = instant + decalage_s();
    struct tm t;
    gmtime_r(&local, &t);
    char texte[24];
    strftime(texte, sizeof(texte), "%Y-%m-%d %H:%M:%S", &t);
    return String(texte);
}

int jourLocal(time_t instant) {
    return static_cast<int>((instant + decalage_s()) / 86400);
}

}  // namespace horloge
