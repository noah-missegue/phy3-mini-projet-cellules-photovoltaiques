# Tracker solaire : mode d'emploi

Tous les réglages se trouvent dans `include/config.h`. Il n'y a rien d'autre à modifier.

## 1. Câblage

| Élément | Broche ESP32 |
|---|---|
| Servo de rotation (azimut) | 18 |
| Servo des panneaux (inclinaison) | 19 |
| Panneaux 1 à 4 (+ du panneau, via une résistance de protection de 10 kΩ) | 34, 35, 32, 33 |

- Une seule alimentation 5 V (powerbank, ≥ 2 A) alimente les servos **et** l'ESP32, par sa broche **5V (VIN)**, jamais par la broche 3V3. Le port USB ne sert plus qu'à brancher le PC.
- Tirer des fils séparés depuis l'alimentation vers l'ESP32 et vers les servos, et mettre un condensateur de 1000 µF sur le 5 V près des servos : sinon, le pic de courant des servos peut faire redémarrer l'ESP32.
- Relier toutes les masses (GND) entre elles.
- Le schéma complet est dans `mecanique/schema_cablage.html` (ou `.svg`).
- Chaque panneau débite dans une résistance de charge R, branchée directement entre son + et son −.
- Le − de chaque panneau va au GND de l'ESP32. Le + va à sa broche à travers une résistance de 10 kΩ, qui protège l'ESP32 si R se débranche.
- Sous charge et en plein soleil, la tension aux bornes de R doit rester **inférieure à 3,1 V**, sinon la mesure plafonne et la puissance est fausse. Le vérifier au multimètre. Si elle dépasse, diminuer R (par exemple 4,7 Ω).

## 2. Logiciel

1. Installer l'extension **PlatformIO** dans VS Code.
2. Ouvrir le dossier `programmation/`.
3. Cliquer sur **Upload** (→) pour téléverser.
4. Le **Serial Monitor** (115200 bauds) sert à voir les données en direct et à taper les commandes `lire`, `info` et `effacer` (voir la partie 6).

## 3. Réglages (`config.h`)

| Paramètre | Rôle |
|---|---|
| `LATITUDE_DEG`, `LONGITUDE_DEG` | Position du tracker (+ pour Nord / Est) |
| `DATE_HEURE_DEPART` | Heure locale au moment où l'on allume l'ESP32 |
| `DECALAGE_UTC_H` | Décalage avec l'heure UTC : 1 en hiver, 2 en été |
| `RAPPORT_DIVISEUR` | 1.0 sans pont diviseur (montage actuel). Avec un pont : (R1+R2)/R2 |
| `RESISTANCE_CHARGE_OHM` | Valeur de la résistance de charge R |

⚠ L'ESP32 ne garde pas l'heure en mémoire. Après un reset ou une coupure de courant, il repart de `DATE_HEURE_DEPART`. Il faut alors corriger cette heure et téléverser de nouveau. Les mesures déjà enregistrées sont conservées.

## 4. Étalonnage mécanique (une seule fois)

Convention des servos :
- **Rotation** : servo à 0° = tracker tourné vers `AZIMUT_REFERENCE_DEG` (90 = Est, par défaut).
- **Inclinaison** : 0° = panneaux face à l'horizon vers l'avant, 90° = panneaux à plat, 180° = panneaux face à l'horizon vers l'arrière.

Procédure :
1. Monter le tracker pour que le servo de rotation à 0° regarde vers l'**Est** (utiliser une boussole).
2. Si l'angle croissant ne fait pas tourner le tracker Est → Sud → Ouest, mettre `SENS_AZIMUT = -1`.
3. Si l'inclinaison est inversée (0° vers l'arrière), mettre `INCLINAISON_INVERSEE = true`.
4. Corriger les petits décalages avec `CORRECTION_AZIMUT_DEG` et `CORRECTION_INCLINAISON_DEG`.

## 5. Tester avec la simulation

1. Mettre `SIMULATION = true`.
2. Choisir un départ avant le lever du soleil, par exemple `"2026-06-21 04:00:00"` avec `DECALAGE_UTC_H = 2.0`.
3. Téléverser. Une journée défile en environ 2,5 minutes (×600).

Ce qui est attendu en été :
- Le tracker suit le soleil du nord-est vers le sud, puis vers le nord-ouest.
- Il fait un demi-tour avec bascule des panneaux vers 9h et vers 18h. C'est normal : les servos ne couvrent que 180°.
- Il se met en position nuit (vers l'Est, panneaux à plat) après le coucher du soleil.

En simulation, **l'énergie affichée n'a pas de sens.**

## 6. Mesure réelle (sans PC)

1. **Le matin** : mettre `SIMULATION = false` et régler `DATE_HEURE_DEPART` sur l'heure du branchement. Téléverser, brancher l'alimentation 5 V sur la broche VIN, puis débrancher le PC.
2. **Pendant la journée** : le tracker suit le soleil et enregistre une ligne CSV par minute dans sa mémoire flash :
   `heure, azimut et élévation du soleil, angles des servos, U et P de chaque panneau, P totale, E totale (Wh)`.
   Le fichier n'est pas perdu si le courant est coupé. La mémoire peut contenir plusieurs jours de mesures.
3. **Le soir** : brancher l'ESP32 au PC **sans couper l'alimentation** (la plupart des cartes DevKit ont une diode qui le permet ; sinon, débrancher d'abord le +5 V de VIN, les mesures restent en mémoire), ouvrir le Serial Monitor et taper :

   | Commande | Effet |
   |---|---|
   | `lire` | affiche tout le fichier de mesures |
   | `info` | place utilisée et nombre de jours restants |
   | `effacer` | supprime les mesures (**seulement après les avoir récupérées**) |

   Ce qu'affiche `lire` est enregistré automatiquement dans `programmation/platformio-device-monitor-<date>.log`. Garder les lignes entre `DEBUT` et `FIN`, puis enregistrer le fichier en `.csv`.
4. **Énergie de la journée** : c'est la dernière valeur de `E_tot_Wh`. Si le tracker tourne encore à minuit, il écrit aussi un bilan (`# Panneau 1 : ... Wh`), puis remet les compteurs à zéro.

⚠ Un reset (bouton EN, coupure de courant ou nouveau téléversement) fait repartir l'heure de `DATE_HEURE_DEPART`. Une ligne `# Démarrage à ...` dans le fichier signale ce redémarrage : les heures qui suivent sont alors fausses.
En simulation, rien n'est enregistré en mémoire.

Calcul : P = U²/R, mesurée chaque seconde, et E = ∫P dt (méthode des trapèzes).
