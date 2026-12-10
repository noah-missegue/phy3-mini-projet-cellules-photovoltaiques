#include "position_soleil.h"
#include <cmath>

namespace {

constexpr double PI_ = 3.14159265358979323846;
inline double rad(double deg) { return deg * PI_ / 180.0; }
inline double deg(double rad) { return rad * 180.0 / PI_; }

// Réfraction atmosphérique (formule de Bennett) : le soleil paraît plus haut
// qu'il ne l'est réellement, surtout près de l'horizon.
double refraction_deg(double elevationVraie) {
    if (elevationVraie < -1.0) return 0.0;
    double r_arcmin = 1.02 / std::tan(rad(elevationVraie + 10.3 / (elevationVraie + 5.11)));
    return r_arcmin / 60.0;
}

}  // namespace

PositionSoleil calculerPositionSoleil(time_t instantUtc, double latitudeDeg, double longitudeDeg) {
    // --- Temps : jour julien et siècles juliens depuis J2000 ---
    const double jourJulien = instantUtc / 86400.0 + 2440587.5;
    const double T = (jourJulien - 2451545.0) / 36525.0;

    // --- Orbite apparente du soleil ---
    const double L0 = std::fmod(280.46646 + T * (36000.76983 + T * 0.0003032), 360.0);  // longitude moyenne
    const double M  = 357.52911 + T * (35999.05029 - 0.0001537 * T);                  // anomalie moyenne
    const double e  = 0.016708634 - T * (0.000042037 + 0.0000001267 * T);             // excentricité

    const double sinM = std::sin(rad(M));
    const double C = sinM * (1.914602 - T * (0.004817 + 0.000014 * T))
                   + std::sin(rad(2 * M)) * (0.019993 - 0.000101 * T)
                   + std::sin(rad(3 * M)) * 0.000289;                                 // équation du centre

    const double omega  = 125.04 - 1934.136 * T;
    const double lambda = L0 + C - 0.00569 - 0.00478 * std::sin(rad(omega));         // longitude apparente

    // --- Obliquité de l'écliptique et déclinaison ---
    const double eps0 = 23.0 + (26.0 + (21.448 - T * (46.815 + T * (0.00059 - T * 0.001813))) / 60.0) / 60.0;
    const double eps  = eps0 + 0.00256 * std::cos(rad(omega));
    const double declinaison = deg(std::asin(std::sin(rad(eps)) * std::sin(rad(lambda))));

    // --- Équation du temps (minutes) ---
    const double tanDemiEps = std::tan(rad(eps / 2.0));
    const double y = tanDemiEps * tanDemiEps;
    const double equationTemps = 4.0 * deg(
          y * std::sin(rad(2 * L0))
        - 2 * e * sinM
        + 4 * e * y * sinM * std::cos(rad(2 * L0))
        - 0.5 * y * y * std::sin(rad(4 * L0))
        - 1.25 * e * e * std::sin(rad(2 * M)));

    // --- Angle horaire ---
    const double minutesUtc = std::fmod(static_cast<double>(instantUtc), 86400.0) / 60.0;
    const double tempsSolaireVrai = std::fmod(minutesUtc + equationTemps + 4.0 * longitudeDeg + 1440.0, 1440.0);
    double angleHoraire = tempsSolaireVrai / 4.0 - 180.0;  // 0 à midi solaire
    if (angleHoraire < -180.0) angleHoraire += 360.0;

    // --- Coordonnées horizontales ---
    const double lat = rad(latitudeDeg), dec = rad(declinaison), H = rad(angleHoraire);

    double cosZenith = std::sin(lat) * std::sin(dec) + std::cos(lat) * std::cos(dec) * std::cos(H);
    if (cosZenith > 1.0) cosZenith = 1.0;
    if (cosZenith < -1.0) cosZenith = -1.0;
    const double elevationVraie = 90.0 - deg(std::acos(cosZenith));

    double azimut = deg(std::atan2(std::sin(H),
                                   std::cos(H) * std::sin(lat) - std::tan(dec) * std::cos(lat))) + 180.0;
    azimut = std::fmod(azimut + 360.0, 360.0);

    return {azimut, elevationVraie + refraction_deg(elevationVraie)};
}
