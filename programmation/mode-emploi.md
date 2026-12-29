# Tracker solaire : mode d'emploi

Le tracker se commande depuis un téléphone (partie 3). Les réglages du montage se trouvent dans `include/config.h`.

## 1. Câblage

| Élément | Broche ESP32-S3-DevKitC-1 |
|---|---|
| Servo de rotation (azimut) | 18 |
| Servo des panneaux (inclinaison) | 17 |
| Panneaux 1 à 4, **mobiles** (haut de R charge, fil direct) | 4, 5, 6, 7 |
| Cellules fixes 1 et 2 (haut de R charge, fil direct) | 8, 9 |
| Mesure de la consommation (haut de R mesure, fil direct) | 1 |

**Cellules fixes** : 2 cellules identiques aux panneaux, qui **ne bougent pas** (posées à côté du tracker, même orientation pour les deux). Elles donnent l'énergie qu'on aurait sans suivi du soleil. Câblage identique à un panneau mobile (R charge 1 Ω, bas de R au bornier GND). Le programme multiplie leur P et leur E par **2** (2 cellules × 2 = 4 panneaux fixes équivalents) avant de les enregistrer, dans un fichier à part (partie 7).

Les deux servos :
- **Servo azimut (rotation)** : servo du bas, axe **vertical**. Il fait tourner tout le tracker sur lui-même, comme une boussole, pour le mettre face à la **direction** du soleil (Est le matin, Sud à midi, Ouest le soir). L'azimut est cet angle horizontal : 0° = Nord, 90° = Est, 180° = Sud, 270° = Ouest.
- **Servo inclinaison (panneaux)** : servo du haut, porté par le tracker, axe **horizontal**. Il bascule les panneaux pour suivre la **hauteur** du soleil dans le ciel : bas le matin et le soir, haut à midi.

- Une seule alimentation 5 V (secteur / labo, ≥ 2 A) alimente les servos **et** l'ESP32, par sa broche **5V**, jamais par la broche 3V3. Les ports USB ne servent plus qu'à brancher le PC (port marqué **UART**).
- Tirer des fils séparés depuis l'alimentation vers l'ESP32 et vers les servos : sinon, le pic de courant des servos peut faire redémarrer l'ESP32.
- **Une seule masse commune** : le bas des 6 R charge (4 mobiles + 2 fixes), le bas de la R mesure (qui ramène le courant des servos) et le GND de l'alimentation arrivent tous sur un **bornier GND** (deux borniers/Wago reliés par un fil court : d'un côté le fil de l'ESP32 et les 6 R charge, de l'autre la R mesure et l'alimentation).
- **Mesure de la consommation**, même principe que les cellules : les fils marron (GND) des 2 servos arrivent sur un petit bornier « GND servos », relié au bornier GND par une **R mesure de 1 Ω, au moins 1 W**. Le haut de R mesure va **directement** à la broche **1** (ADC1). L'ESP32 en déduit le courant des servos : I = U / R mesure. Limite : environ **0,95 A** (0,95 V dans 1 Ω), suffisant pour des SG90 ; avec des gros servos (MG996R), les pics de démarrage sont coupés.
- **Un seul fil court** (quelques cm) relie ce bornier à la broche GND de l'ESP32. Ne jamais brancher le GND des servos sur l'ESP32 : leur courant traverserait la carte et fausserait la mesure.
- Le schéma complet est dans `hardware/schema_cablage.html` (ou `.svg`).
- **Planche de montage** (`hardware/schema_planche.svg`) : tracker et cellules fixes sur une même planche. Les cellules fixes sont **à l'est** du tracker, face au sud (« SUD » est gravé sur leur support). En position 0, les panneaux regardent les cellules fixes ; ce bout de la planche (bord **EST** du plan) se tourne vers l'est à la boussole à chaque installation. Angles bruts du servo de rotation : 180° = Est (position 0, **butée**), 90° = Sud (**Milieu**), 0° = Ouest (butée) ; ces directions sont dessinées sur le plan. La page web compte dans l'autre sens : 0° = Est, 180° = Ouest (voir partie 5). Le bord du support fixe est à **120 mm** de l'axe du tracker (minimum 100 mm : les panneaux balaient un cercle de 96 mm). ⚠ Comme elles sont à l'est, les cellules fixes peuvent passer dans l'ombre du tracker **en fin de journée**, quand le soleil est bas à l'ouest : le vérifier et en tenir compte dans la comparaison.
- Chaque panneau (ou cellule fixe) débite dans une résistance de charge R, branchée directement entre son + et son −.
- La tension se prend aux bornes de R : le bas de R va au bornier GND, le haut de R va **directement** à sa broche ADC, sans aucun composant (une cellule silicium reste autour de 0,6 V même à vide, sous la limite de 0,95 V de l'ADC).
- Cellules sol-expert : 0,5 V / 850 mA (≈ 0,43 W). R de charge = **1 Ω, au moins 1 W** (elle chauffe). L'idéal serait 0,5 / 0,85 ≈ 0,59 Ω ; avec 1 Ω la cellule fournit encore la majeure partie de sa puissance, et la comparaison entre panneaux reste juste (même R partout). Avec 10 Ω, elle ne fournirait que ~6 % de sa puissance.
- R est si faible que les fils comptent : la souder au plus court sur la cellule, et prendre la tension (fil vers la broche) **directement aux bornes de R**.
- L'ADC lit de 0 à 0,95 V : la tension aux bornes de R doit rester **inférieure à 0,95 V** (c'est le cas avec une cellule de 0,5 V, même à vide).

