# Tracker solaire 2 axes : mini-projet PHY3 sur les cellules photovoltaïques

Un tracker solaire piloté par un **ESP32-S3** oriente 4 petites cellules photovoltaïques vers le soleil grâce à deux servomoteurs : un pour la rotation, un pour l'inclinaison. Il calcule la position du soleil à partir de l'heure, de la latitude et de la longitude.

Il mesure la puissance et l'énergie produites par chaque cellule, ainsi que celles de **2 cellules fixes** posées à côté. On peut ainsi comparer avec et sans suivi du soleil. Il mesure aussi l'**énergie consommée** par les servos et l'ESP32, pour calculer le bilan net. Tout est enregistré dans deux fichiers CSV.

Tout se commande depuis un **téléphone**, par une page web que l'ESP32 sert sur son propre réseau WiFi, sans internet.

Ce document explique pas à pas comment utiliser le projet sans le connaître. Le mode d'emploi détaillé (réglages, dépannage, explications) se trouve dans [programmation/UTILISATION.md](programmation/UTILISATION.md).

---

## Contenu du dépôt

| Dossier | Contenu |
|---|---|
| [`programmation/`](programmation/) | Programme de l'ESP32 (projet PlatformIO) et mode d'emploi détaillé |
| [`programmation/include/config.h`](programmation/include/config.h) | **Tous les réglages** du montage : WiFi, broches, étalonnage, résistances |
| [`hardware/`](hardware/) | Schéma de câblage ([`schema_cablage.svg`](hardware/schema_cablage.svg), ou `schema_cablage.html` à ouvrir dans un navigateur) et plan de la planche de montage ([`schema_planche.svg`](hardware/schema_planche.svg)) |
| `hardware/.stl/` | Pièces à imprimer en 3D (socle, plateau, bras, flasques, support des cellules, boîtier) |
| [`rapport/`](rapport/) | Rapport du laboratoire en LaTeX |

---

## Matériel nécessaire

- 1 carte **ESP32-S3-DevKitC-1** et un câble USB-C
- 2 **servomoteurs** standard 0 à 180°
- 6 **cellules photovoltaïques** (sol-expert, 0,5 V / 850 mA) : 4 mobiles sur le tracker, 2 fixes
- 7 résistances de **1 Ω, au moins 1 W** : 6 résistances de charge (une par cellule) et 1 résistance de mesure de la consommation
- 1 **alimentation de laboratoire 5 V** d'au moins 2 A
- 2 borniers (Wago) pour la masse commune
- Les pièces imprimées en 3D du dossier `hardware/.stl/` et une planche de montage
- Un PC avec **VS Code** et l'extension **PlatformIO**, et un **téléphone** pour commander le tracker

---

## Protocole d'utilisation

### Étape 1 : monter et câbler (une seule fois)

1. Imprimer les pièces de `hardware/.stl/` et assembler le tracker.
2. Câbler en suivant le [schéma de câblage](hardware/schema_cablage.svg) :

   | Élément | Broche de l'ESP32 |
   |---|---|
   | Servo de rotation (azimut, servo du bas) | 18 |
   | Servo d'inclinaison (panneaux, servo du haut) | 17 |
   | Cellules mobiles 1 à 4 | 4, 5, 6, 7 |
   | Cellules fixes 1 et 2 | 8, 9 |
   | Mesure de la consommation (haut de la R de mesure) | 1 |

3. Chaque cellule débite dans sa résistance de 1 Ω. Le haut de la résistance va **directement** à la broche, le bas va au bornier GND.
4. L'alimentation 5 V alimente les servos **et** l'ESP32 par sa broche **5V**, jamais par la broche 3V3, avec des fils séparés vers l'ESP32 et vers les servos.
5. **Une seule masse commune** sur le bornier GND. Le GND des servos n'y arrive qu'à travers la résistance de mesure de 1 Ω : ne jamais le brancher directement sur l'ESP32.
6. Placer le tracker et les cellules fixes sur la planche selon le [plan](hardware/schema_planche.svg). Les cellules fixes sont à l'**est** du tracker, à 120 mm de son axe, et regardent le sud. Attention à l'ombre du tracker sur elles en fin de journée.
7. Mesurer chaque résistance de 1 Ω au multimètre et reporter les valeurs dans [`config.h`](programmation/include/config.h) (`RESISTANCES_CHARGE_OHM`, `RESISTANCES_FIXES_OHM` et `R_MESURE_CONSO_OHM`).

### Étape 2 : téléverser le programme

1. Dans VS Code, installer l'extension **PlatformIO**, puis ouvrir le dossier **`programmation/`** (pas la racine du dépôt).
2. Brancher la carte au PC par le port USB-C marqué **UART**. Le port marqué **USB** ne fonctionne pas pour téléverser.
3. Cliquer sur **Upload** (la flèche → dans la barre du bas).
   Sous **WSL**, le script `rattacher_wsl.py` rattache la carte automatiquement. La toute première fois, accepter la fenêtre administrateur Windows qui s'ouvre.
4. Débrancher le PC. L'ESP32 garde le programme.

### Étape 3 : se connecter depuis le téléphone

