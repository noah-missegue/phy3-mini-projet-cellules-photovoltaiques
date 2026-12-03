#pragma once
// =============================================================================
//  CONFIGURATION DU TRACKER SOLAIRE
//  Tous les paramètres à adapter au montage sont regroupés ici.
// =============================================================================
#include <cstdint>

// -----------------------------------------------------------------------------
// 1. Réseau WiFi créé par l'ESP32 (page de commande : http://192.168.4.1)
//    Se connecter à ce réseau avec un téléphone ou une tablette.
// -----------------------------------------------------------------------------
constexpr const char* WIFI_NOM          = "Tracker-Solaire";
constexpr const char* WIFI_MOT_DE_PASSE = "soleil2026";  // au moins 8 caractères

// -----------------------------------------------------------------------------
// 2. Valeurs PAR DÉFAUT des réglages
//    Elles se modifient ensuite depuis la page web, qui les garde en mémoire
//    (même après une coupure de courant). La date et l'heure se donnent
//    uniquement depuis la page web, au moment de lancer le tracker.
// -----------------------------------------------------------------------------
constexpr double LATITUDE_DEG       = 46.5197;  // + Nord / - Sud     (ex. Lausanne)
constexpr double LONGITUDE_DEG      = 6.6323;   // + Est  / - Ouest
constexpr double DECALAGE_UTC_H     = 1.0;      // Suisse : +1 en hiver, +2 en été
constexpr double SIMULATION_FACTEUR = 600.0;    // simulation : 1 s réelle = 10 min simulées

// -----------------------------------------------------------------------------
// 3. Servomoteurs (servos standard 0..180°)
// -----------------------------------------------------------------------------
constexpr int PIN_SERVO_AZIMUT      = 18;  // rotation du tracker sur lui-même
constexpr int PIN_SERVO_INCLINAISON = 19;  // rotation des panneaux

constexpr int SERVO_IMPULSION_MIN_US = 500;   // impulsion pour 0°
constexpr int SERVO_IMPULSION_MAX_US = 2400;  // impulsion pour 180°

// Cap (0 = Nord, 90 = Est, 180 = Sud, 270 = Ouest) vers lequel regarde le
// tracker quand le servo d'azimut est à 0°. Le servo couvre [cap, cap+180°] ;
// le reste du ciel est atteint en "retournant" les panneaux (inclinaison > 90°).
constexpr double AZIMUT_REFERENCE_DEG = 90.0;

// +1 si un angle de servo croissant fait tourner le tracker dans le sens
// horaire vu de dessus (Est -> Sud -> Ouest), -1 sinon.
constexpr int SENS_AZIMUT = +1;

// Convention d'inclinaison du servo des panneaux :
//    0°  = panneaux face à l'horizon, côté "avant" du tracker
//    90° = panneaux à plat, face au ciel (zénith)
//   180° = panneaux face à l'horizon, côté "arrière"
// Mettre à true si le servo est monté dans l'autre sens.
constexpr bool INCLINAISON_INVERSEE = false;

// Corrections d'étalonnage mécanique (degrés ajoutés à la consigne)
constexpr double CORRECTION_AZIMUT_DEG      = 0.0;
constexpr double CORRECTION_INCLINAISON_DEG = 0.0;

// Vitesse maximale de déplacement des servos (évite les à-coups)
constexpr double VITESSE_SERVO_DEG_S = 20.0;

// En dessous de cette élévation du soleil, le tracker se met en position nuit
constexpr double ELEVATION_MIN_SUIVI_DEG = 0.0;
constexpr double NUIT_AZIMUT_SERVO_DEG      = 0.0;   // tracker vers l'Est (lever)
constexpr double NUIT_INCLINAISON_SERVO_DEG = 90.0;  // panneaux à plat

// -----------------------------------------------------------------------------
// 4. Mesure de l'énergie des 4 panneaux
//    Cellules sol-expert : 0.5 V / 850 mA au point de puissance max (~0.43 W).
//    Chaque panneau débite dans une résistance de charge R ≈ 0.5 / 0.85 ≈ 0.6 Ohm.
//    La tension aux bornes est lue directement par l'ADC (à travers une résistance
//    de protection de 10 kOhm), en plage 0 dB (~0..0.95 V) pour plus de précision :
//    elle doit rester sous 0.95 V, sinon la mesure plafonne.
//    P = U^2 / R, et E = intégrale de P dt.
//    Utiliser uniquement les broches ADC1 (32..39) : l'ADC2 est inutilisable avec le WiFi.
// -----------------------------------------------------------------------------
constexpr int    NB_PANNEAUX = 4;
constexpr int    PINS_PANNEAUX[NB_PANNEAUX] = {34, 35, 32, 33};
constexpr double RAPPORT_DIVISEUR      = 1.0;   // 1.0 = sans pont diviseur ; sinon (R1 + R2) / R2
constexpr double RESISTANCE_CHARGE_OHM = 0.56;  // R de charge (valeur MESURÉE), >= 1 W
constexpr int    ECHANTILLONS_ADC      = 16;    // moyenne pour réduire le bruit

// -----------------------------------------------------------------------------
// 5. Cadencement (en temps réel)
// -----------------------------------------------------------------------------
constexpr uint32_t PERIODE_MESURE_MS = 1000;   // mesure + intégration de l'énergie
constexpr uint32_t PERIODE_SUIVI_MS  = 30000;  // recalcul de la position du soleil
constexpr uint32_t PERIODE_LOG_MS    = 60000;  // ligne CSV sur le port série