## 2. Logiciel

1. Installer l'extension **PlatformIO** dans VS Code.
2. Ouvrir le dossier `programmation/`.
3. Brancher la carte par le port USB marqué **UART** (ou COM), puis cliquer sur **Upload** (→) pour téléverser.
   Le port marqué **USB** ne convient pas : l'upload y échoue avec `Failed to connect to ESP32-S3: No serial data received`.
   Sous **WSL**, la carte doit d'abord être rattachée à Linux (voir ci-dessous).
4. Le **Serial Monitor** (115200 bauds) reste utile pour voir les données en direct et taper les commandes `lire`, `info` et `effacer` (voir la partie 7), mais il n'est plus nécessaire : tout se commande depuis la page web.

### Téléverser depuis WSL

Si VS Code tourne dans **WSL** (« WSL » écrit en bas à gauche), la carte branchée est vue par **Windows**, pas par WSL. Il faut la rattacher à WSL avec l'outil **usbipd**, sinon l'Upload ne trouve aucun port.

Deux opérations, qui ne durent pas pareil :

| Opération | Commande | Quand |
|---|---|---|
| Partage | `usbipd bind --busid 2-6` (PowerShell **administrateur**) | **Une seule fois pour toujours** par carte |
| Rattachement | `usbipd attach --wsl --busid 2-6` | **À chaque fois** : nouveau branchement du câble, redémarrage du PC ou de WSL, donc chaque nouveau jour |

`2-6` est le numéro (BUSID) de la carte : il s'affiche avec `usbipd list`, sur la ligne « CP2102N USB to UART Bridge ». Il peut changer si on utilise une autre prise du PC.

**Option 1 : avec le script (dans ce projet, rien à faire)**

Le script `rattacher_wsl.py` est déclaré dans `platformio.ini` (`extra_scripts = pre:rattacher_wsl.py`). PlatformIO le lance automatiquement avant chaque **Upload**. Il :
1. cherche la carte branchée sur le port **UART** (puce CP210x ou CH340/CH343) ;
2. la partage avec WSL si ce n'est pas déjà fait : une fenêtre administrateur Windows s'ouvre la toute première fois, cliquer sur **Oui** ;
3. la rattache à WSL et attend que le port série apparaisse ;
4. laisse PlatformIO téléverser.

Si le câble est sur le port **USB**, il s'arrête avec le message « Port UART introuvable ». En dehors de WSL (PlatformIO sous Windows ou Linux), il ne fait rien.

Au quotidien : brancher le câble sur **UART**, cliquer sur **Upload** (→). Après un rebranchement, faire un **Upload** avant d'ouvrir le **Serial Monitor** : le bouton du moniteur seul ne lance pas le script.

Pour un autre projet : copier `rattacher_wsl.py` à côté de son `platformio.ini` et y ajouter la ligne `extra_scripts = pre:rattacher_wsl.py`.

**Option 2 : à la main, sans le script**

