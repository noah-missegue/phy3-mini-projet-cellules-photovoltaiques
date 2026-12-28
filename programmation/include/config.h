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
constexpr int PIN_SERVO_INCLINAISON = 17;  // rotation des panneaux (pas 19/20 : port USB du S3)

constexpr int SERVO_IMPULSION_MIN_US = 500;   // impulsion pour 0°
constexpr int SERVO_IMPULSION_MAX_US = 2400;  // impulsion pour 180°

// Cap (0 = Nord, 90 = Est, 180 = Sud, 270 = Ouest) vers lequel regarde le
// tracker quand le servo d'azimut est à 0°. Sur la planche, les cellules fixes
// sont à l'EST du tracker : servo à 0° = dos aux cellules fixes = Ouest,
// 90° = Sud, 180° = vers les cellules fixes = Est.
// Le servo couvre la moitié sud du ciel ; le reste est atteint en "retournant"
// les panneaux (inclinaison > 90°).
constexpr double AZIMUT_REFERENCE_DEG = 270.0;

// +1 si un angle de servo croissant fait tourner le tracker dans le sens
// horaire vu de dessus (Est -> Sud -> Ouest), -1 sinon (SG90 axe vers le haut).
constexpr int SENS_AZIMUT = -1;

// Convention d'inclinaison du servo des panneaux :
//    0°  = panneaux face à l'horizon, côté "avant" du tracker
//    90° = panneaux à plat, face au ciel (zénith)
//   180° = panneaux face à l'horizon, côté "arrière"
// Mettre à true si le servo est monté dans l'autre sens.
constexpr bool INCLINAISON_INVERSEE = false;

// Étalonnage mécanique, appliqué au moment de commander les servos (suivi,
// simulation, Test moteurs et position 0).
//
// Rotation : le servo ne tourne pas exactement de l'angle demandé, et pas de la même
// façon des deux côtés. On donne donc 3 points mesurés par rapport à la planche :
//   { direction réelle du tracker, angle envoyé au servo }   (0 = Ouest, 90 = Sud, 180 = Est)
// Entre les points (et un peu au-delà), le programme calcule l'angle à envoyer.
// Les directions doivent être dans l'ordre croissant.
// Mesures du 26.12.2026 : il manquait 5° pour l'Est, 20° pour l'Ouest, Milieu juste.
constexpr double ETALONNAGE_AZIMUT[3][2] = {
    { 20.0,   1.0},  // côté Ouest
    { 90.0,  81.0},  // Milieu (Sud)
    {175.0, 171.0},  // côté Est
};
// Inclinaison : simple décalage (degrés ajoutés à l'angle)
constexpr double CORRECTION_INCLINAISON_DEG = 0.0;

// Vitesse maximale de déplacement des servos (évite les à-coups)
constexpr double VITESSE_SERVO_DEG_S = 20.0;
// Vitesse du premier retour en position 0, à la mise sous tension (plus lente)
constexpr double VITESSE_DEMARRAGE_DEG_S = 8.0;

// En dessous de cette élévation du soleil (nuit), le tracker se met en position 0.
// C'est aussi sa position au démarrage, en attente et après Arrêter.
constexpr double ELEVATION_MIN_SUIVI_DEG = 0.0;
constexpr double ZERO_AZIMUT_SERVO_DEG      = 180.0;  // tracker vers l'Est (lever), côté cellules fixes
constexpr double ZERO_INCLINAISON_SERVO_DEG = 0.0;    // panneaux face à l'horizon, vers l'avant
// Délai après l'arrivée en position 0 avant de couper le signal des servos : sans signal,
// ils ne forcent plus (bruit, chauffe). Il revient tout seul au prochain mouvement.
constexpr uint32_t DELAI_COUPURE_SERVOS_MS = 2000;

