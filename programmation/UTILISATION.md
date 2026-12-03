# Tracker solaire : mode d'emploi

Le tracker se commande depuis un téléphone (partie 3). Les réglages du montage se trouvent dans `include/config.h`.

## 1. Câblage

| Élément | Broche ESP32 |
|---|---|
| Servo de rotation (azimut) | 18 |
| Servo des panneaux (inclinaison) | 19 |
| Panneaux 1 à 4 (haut de R charge, via une résistance de protection de 10 kΩ) | 34, 35, 32, 33 |

- Une seule alimentation 5 V (powerbank, ≥ 2 A) alimente les servos **et** l'ESP32, par sa broche **5V (VIN)**, jamais par la broche 3V3. Le port USB ne sert plus qu'à brancher le PC.
- Tirer des fils séparés depuis l'alimentation vers l'ESP32 et vers les servos, et mettre un condensateur de 1000 µF sur le 5 V près des servos : sinon, le pic de courant des servos peut faire redémarrer l'ESP32.
- Relier toutes les masses (GND) entre elles.
- Le schéma complet est dans `mecanique/schema_cablage.html` (ou `.svg`).
- Chaque panneau débite dans une résistance de charge R, branchée directement entre son + et son −.
- La tension se prend aux bornes de R : le bas de R va au GND de l'ESP32, le haut de R va à sa broche à travers une résistance de 10 kΩ (protection si R se débranche).
- Cellules sol-expert : 0,5 V / 850 mA (≈ 0,43 W). R de charge ≈ 0,5 / 0,85 ≈ **0,56 Ω, au moins 1 W** (elle chauffe). Avec 10 Ω, la cellule ne fournirait que ~6 % de sa puissance.
- R est si faible que les fils comptent : la souder au plus court sur la cellule, et prendre la tension (fil vers la broche) **directement aux bornes de R**.
- L'ADC lit de 0 à 0,95 V : la tension aux bornes de R doit rester **inférieure à 0,95 V** (c'est le cas avec une cellule de 0,5 V, même à vide).

## 2. Logiciel

1. Installer l'extension **PlatformIO** dans VS Code.
2. Ouvrir le dossier `programmation/`.
3. Cliquer sur **Upload** (→) pour téléverser.
4. Le **Serial Monitor** (115200 bauds) reste utile pour voir les données en direct et taper les commandes `lire`, `info` et `effacer` (voir la partie 7), mais il n'est plus nécessaire : tout se commande depuis la page web.

## 3. Commander le tracker depuis un téléphone ou une tablette

L'ESP32 crée son propre réseau WiFi, sans internet.

1. Alimenter l'ESP32. Au démarrage il est **en attente** : position nuit, aucun suivi.
2. Sur le téléphone, se connecter au WiFi **`Tracker-Solaire`**, mot de passe **`soleil2026`**.
   Si le téléphone signale « pas d'accès internet », choisir de **rester connecté**. Si la page ne s'ouvre pas, couper les données mobiles.
3. Ouvrir **http://192.168.4.1** dans le navigateur.
4. Choisir le mode, vérifier les réglages, puis appuyer sur **Lancer** :

   | Champ | Mode suivi du soleil | Mode simulation |
   |---|---|---|
   | Date / heure | Cocher « Utiliser l'heure du téléphone » (conseillé), ou les saisir | Date et heure de **départ** de la journée simulée |
   | Latitude, longitude | Position du tracker (+ pour Nord / Est) | idem |
   | Décalage UTC | Rempli automatiquement d'après le téléphone (1 en hiver, 2 en été) | idem, pour la date choisie |
   | Accélération | — | 600 = 1 s réelle pour 10 min simulées |

5. La partie **En direct** affiche l'heure du tracker, la position du soleil, les angles des servos (actuel → consigne) et, pour chaque panneau, U, P et E. La page se rafraîchit toutes les 2 s.
6. **Arrêter** remet le tracker en position nuit et écrit le bilan dans le fichier. Appuyer de nouveau sur **Lancer** démarre une nouvelle série et remet l'énergie à zéro.

**Une fois lancé, le téléphone n'est plus nécessaire.** On peut se déconnecter, éteindre le téléphone ou s'en aller : le suivi (ou la simulation) continue tout seul dans l'ESP32. On peut se reconnecter à tout moment pour voir l'état. La simulation tourne jusqu'à ce qu'on appuie sur **Arrêter**.

La latitude, la longitude, le décalage UTC, le mode et l'accélération sont **gardés en mémoire**, même après une coupure de courant. L'heure, elle, ne l'est pas.

⚠ Après un reset ou une coupure de courant, l'ESP32 revient **en attente** (il ne connaît plus l'heure). Il faut se reconnecter et appuyer de nouveau sur **Lancer**. Les mesures déjà enregistrées sont conservées.

## 4. Réglages fixes (`config.h`)