Avant l'Upload, dans PowerShell sous Windows :
```
usbipd list
usbipd attach --wsl --busid 2-6
```
À refaire après chaque rebranchement. Pour éviter de le refaire plusieurs fois dans la journée, laisser ouverte une fenêtre PowerShell avec :
```
usbipd attach --wsl --busid 2-6 --auto-attach
```
Tant que cette fenêtre reste ouverte, la carte est rattachée de nouveau à chaque branchement. Si la carte n'a jamais été partagée (« Not shared » dans `usbipd list`), faire d'abord une fois `usbipd bind --busid 2-6` dans un PowerShell **administrateur**.

## 3. Commander le tracker depuis un téléphone ou une tablette

L'ESP32 crée son propre réseau WiFi, sans internet.

1. Alimenter l'ESP32. Au démarrage il est **en attente** : position 0 (rotation 0°, inclinaison 0° : tourné vers les cellules fixes), aucun suivi.
   Il y va **lentement** (8°/s, `VITESSE_DEMARRAGE_DEG_S` : 23 s au plus), en partant de la dernière position gardée en mémoire. **Ne pas tourner le tracker à la main hors tension** : l'ESP32 ne peut pas le savoir, et les servos sauteraient d'un coup à la position mémorisée. Un saut est aussi possible au tout premier démarrage après l'installation de cette version.
   **Servos au repos** : 2 s après l'arrivée en position 0 (`DELAI_COUPURE_SERVOS_MS`), l'ESP32 coupe le signal des deux servos, pour qu'ils ne forcent pas (gros « zzzz », chauffe). Le signal revient tout seul au prochain mouvement. En position 0, le tracker ne résiste donc presque plus : ne pas le tourner à la main, et le protéger du vent fort.
2. Sur le téléphone, se connecter au WiFi **`Tracker-Solaire`**, mot de passe **`soleil2026`**.
   Si le téléphone signale « pas d'accès internet », choisir de **rester connecté**. Si la page ne s'ouvre pas, couper les données mobiles.
3. Ouvrir **http://192.168.4.1** dans le navigateur.
   Cette adresse ne change jamais. Elle n'est écrite nulle part dans le programme : c'est l'adresse que la bibliothèque WiFi donne par défaut à un ESP32 qui crée son propre réseau. Pour la vérifier, elle s'affiche dans le Serial Monitor au démarrage :
   `# WiFi "Tracker-Solaire" (mot de passe "soleil2026") -> page http://192.168.4.1`
4. Choisir le mode (**Suivi du soleil** ou **Simulation**), vérifier les réglages, puis appuyer sur **Lancer**. **Lancer** n'est actif (pas grisé) que si le tracker est arrêté **et en position 0** : sinon, appuyer sur **Position 0** et attendre qu'il y arrive (20°/s au plus ; le bouton affiche alors « En position 0 : prêt à lancer »). Pour relancer pendant un suivi ou une simulation, appuyer d'abord sur **Arrêter** (retour automatique en position 0). Le troisième onglet, **Test moteurs**, sert à faire bouger les servos à la main (voir ci-dessous) :

   | Champ | Mode suivi du soleil | Mode simulation |
   |---|---|---|
   | Date / heure | Cocher « Utiliser l'heure du téléphone » (conseillé), ou les saisir | Rien à saisir : la journée simulée est celle **d'aujourd'hui** (date du téléphone) et démarre directement au **lever du soleil** |
   | Latitude, longitude | Position du tracker : + pour Nord / Est, **−** pour Sud / Ouest. Le bouton **±** à côté du champ change le signe (le clavier des téléphones n'a souvent pas de touche −) | idem |
   | Décalage UTC | Rempli automatiquement d'après le téléphone (1 en hiver, 2 en été, voir « Heure et décalage UTC » plus bas) | idem, pour la date choisie |
   | Accélération | — | 600 = 1 s réelle pour 10 min simulées |
   | Tension de l'alimentation | Tension **réglée sur l'alimentation** (ex. 5.00 V, entre 3 et 7 V) : sert à calculer l'énergie consommée | — (pas demandée) |

   La tension de l'alimentation est demandée en **Suivi du soleil** et en **Test moteurs** (pour le test de production) : la consommation n'est jamais mesurée en Simulation.

5. Les parties **En direct** et **Mesures enregistrées** ne s'affichent que dans l'onglet **Suivi du soleil** (pas en Simulation ni en Test moteurs). La partie **En direct** affiche l'heure du tracker, la position du soleil, les angles des servos (actuel → consigne) et, pour chaque panneau, U, P et E. Le tableau montre aussi les 2 cellules fixes (**Fixe 1 ×2**, **Fixe 2 ×2** : P et E déjà multipliées par 2), avec leurs totaux à part (« fixes »), pour comparer directement avec les 4 panneaux mobiles. Pendant le suivi du soleil, elle affiche aussi la **consommation** (courant total et puissance tirés à l'alimentation), l'**énergie consommée** et le **bilan net** (énergie des panneaux mobiles − énergie consommée). La page se rafraîchit toutes les 2 s.
6. **Arrêter** remet le tracker en position 0 et écrit la ligne `Total` dans le fichier. Une fois le tracker revenu en position 0, **Lancer** démarre une nouvelle série et remet l'énergie à zéro.
7. En **Suivi du soleil**, une journée de mesure va **du lever au coucher du soleil**, aux coordonnées choisies :
   - lancé la nuit ou avant le lever : le badge affiche **Attente du lever du soleil**, le tracker reste en position 0 et rien n'est compté ;
   - au lever du soleil (ou tout de suite si le soleil est déjà levé au **Lancer**) : les énergies (panneaux, cellules fixes, consommation) partent de zéro et les mesures commencent ;
   - au coucher du soleil : le bilan est écrit, le tracker revient en position 0 et **s'arrête tout seul**. Pour la journée suivante, appuyer de nouveau sur **Lancer** (on peut le faire le soir même : il attendra le lever).