// -----------------------------------------------------------------------------
// 4. Mesure de l'énergie des 4 panneaux
//    Cellules sol-expert : 0.5 V / 850 mA au point de puissance max (~0.43 W).
//    Chaque panneau débite dans une résistance de charge R = 1 Ohm (l'idéal serait
//    0.5 / 0.85 ≈ 0.6 Ohm, mais 1 Ohm est la plus petite valeur disponible).
//    La tension aux bornes de R est lue directement par l'ADC (fil direct, aucun
//    composant entre R et la broche), en plage 0 dB (~0..0.95 V) pour plus de
//    précision : elle doit rester sous 0.95 V, sinon la mesure plafonne.
//    Le bas de chaque R va au bornier GND commun (voir hardware/schema_cablage.html).
//    P = U^2 / R, et E = intégrale de P dt.
//    ESP32-S3 : utiliser uniquement les broches ADC1 (GPIO 1..10) ;
//    l'ADC2 (GPIO 11..20) est inutilisable avec le WiFi.
// -----------------------------------------------------------------------------
constexpr int    NB_PANNEAUX = 4;
constexpr int    PINS_PANNEAUX[NB_PANNEAUX] = {4, 5, 6, 7};
constexpr double RAPPORT_DIVISEUR      = 1.0;   // 1.0 = sans pont diviseur ; sinon (R1 + R2) / R2
// R de charge de chaque panneau (1, 2, 3, 4), >= 1 W. Remplacer 1.0 par la
// valeur MESURÉE au multimètre de chaque résistance.
constexpr double RESISTANCES_CHARGE_OHM[NB_PANNEAUX] = {1.0, 1.0, 1.0, 1.0};
constexpr int    ECHANTILLONS_ADC      = 32;    // moyenne pour réduire le bruit (32 à 64)

// -----------------------------------------------------------------------------
// 4b. Cellules FIXES (référence, ne bougent pas)
//    Deux cellules identiques, posées à plat (ou à l'inclinaison choisie) à côté
//    du tracker, câblées exactement comme les panneaux mobiles (R charge, fil
//    direct vers une broche ADC1, bas de R au bornier GND).
//    Pour comparer avec les 4 panneaux mobiles, la puissance et l'énergie de
//    chaque cellule fixe sont multipliées par FACTEUR_CELLULES_FIXES avant
//    l'enregistrement : 2 cellules x 2 = 4 panneaux fixes équivalents.
//    Elles ont leur propre colonne dans mesures.csv.
// -----------------------------------------------------------------------------
constexpr int    NB_CELLULES_FIXES = 2;
constexpr int    PINS_CELLULES_FIXES[NB_CELLULES_FIXES] = {8, 9};
// R de charge mesurée de chaque cellule fixe (F1, F2)
constexpr double RESISTANCES_FIXES_OHM[NB_CELLULES_FIXES] = {1.0, 1.0};
constexpr double FACTEUR_CELLULES_FIXES = 4.0 / NB_CELLULES_FIXES;  // = 2

// -----------------------------------------------------------------------------
// 4c. Consommation du tracker (énergie tirée à l'alimentation)
//    Même principe que les cellules : les fils marron des 2 servos passent par
//    une R mesure de 1 Ohm avant le bornier GND, et le haut de R mesure va
//    directement à une broche ADC1 (plage 0 dB, ~0..0.95 V, donc I <= ~0.95 A).
//    I = U / R_mesure ;  P = U_alim x (I + COURANT_ESP32_A) ;  E = intégrale de P dt
//    U_alim (tension réglée sur l'alimentation) s'entre sur la page web au
//    lancement du suivi du soleil ou du test de production. Pas de mesure en simulation.
// -----------------------------------------------------------------------------
constexpr int    PIN_CONSO          = 1;     // haut de R mesure (ADC1)
constexpr double R_MESURE_CONSO_OHM = 1.0;   // valeur MESURÉE de R mesure
// Courant de l'ESP32 seul (WiFi actif), qui ne passe pas par R mesure :
// le mesurer une fois au multimètre en série sur le fil +5 V de la broche 5V.
constexpr double COURANT_ESP32_A    = 0.10;
constexpr double TENSION_ALIM_V     = 5.0;   // valeur proposée par défaut sur la page

// -----------------------------------------------------------------------------
// 5. Cadencement (en temps réel)
// -----------------------------------------------------------------------------
constexpr uint32_t PERIODE_MESURE_MS = 1000;   // mesure + intégration de l'énergie
constexpr uint32_t PERIODE_SUIVI_MS  = 30000;  // recalcul de la position du soleil
constexpr int      PERIODE_LOG_S     = 60;     // une ligne CSV toutes les minutes, aux minutes rondes