1. Alimenter l'ESP32 par la broche 5V. Au démarrage, le tracker est **en attente**, en position 0 (tourné vers les cellules fixes : rotation 180°, inclinaison 0°).
2. Sur le téléphone, se connecter au WiFi **`Tracker-Solaire`**, mot de passe **`soleil2026`**.
   Si le téléphone signale « pas d'accès internet », choisir de rester connecté. Si la page ne s'ouvre pas, couper les données mobiles.
3. Ouvrir **http://192.168.4.1** dans le navigateur.

La page a trois onglets : **Suivi du soleil**, **Simulation** et **Test moteurs**.

### Étape 4 : étalonner (une seule fois, à chaque nouvelle installation)

1. Ouvrir l'onglet **Test moteurs** et appuyer sur **Position 0**.
2. Le tracker doit regarder vers les cellules fixes. Tourner la planche pour que ce côté (bord **EST** du plan) soit vers l'est (avec une boussole). À refaire à chaque installation.
3. Vérifier avec les curseurs que :
   - diminuer l'angle de rotation de 180° à 0° fait tourner le tracker Est → Sud → Ouest ; s'il passe par le nord, mettre `SENS_AZIMUT = +1` dans `config.h` ;
   - l'inclinaison à 0° met les panneaux face à l'horizon vers l'avant (Est), sinon mettre `INCLINAISON_INVERSEE = true`.
4. Après une modification de `config.h`, téléverser de nouveau (étape 2).

### Étape 5 : vérifier avec une simulation (conseillé avant chaque mesure)

1. Onglet **Simulation**, vérifier la latitude et la longitude, puis **Lancer**.
2. La journée d'aujourd'hui défile en accéléré, du lever au coucher du soleil (environ 1 minute). Le tracker doit suivre le soleil, puis revenir en position 0 à la fin.
3. Rien n'est enregistré en simulation.

### Étape 6 : faire une mesure réelle

1. **Avant le lever du soleil** (la veille au soir ou le matin), sur place : onglet **Suivi du soleil**, cocher **« Utiliser l'heure du téléphone »**, vérifier la latitude et la longitude (le bouton **±** change le signe), entrer la **tension réglée sur l'alimentation** (ex. 5.00), puis **Lancer**.
2. Le téléphone n'est plus nécessaire : on peut se déconnecter et partir. Le tracker attend le lever du soleil, le suit toute la journée et enregistre une ligne de mesures **par minute**.
3. Au **coucher du soleil**, il écrit le bilan de la journée, revient en position 0 et **s'arrête tout seul**. Pour une nouvelle journée, appuyer de nouveau sur **Lancer**.
4. On peut se reconnecter à tout moment pour voir les valeurs en direct : U, P et E de chaque cellule, consommation et bilan net.

> ⚠ Après une coupure de courant ou un reset, l'ESP32 ne connaît plus l'heure et revient **en attente**. Il faut se reconnecter et appuyer de nouveau sur **Lancer**. Les mesures déjà enregistrées sont conservées.

### Étape 7 : récupérer les données

1. **Le soir**, après le coucher du soleil : laisser l'ESP32 alimenté, se reconnecter à la page et appuyer sur **CSV panneaux mobiles** puis sur **CSV cellules fixes**.

   | Fichier | Contenu (une ligne par minute) |
   |---|---|
   | `mesures.csv` | Cellules **mobiles** : heure, position du soleil, angles des servos, U et P de chaque cellule, énergie totale `E_tot_Wh`, et consommation (`I_conso_A`, `P_conso_W`, `E_conso_Wh`) |
   | `mesures_fixes.csv` | Cellules **fixes** : U et P de chaque cellule, énergie totale `E_tot_fixes_Wh` |

2. Dans `mesures_fixes.csv`, P et E sont **déjà multipliées par 2** : `E_tot_fixes_Wh` vaut l'énergie de 4 cellules fixes, directement comparable à `E_tot_Wh`.
3. Le bilan de la journée est écrit en fin de fichier : `# TOTAL`, `# Consommation`, `# Bilan net` dans `mesures.csv` et `# TOTAL FIXES` dans `mesures_fixes.csv`.
4. Seulement **après avoir vérifié les deux fichiers téléchargés**, appuyer sur **Effacer les deux fichiers**. Sinon, la journée suivante s'ajoute à la suite.

---

## Problèmes fréquents

| Problème | Solution |
|---|---|
| `Failed to connect to ESP32-S3` à l'Upload | Le câble est sur le port **USB** : le brancher sur le port **UART** |
| « Port UART introuvable » sous WSL | Même cause : brancher sur le port **UART**, puis relancer l'Upload |
| L'ESP32 redémarre quand les servos bougent | Alimentation trop faible ou fils partagés : utiliser une alimentation ≥ 2 A et des fils séparés vers l'ESP32 et vers les servos |
| La page http://192.168.4.1 ne s'ouvre pas | Vérifier qu'on est bien sur le WiFi `Tracker-Solaire` et couper les données mobiles |
| Les curseurs de **Test moteurs** sont bloqués | Le tracker tourne : appuyer d'abord sur **Arrêter** |
| Le tracker ne bouge plus après une coupure | Il est en attente : se reconnecter et appuyer sur **Lancer** |
| Le tracker ne bouge pas après **Lancer** | Le soleil n'est pas encore levé (badge « Attente du lever du soleil ») : c'est normal |

Pour aller plus loin (réglages, durée des simulations, récupération des données par câble, calcul de l'énergie) : [programmation/UTILISATION.md](programmation/UTILISATION.md).