### Heure et décalage UTC

L'**UTC** est l'heure de référence, la même partout dans le monde. Le programme en a besoin pour calculer la position du soleil : heure UTC = heure du téléphone − décalage UTC.

| En Suisse | Décalage UTC | Si le téléphone affiche 13:00 |
|---|---|---|
| Hiver | **1** | il est 12:00 UTC |
| Été (du dernier dimanche de mars au dernier dimanche d'octobre) | **2** | il est 11:00 UTC |

- **Rien à corriger au changement d'heure** : l'heure du téléphone et le décalage changent ensemble, et la page remplit le décalage toute seule. Vérifier seulement la valeur avant **Lancer**. Si elle a été modifiée à la main, recharger la page pour reprendre celle du téléphone.
- **Si le décalage est faux d'une heure**, le tracker vise le soleil avec une heure d'écart : en décembre, l'erreur de rotation est de 11° à 15° selon l'heure. Trop grand (2 en hiver), le tracker regarde trop à l'Est ; trop petit (1 en été), trop à l'Ouest.

### Test moteurs

L'onglet **Test moteurs** permet de vérifier que les deux servos fonctionnent, sans rien lancer.

- Deux curseurs de 0° à 180° : **Servo rotation (azimut)** et **Servo inclinaison (panneaux)**. Le servo suit le curseur pendant qu'on le fait glisser.
- Des boutons de positions toutes faites : **Position 0** (0° / 0°), **Milieu** (90° / 90°), **Rotation 180°**, **Incl. 0°**, **Incl. 45°**, **Incl. 180°**.
- Les servos se déplacent à **20°/s au plus** (`VITESSE_SERVO_DEG_S`) : un aller de 0° à 180° prend 9 s. Seul le retour en position 0 à la mise sous tension est plus lent (8°/s). La position réelle s'affiche sous chaque curseur.
- **Rotation affichée** : 0° en position 0 (Est), 90° = Sud, 180° après le demi-tour (Ouest). C'est 180° − l'angle brut du servo ; la page fait la conversion.
- L'étalonnage (`ETALONNAGE_AZIMUT` et `CORRECTION_INCLINAISON_DEG`, partie 5) s'applique aussi ici : **Milieu** doit donc donner le « SUD » de la planche. Seuls `SENS_AZIMUT` et `INCLINAISON_INVERSEE` ne sont pas pris en compte dans cet onglet.
- Sous les boutons, un tableau montre **en direct** (toutes les 2 s) la production de chaque panneau mobile et des 2 cellules fixes (**Fixe 1 ×2**, **Fixe 2 ×2** : P et E déjà multipliées par 2) : U (V), P (mW), E (mWh), avec un total pour les mobiles et un pour les fixes.
- **Test de production** : appuyer sur **Milieu** (90° / 90°) et attendre que les panneaux y soient. Le bouton **Lancer**, grisé jusque-là, devient actif. Entrer d'abord la **tension de l'alimentation** (champ au-dessus des curseurs). **Lancer** remet E à zéro, puis l'énergie de chaque panneau (mobiles et fixes) **et l'énergie consommée** (servos + ESP32, même calcul qu'en suivi) s'accumulent jusqu'à **Arrêter**. Le tableau ajoute la ligne **Consommation** (U_alim, courant, P, E) et le **Bilan net mobiles** (E mobiles − E consommée). La durée du test s'affiche au-dessus du tableau. Après **Arrêter**, les panneaux restent au milieu et les valeurs finales restent affichées jusqu'au test suivant. Le bilan est aussi écrit sur le port série. **Reset** remet le temps du test, l'énergie de tous les panneaux (mobiles et fixes) et l'énergie consommée à zéro pour recommencer ; si un test est en cours, il continue depuis zéro.
- Rien n'est enregistré dans le fichier de mesures.
- Les curseurs sont **bloqués tant que le tracker tourne** (suivi, simulation ou test de production), pour ne pas perturber une mesure : appuyer d'abord sur **Arrêter**. Pour passer au suivi ou à la simulation après un test de production : **Arrêter**, puis **Position 0**, puis **Lancer**.
- La position choisie reste jusqu'au prochain **Lancer**. Pour lancer le suivi ou la simulation, il faut d'abord revenir en position 0 (bouton **Position 0** de ces onglets).

**Une fois lancé, le téléphone n'est plus nécessaire.** On peut se déconnecter, éteindre le téléphone ou s'en aller : le suivi (ou la simulation) continue tout seul dans l'ESP32. On peut se reconnecter à tout moment pour voir l'état. Le suivi et la simulation s'arrêtent tout seuls au coucher du soleil, ou avant si on appuie sur **Arrêter**.

La latitude, la longitude, le décalage UTC, le mode, l'accélération et la tension de l'alimentation sont **gardés en mémoire**, même après une coupure de courant. L'heure, elle, ne l'est pas.

⚠ Après un reset ou une coupure de courant, l'ESP32 revient **en attente** (il ne connaît plus l'heure). Il faut se reconnecter et appuyer de nouveau sur **Lancer**. Les mesures déjà enregistrées sont conservées.

## 4. Réglages fixes (`config.h`)

| Paramètre | Rôle |
|---|---|
| `WIFI_NOM`, `WIFI_MOT_DE_PASSE` | Nom et mot de passe du réseau WiFi, à modifier entre les guillemets puis à téléverser de nouveau. Le mot de passe doit faire **au moins 8 caractères**, sinon le réseau n'est pas créé. L'adresse de la page reste http://192.168.4.1 |
| `LATITUDE_DEG`, `LONGITUDE_DEG`, `DECALAGE_UTC_H`, `SIMULATION_FACTEUR` | Valeurs **par défaut** de la page web (utilisées tant que rien n'a été lancé) |
| `RAPPORT_DIVISEUR` | 1.0 sans pont diviseur (montage actuel). Avec un pont : (R1+R2)/R2 |
| `RESISTANCES_CHARGE_OHM` | Valeur **mesurée** de R pour chaque panneau, dans l'ordre 1, 2, 3, 4 (1,0 Ω par défaut). Une erreur de 0,05 Ω fausse P de ~5 % |
| `PINS_CELLULES_FIXES` | Broches des 2 cellules fixes (8, 9). Uniquement GPIO 1 à 10 (ADC1) |
| `RESISTANCES_FIXES_OHM` | Valeur **mesurée** de R pour les cellules fixes 1 et 2 |
| `FACTEUR_CELLULES_FIXES` | Multiplicateur de P et E des cellules fixes : 4 / 2 = **2** (4 panneaux fixes équivalents) |
| `PIN_CONSO` | Broche de mesure de la consommation (1, haut de R mesure). Uniquement GPIO 1 à 10 (ADC1) |
| `R_MESURE_CONSO_OHM` | Valeur **mesurée** de R mesure (1,0 Ω par défaut) |
| `COURANT_ESP32_A` | Courant de l'ESP32 seul, qui ne passe pas par R mesure : à **mesurer une fois** au multimètre, en série sur le fil +5 V de la broche 5V, WiFi actif (0,10 A par défaut) |
| `DELAI_COUPURE_SERVOS_MS` | Délai (ms) entre l'arrivée en position 0 et la coupure du signal des servos (2000 = 2 s) |
| `TENSION_ALIM_V` | Tension de l'alimentation proposée par défaut sur la page (5,0 V) |

## 5. Étalonnage mécanique (une seule fois)

**Position 0** : rotation **0°** et inclinaison **0°** sur la page (angle brut du servo de rotation : 180°), donc tracker tourné vers l'Est (vers les cellules fixes) et panneaux face à l'horizon, vers l'avant (Est). C'est la position du tracker la nuit (soleil couché), au démarrage, en attente, après **Arrêter** et à la fin d'une simulation. Elle se règle dans `config.h` (`ZERO_AZIMUT_SERVO_DEG`, `ZERO_INCLINAISON_SERVO_DEG`).

Convention des servos (angles bruts, utilisés dans `config.h`, sur le plan de la planche et dans `mesures.csv`) :
- **Rotation** : la page web affiche 180° − cet angle. Servo à 0° = tracker tourné vers `AZIMUT_REFERENCE_DEG` (270 = Ouest) ; avec `SENS_AZIMUT = -1`, 90° = Sud et 180° = Est (position 0).
- **Inclinaison** : 0° = panneaux face à l'horizon vers l'avant, 90° = panneaux à plat, 180° = panneaux face à l'horizon vers l'arrière.

Procédure (faire bouger les servos avec l'onglet **Test moteurs** de la page, voir la partie 3) :
1. Appuyer sur **Position 0** (rotation 0°) : le tracker doit regarder vers les cellules fixes. Tourner la planche pour que ce côté soit vers l'**Est** (utiliser une boussole).
2. Appuyer sur **Milieu** : le tracker doit avoir tourné vers le **Sud** (même côté que « SUD » gravé sur le support fixe). Il doit aller Est → Sud → Ouest quand la rotation affichée sur la page **augmente** de 0° à 180°. S'il passe par le **Nord**, mettre `SENS_AZIMUT = +1` (sans changer `AZIMUT_REFERENCE_DEG`).
3. Si l'inclinaison est inversée (0° vers l'arrière), mettre `INCLINAISON_INVERSEE = true`.
4. Vérifier la rotation au rapporteur, **par rapport à la planche** : 0° = Est, 90° = « SUD », 150° = 30° avant l'Ouest. Si une position est fausse, corriger les 3 points de `ETALONNAGE_AZIMUT` dans `config.h`, puis téléverser et vérifier de nouveau. Chaque point est `{direction réelle, angle envoyé au servo}`, en angles bruts (0 = Ouest, 90 = Sud, 180 = Est). Mesures du 26.12.2026 : il manquait 5° pour atteindre l'Est et 20° pour atteindre l'Ouest, le Milieu était juste.
   Les angles de la page sont les directions **demandées**, étalonnage compris : le servo ne renvoie pas sa position réelle.
   Le servo est en butée vers l'Ouest à partir d'environ **161°** de rotation affichée (azimut 251°) : au-delà, le tracker ne tourne plus.
5. Corriger un petit décalage de l'inclinaison avec `CORRECTION_INCLINAISON_DEG`.

### Vérifier l'étalonnage sans soleil

1. Télécharger les mesures déjà enregistrées : ce test écrit dans `mesures.csv`.
2. En mode **Suivi du soleil**, décocher « Utiliser l'heure du téléphone », saisir la date et une heure de jour, puis **Lancer**. Le tracker se place où le soleil serait à cette heure.
3. Une fois le tracker arrêté, mesurer au rapporteur la direction vers laquelle regardent les panneaux : c'est l'azimut (0° = Nord, 90° = Est, 180° = « SUD » de la planche, 270° = Ouest). Le comparer à « Soleil : azimut » sur la page.
4. **Arrêter**, attendre la position 0 et recommencer avec une autre heure.
5. À la fin, effacer les mesures de test et recocher « Utiliser l'heure du téléphone ».

Résultats du 26.12.2026, avec l'étalonnage en 3 points (azimuts attendus calculés pour Lausanne, le 27.12.2026, UTC+1) :

| Heure saisie | Azimut attendu | Azimut mesuré | Écart | Perte (lumière directe) |
|---|---|---|---|---|
| 11:00 | 157° | 165° | +8° | ~1 % |
| 13:00 | 186° | 187° | +1° | < 0,1 % |
| 16:00 | 226° | 225° | −1° | < 0,1 % |

La perte vaut 1 − cos(écart). Un écart de moins de 10° est acceptable (perte de 1,5 % au plus). La mesure au rapporteur est elle-même précise à quelques degrés près. Ces tests ne vérifient ni l'inclinaison, ni l'orientation de la planche vers l'Est.

## 6. Tester avec la simulation

1. Sur la page web, choisir **Simulation**.
2. Appuyer sur **Lancer**, à n'importe quel moment (même la nuit). La simulation démarre tout de suite au **lever du soleil** d'aujourd'hui, à la latitude et longitude choisies, puis le temps défile en accéléré : le tracker suit le soleil du lever au coucher.
3. **Un seul cycle** : au coucher du soleil, la simulation s'arrête toute seule et le tracker revient en **position 0**. Appuyer de nouveau sur **Lancer** pour refaire une journée.
4. **Arrêter** interrompt la simulation avant la fin, et met aussi le tracker en position 0.

Durée d'une journée (du lever au coucher) : en décembre (~8 h 40 de jour) environ 52 s à ×600 et 31 s à ×1000 ; en juin (~15 h 30) environ 93 s à ×600 et 56 s à ×1000.

Ce qui est attendu :
- En **été**, le tracker suit le soleil du nord-est vers le sud, puis vers le nord-ouest. Il fait un demi-tour avec bascule des panneaux vers 9h et vers 18h : c'est normal, les servos ne couvrent que 180°.
- En **hiver**, le soleil se lève au sud-est et se couche au sud-ouest : le tracker tourne sans demi-tour, panneaux assez inclinés (soleil bas).
- Au coucher du soleil, la simulation se termine : position 0.

En simulation, rien n'est enregistré.

## 7. Protocole de mesure

1. **Avant le lever du soleil**, préparer le tracker :
   1. Nettoyer les cellules mobiles et fixes avec un chiffon propre.
   2. Mettre la planche en bois de niveau : la caler et contrôler avec un niveau à bulle.
   3. Orienter les cellules fixes plein sud avec la boussole, en la tenant loin des servos et des objets en acier.
   4. Alimenter le tracker en 5 V.
   5. Se connecter avec le téléphone, ou un autre moyen (tablette, ordinateur), au WiFi **`Tracker-Solaire`**, ouvrir **http://192.168.4.1** et contrôler que le fichier de la veille a bien été effacé : appuyer sur **Télécharger les mesures (CSV)**, le téléchargement doit échouer. Si un fichier arrive, le garder, puis appuyer sur **Effacer les mesures**.
   6. Choisir **Suivi du soleil**, cocher « Utiliser l'heure du téléphone », puis appuyer sur **Lancer** avant que le soleil se lève.

   On peut ensuite partir : le tracker attend le lever du soleil. Lancé plus tard dans la journée, il commence tout de suite, mais la journée mesurée est alors incomplète.
2. **Pendant la journée** : du **lever au coucher du soleil**, le tracker suit le soleil et enregistre toutes les minutes (`PERIODE_LOG_S`, en secondes) une ligne dans le fichier **`mesures.csv`** de sa mémoire. Les énergies (production **et** consommation) ne sont comptées que sur cette période : elles partent de zéro au lever. Au coucher du soleil, il écrit la ligne `Total`, revient en position 0 et **s'arrête tout seul** : le total couvre donc exactement la journée, du lever au coucher.
   | Fichier | Contenu (une ligne toutes les minutes) |
   |---|---|
   | `mesures.csv` | `Heure` ; `Production mobile` (Wh, 4 panneaux mobiles) ; `Production fixes` (Wh, cellules fixes, déjà multipliée par 2) ; `Consommation` (Wh, servos + ESP32) |

   Exemple de `mesures.csv` (valeurs inventées) :
   ```
   Date;2027-03-20;;
   Heure;Production mobile;Production fixes;Consommation
   (h:min:s);(Wh);(Wh);(Wh)
   ;;;
   11:05:00;0.01425;0.01242;0.01024
   11:06:00;0.01426;0.01247;0.01000
   ...
   Total;4.84180;3.58670;4.65000
   ```
   Les lignes tombent sur des minutes rondes (11:05, 11:06…) et donnent l'énergie de la minute qui **se termine** à cette heure. La première et la dernière période de la journée peuvent être plus courtes : avec un coucher à 18:41, la dernière ligne est 18:42. `Production fixes` est **déjà multipliée par 2** (4 panneaux fixes équivalents), donc directement comparable à `Production mobile`.
   La **date** est en haut du fichier, la colonne `Heure` ne contient que l'heure. Si le fichier contient plusieurs journées (ou plusieurs **Lancer**), chacune commence par sa propre ligne `Date`, suivie des titres.
   Lecture en Python d'un fichier d'une seule journée : `pd.read_csv("mesures.csv", sep=";", skiprows=[0, 2, 3])`, puis retirer la ligne où `Heure` vaut `Total`.
   Les tensions, les angles des servos et le détail par panneau ne sont pas dans le fichier : ils se lisent en direct sur la page.
   ⚠ Avant de téléverser ce firmware sur une carte qui contient encore des mesures d'un ancien format (ou avec une ligne toutes les 5 minutes), récupérer les anciens fichiers. Après, appuyer sur **Effacer les mesures**, sinon les formats se mélangent.
   Le fichier n'est pas perdu si le courant est coupé. La mémoire peut contenir plusieurs jours de mesures.
3. **Le soir**, après le coucher du soleil :
   1. Laisser l'ESP32 alimenté : arrêté, il garde le WiFi et la page.
   2. Se connecter avec le téléphone, ou un autre moyen (tablette, ordinateur), au WiFi **`Tracker-Solaire`** et ouvrir **http://192.168.4.1**.
   3. Appuyer sur **Télécharger les mesures (CSV)**. Le fichier `mesures.csv` arrive dans le dossier **Téléchargements** de cet appareil.
   4. Vérifier que le fichier s'ouvre, puis appuyer sur **Effacer les mesures**, pour que la journée suivante reparte dans un fichier neuf.
   5. Noter la météo de la journée.

   Télécharger ne vide pas le fichier : sans **Effacer**, chaque journée s'ajoute à la suite (il y a de la place pour plusieurs semaines). **Effacer** supprime toutes les mesures : seulement **après les avoir récupérées**.

   Autre solution, par câble : débrancher le +5 V de la broche 5V, puis brancher le PC sur le port USB **UART** (l'ESP32 redémarre, les mesures restent en mémoire), ouvrir le Serial Monitor et taper :

   | Commande | Effet |
   |---|---|
   | `lire` | affiche le fichier |
   | `info` | place utilisée et nombre de jours restants |
   | `effacer` | supprime le fichier (**seulement après l'avoir récupéré**) |

   Ce qu'affiche `lire` est enregistré automatiquement dans `programmation/platformio-device-monitor-<date>.log`. Garder les lignes entre `DEBUT DU FICHIER /mesures.csv` et `FIN…`, puis les enregistrer en `.csv`.
4. **Énergie de la journée** (du lever au coucher du soleil) : ligne `Total` à la fin du fichier. Bilan net = `Production mobile` − `Consommation`.

Lignes de repère, sur le port série seulement :
| Ligne | Quand |
|---|---|
| `# Démarrage à ... (lat, lon, UTC, U_alim)` | au **Lancer** |
| `# Début des mesures à ... (lever du soleil)` | au lever du soleil (ou `(soleil déjà levé au lancement)`) |
| `# ===== Bilan de la journée =====` puis le détail par panneau | au coucher du soleil, ou à **Arrêter** si les mesures avaient commencé |
| `# Arrêt à ... (coucher du soleil)` | fin automatique au coucher (sans la parenthèse si on a appuyé sur **Arrêter**) |

Près des pôles, si le soleil ne se couche pas, un bilan est écrit à minuit et les compteurs repartent de zéro.

⚠ Un reset (bouton EN, coupure de courant ou nouveau téléversement) remet le tracker **en attente** : le suivi s'arrête jusqu'au prochain **Lancer** depuis la page.
En simulation, rien n'est enregistré en mémoire.

Calcul : P = U²/R, mesurée chaque seconde, et E = ∫P dt (méthode des trapèzes). Cellules fixes : P = 2 × U²/R et E = ∫P dt (donc aussi × 2).
Consommation (suivi du soleil seulement) : I = U(broche 1) / R mesure, P = U_alim × (I + `COURANT_ESP32_A`), mesurée chaque seconde, et E = ∫P dt. U_alim est la tension entrée sur la page.