| Paramètre | Rôle |
|---|---|
| `WIFI_NOM`, `WIFI_MOT_DE_PASSE` | Nom et mot de passe du réseau WiFi (8 caractères minimum) |
| `LATITUDE_DEG`, `LONGITUDE_DEG`, `DECALAGE_UTC_H`, `SIMULATION_FACTEUR` | Valeurs **par défaut** de la page web (utilisées tant que rien n'a été lancé) |
| `RAPPORT_DIVISEUR` | 1.0 sans pont diviseur (montage actuel). Avec un pont : (R1+R2)/R2 |
| `RESISTANCE_CHARGE_OHM` | Valeur **mesurée** de R (0,56 par défaut). Une erreur de 0,05 Ω fausse P de ~10 % |

## 5. Étalonnage mécanique (une seule fois)

Convention des servos :
- **Rotation** : servo à 0° = tracker tourné vers `AZIMUT_REFERENCE_DEG` (90 = Est, par défaut).
- **Inclinaison** : 0° = panneaux face à l'horizon vers l'avant, 90° = panneaux à plat, 180° = panneaux face à l'horizon vers l'arrière.

Procédure :
1. Monter le tracker pour que le servo de rotation à 0° regarde vers l'**Est** (utiliser une boussole).
2. Si l'angle croissant ne fait pas tourner le tracker Est → Sud → Ouest, mettre `SENS_AZIMUT = -1`.
3. Si l'inclinaison est inversée (0° vers l'arrière), mettre `INCLINAISON_INVERSEE = true`.
4. Corriger les petits décalages avec `CORRECTION_AZIMUT_DEG` et `CORRECTION_INCLINAISON_DEG`.

## 6. Tester avec la simulation

1. Sur la page web, choisir **Simulation**.
2. Choisir un départ avant le lever du soleil, par exemple le 21 juin à 04:00:00 (le décalage UTC passe tout seul à 2).
3. Appuyer sur **Lancer**. Une journée défile en environ 2,5 minutes (×600).

Ce qui est attendu en été :
- Le tracker suit le soleil du nord-est vers le sud, puis vers le nord-ouest.
- Il fait un demi-tour avec bascule des panneaux vers 9h et vers 18h. C'est normal : les servos ne couvrent que 180°.
- Il se met en position nuit (vers l'Est, panneaux à plat) après le coucher du soleil.

En simulation, **l'énergie affichée n'a pas de sens.**

## 7. Mesure réelle

1. **Le matin** : alimenter l'ESP32 par la broche VIN, se connecter avec le téléphone, choisir **Suivi du soleil**, cocher « Utiliser l'heure du téléphone », puis **Lancer**. On peut ensuite partir.
2. **Pendant la journée** : le tracker suit le soleil et enregistre une ligne CSV par minute dans sa mémoire flash :
   `heure, azimut et élévation du soleil, angles des servos, U et P de chaque panneau, P totale, E totale (Wh)`.
   Le fichier n'est pas perdu si le courant est coupé. La mémoire peut contenir plusieurs jours de mesures.
3. **Le soir** : le plus simple est d'ouvrir la page web et d'appuyer sur **Télécharger CSV** (ou **Arrêter**, puis **Télécharger CSV**). Le bouton **Effacer** supprime les mesures, **seulement après les avoir récupérées**.

   Autre solution, par câble : brancher l'ESP32 au PC **sans couper l'alimentation** (la plupart des cartes DevKit ont une diode qui le permet ; sinon, débrancher d'abord le +5 V de VIN, les mesures restent en mémoire), ouvrir le Serial Monitor et taper :

   | Commande | Effet |
   |---|---|
   | `lire` | affiche tout le fichier de mesures |
   | `info` | place utilisée et nombre de jours restants |
   | `effacer` | supprime les mesures (**seulement après les avoir récupérées**) |

   Ce qu'affiche `lire` est enregistré automatiquement dans `programmation/platformio-device-monitor-<date>.log`. Garder les lignes entre `DEBUT` et `FIN`, puis enregistrer le fichier en `.csv`.
4. **Énergie de la journée** : c'est la dernière valeur de `E_tot_Wh`. Si le tracker tourne encore à minuit, il écrit aussi un bilan (`# Panneau 1 : ... Wh`), puis remet les compteurs à zéro.

Chaque **Lancer** écrit une ligne `# Démarrage à ... (lat, lon, UTC)` dans le fichier, et chaque **Arrêter** une ligne `# Arrêt à ...` précédée du bilan.

⚠ Un reset (bouton EN, coupure de courant ou nouveau téléversement) remet le tracker **en attente** : le suivi s'arrête jusqu'au prochain **Lancer** depuis la page.
En simulation, rien n'est enregistré en mémoire.

Calcul : P = U²/R, mesurée chaque seconde, et E = ∫P dt (méthode des trapèzes).
