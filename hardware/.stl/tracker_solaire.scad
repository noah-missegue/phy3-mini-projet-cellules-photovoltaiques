// =====================================================================
//  TRACKER SOLAIRE 2 AXES - PIECES IMPRIMABLES (OpenSCAD, parametrique)
//  4 cellules Sol Expert SM850 (60 x 60 x 9 mm) en carre 2 x 2
//  2 servomoteurs (SG90 par defaut, MG996R possible) + ESP32
// ---------------------------------------------------------------------
//  Utilisation : choisir "piece" ci-dessous puis F6 et "Exporter STL".
//  Avant d'imprimer, mesurer son servo au pied a coulisse et corriger
//  les valeurs de la fonction donnees_servo() si besoin.
// =====================================================================

/* [Choix] */
piece = "assemblage"; // [assemblage, socle, plateau, bras_servo, bras_pivot, support_cellules, flasque_servo, flasque_pivot, boitier, support_fixe, plaque]
servo = "SG90";       // [SG90, MG996R]

/* [Apercu de l'assemblage] */
angle_rotation    = 25;  // rotation est-ouest (degres)
angle_inclinaison = 35;  // inclinaison du panneau (degres)
eclate            = 0;   // ecartement pour vue eclatee (mm)

/* [Cellules] */
cellule     = [60, 60, 9]; // dimensions d'une SM850
inclinaison = 0;           // 0 = cellules a plat (suivi astronomique) ; 7 = pyramide (suivi par comparaison des cellules)

/* [Reglages] */
jeu = 0.4;  // jeu d'assemblage (mm)
jeu_w = 0.8;       // jeu total du servo en largeur (poche du socle et fenetre du bras)
fix_y0 = 13.5; fix_y1 = 15.3; fix_d = 2.4;  // fentes de fixation du palonnier (vis M2) : position le long du bras, largeur
jeu_boss = 2.0;    // jeu entre le dessus du bossage du servo et le fond du creux (plateau, flasque)
$fn = 64;

// ---------------------------------------------------------------------
//  Donnees servo
//  [0] L  longueur du boitier          [1] W  largeur du boitier
//  [2] hauteur du DESSOUS des pattes   [3] epaisseur des pattes
//  [4] envergure des pattes            [5] entraxe trous (sens longueur)
//  [6] entraxe trous (sens largeur, 0 = un seul trou par patte)
//  [7] diametre d'avant-trou pour les vis des pattes
//  [8] hauteur du haut du boitier      [9] hauteur du haut de l'axe
//  [10] distance axe <-> bout du boitier
//  [11] palonnier double : [longueur, largeur au centre, largeur au bout, epaisseur]
//  [12] bossage autour de l'axe : [diametre, hauteur du dessus depuis le dessous du servo]
// ---------------------------------------------------------------------
function donnees_servo(n) =
    n == "MG996R"
    ? [40.7, 19.7, 26.5, 2.5, 54.0, 49.5, 10.0, 2.6, 36.5, 42.9, 10.2, [50, 11.0, 6.0, 2.6], [19.0, 40.0]]
    : [23.0, 12.2, 15.8, 2.5, 32.5, 27.5,  0.0, 1.8, 22.7, 30.0,  6.0, [35,  7.5, 4.5, 2.0], [11.8, 27.1]];

SV  = donnees_servo(servo);
sL  = SV[0];  sW  = SV[1];  sHp = SV[2];  sEp = SV[3];
sEnv= SV[4];  sEL = SV[5];  sEW = SV[6];  sDt = SV[7];
sHb = SV[8];  sHa = SV[9];  sDa = SV[10]; PAL = SV[11];
pal_l = PAL[0]; pal_w1 = PAL[1]; pal_w2 = PAL[2]; pal_t = PAL[3];
d_boss = SV[12][0]; h_boss = SV[12][1];   // bossage de l'axe (le plateau et la flasque doivent le laisser passer)
prof_pal = pal_t + 0.2;          // profondeur du logement de palonnier
cx = sL/2 - sDa;                 // centre du boitier par rapport a l'axe

// ---------------------------------------------------------------------
//  Cotes generales
// ---------------------------------------------------------------------
// Socle
socle_cote = 150;  socle_ep = 4;  paroi = 3;
anneau_r = 45;     anneau_ep = 3;
z_axe_pan  = socle_ep + sHa;               // haut de l'axe du servo de rotation
z_plateau  = z_axe_pan - prof_pal;         // dessous du plateau tournant
anneau_h   = z_plateau;                     // le haut de l'anneau touche le dessous plat du plateau, sans jeu (31,8 mm au total, 27,8 mm au-dessus de la plaque) ; plus de rainure sous le plateau
anneau_pen = anneau_h - z_plateau;          // 0 : pas de rainure. Si l'anneau est rallonge au-dela de z_plateau, la rainure se recree toute seule
rainure_jeu = 0.4;                          // jeu lateral entre l'anneau et les parois de la rainure du plateau

// Passage des cables vers le boitier : pres de l'axe pour que le plateau puisse tourner de +-90 deg
cable_x = 33;                     // distance a l'axe (cote +x, a l'interieur de l'anneau)
cable_l = 16;  cable_w = 14;      // trou dans le socle (rectangle arrondi)
cable_d = 10;                     // trou rond dans la poutre du plateau
cable_conge = 2.5;                // rayon des conges sur les deux bords du trou (dessus et dessous) pour ne pas abimer les fils
cable_px = 22;                    // distance de ce trou a l'axe de rotation (le trou du socle reste a cable_x : il ne peut pas se rapprocher, le logement du servo est a x = 21,75)

// Boitier sous le socle (le socle sert de couvercle)
bt_paroi = 2.4;  bt_fond = 3;  bt_hint = 40;     // parois, fond, hauteur interieure (du fond interieur au haut)
bt_h     = bt_fond + bt_hint;                     // hauteur totale du boitier
bt_pos   = socle_cote/2 - 10;                     // trous de vis du socle (+-65)
bt_vis_d = 3.3;  bt_vis_prof = 24;                // avant-trou pour une vis Ø4 (a bois / a tole)
// Plaque a bandes de l'ESP32 (carte de prototypage 95 x 50 mm mesuree, DevKitC-1 enfichee dessus)
esp_L = 95;  esp_W = 50;  esp_pcb = 1.6;          // dimensions et epaisseur de la plaque
esp_pins = 3;                                     // soudures sous la plaque
banc_h = 5;  banc_w = 8;                          // plots sous la plaque : hauteur, diametre
esp_x0 = -socle_cote/2 + bt_paroi + 1.5;          // bord gauche de la plaque
esp_y  = -22;                                     // axe de la plaque
conn_d = 8.1;  conn_z = bt_hint/2;                     // 2 trous ronds pour connecteurs (paroi avant) : diametre, hauteur au-dessus du fond
conn_x_esp = -45;  conn_x_cel = -15;             // position (x) du connecteur de l'ESP32 et de celui des cellules fixes
// Petite carte (33 x 21 mm, connecteurs blancs) : clipsee comme la grande, sur 4 plots
pc_L = 33;  pc_W = 21;  pc_x = 44;  pc_y = -44;  // dimensions, centre dans le boitier
// Bornier vert enfichable 10 points (51 x 21 mm au sol) : les broches de l'embase sortent DESSOUS (soudures + fils),
// il est donc SURELEVE : pose sur un rail cote prise (+y, sans broches) et sur 2 petits appuis aux bouts,
// dessous libre cote broches (-y). Pince aux 2 bouts par un bourrelet. Poser les broches vers -y.
bn_L = 51;  bn_W = 21;  bn_x = -15;  bn_y = 40;  // dimensions, centre dans le boitier
bn_sous = 12;                                    // hauteur libre sous le bornier (broches, soudures, fils)
bn_rail = 6;  bn_appui = 2;                      // largeur du rail cote prise, avancee des appuis sous les bouts
bn_jeu = 0.3;  bn_mur_h = 10;  bn_mur_ep = 2;    // jeu a chaque bout, hauteur des bouts AU-DESSUS du bornier pose, epaisseur
bn_bosse = 0.7;  bn_bosse_z = 6;                 // bourrelet qui pince le bornier (depasse de 0,7 mm) et sa hauteur au-dessus de l'appui
// Passage des cables vers les cellules fixes : trou rectangulaire (coins arrondis) dans la paroi arriere (+y)
pf_L = 20;  pf_H = 10;  pf_x = -45;  pf_z0 = bt_fond;   // longueur, hauteur, position (x), bas du trou (= a ras du fond interieur)
// 4 trous pour visser le boitier sur la planche (memes trous que le support fixe : vis a bois 4 mm, tete fraisee)
bt_fix = [[-52, -63], [52, -63], [-55, 55], [55, 55]];

// Support des cellules (repere de l'axe d'inclinaison)
g     = 4;                        // demi-largeur de la croix centrale (passage des fils)
case_ = 64;                       // emplacement d'une cellule (60 + rebords)
poche = cellule[0] + 1;           // logement de la cellule
prof_poche = 2.5;
S     = 2*(g + case_);            // cote du support (136 mm)
e_ep  = 3;                        // epaisseur de la plaque du support
z_pb  = 10;                       // dessous de la plaque, au-dessus de l'axe
z_pt  = z_pb + e_ep;              // dessus de la plaque
chute = tan(inclinaison) * 2 * case_;
h_in  = prof_poche + 1.5 + chute; // hauteur du sommet (coin interieur) au-dessus de la plaque

// Plateau + fourche (repere : 0 = dessous du plateau)
pl_d  = 100;  pl_ep = 5;
pout_h = 13;                      // hauteur de la poutre (depuis le dessous)
bras_ep = 7;
bras_l  = max(22, sW + jeu + 10); // largeur des bras
A       = S/2 + 2.5;              // face interieure des bras
h_axe   = pout_h + 80;            // hauteur de l'axe d'inclinaison
zc_serv = h_axe - (sL/2 - sDa);   // centre du servo d'inclinaison
bras_h  = max(zc_serv + sEnv/2 + 4, h_axe + 14);
nerv    = 18;                     // longueur des nervures des bras
pied_in = 6;  pied_out = 3;       // debord du pied a l'interieur / a l'exterieur du bras
z_tenon = 3.5;                    // bas du tenon du bras (fond de mortaise a 3 mm)
z_vis_b = 8;                      // hauteur de la vis M3 qui bloque chaque bras
jeu_t   = 0.2;                    // jeu tenon / mortaise (par cote)
oblong  = 0.3;                    // trous de pattes oblongs (+/- 0,3 mm) : entraxe 27,5 a 28 mm

// Servo d'inclinaison monte sur le bras droit (+x), axe vers l'interieur
x_haut_axe = A + bras_ep + sHp + sEp - sHa;  // haut de l'axe (cote interieur)
x_flasque  = x_haut_axe + prof_pal;          // face exterieure des flasques
fl_ep = 6;                                   // epaisseur des flasques
fl_y  = pal_l/2 + 4;                         // demi-largeur des flasques
fl_bas = -(pal_w1/2 + 6);                    // bas des flasques
fl_semelle = 16;                             // semelle vissee sous la plaque
x_vis_fl = x_flasque - fl_ep - fl_semelle/2 - 1;
y_vis_fl = 13;
d_pivot  = 0.5;                              // flasque pivot decalee vers l'interieur (ecart a combler avec des rondelles M3)
// Bornes d'une SM850 (face arriere, deux vis sur UN seul bord) et ouverture correspondante du support
bornes_dist  = 3.5;                          // axe des vis -> bord de la cellule
bornes_ecart = 12;                           // entraxe des deux vis
bornes_d     = 5.5;                          // tete de vis / cosse
bornes_h     = 5.5;                          // depassement sous la cellule
bornes_jeu   = 3.0;                          // jeu autour des vis dans l'ouverture
fen_l = bornes_ecart + bornes_d + 2*bornes_jeu;   // longueur de l'ouverture, le long du bord (23,5 mm)
fen_p = bornes_dist + bornes_d/2 + bornes_jeu;    // profondeur depuis le bord de la cellule (9,25 mm)

assert(x_flasque < A - 0.5, "Le flasque touche le bras : augmenter bras_ep ou verifier les cotes du servo");

echo(str("Cote du support des cellules : ", S, " mm"));
echo(str("Hauteur de l'axe d'inclinaison au-dessus du socle : ", z_plateau + h_axe, " mm"));
echo(str("Ecart flasque / bras cote servo : ", A - x_flasque, " mm"));
echo(str("Ecart flasque / bras cote pivot : ", A - x_flasque + d_pivot, " mm (a combler avec des rondelles M3)"));

// =====================================================================
//  Outils
// =====================================================================
module plaque_arrondie(x, y, h, r) {
    hull() for (i = [r, x - r]) for (j = [r, y - r]) translate([i, j, 0]) cylinder(r = r, h = h);
}

// Forme du palonnier double (dans le plan XY, bras selon Y)
module forme_palonnier(epaisseur, j = jeu) {
    hull() {
        cylinder(d = pal_w1 + 2*j, h = epaisseur);
        for (s = [-1, 1]) translate([0, s*(pal_l/2 - pal_w2/2 + (j > 0 ? 1 : 0)), 0]) cylinder(d = pal_w2 + 2*j, h = epaisseur);
    }
}

// Deux fentes (une par bras du palonnier) pour visser le palonnier depuis l'arriere de la piece :
// les petits trous du palonnier sont espaces de 2 mm, la fente de 1,8 mm + diametre permet d'en viser un.
// Axe Z, bras selon Y.
module fentes_fixation_palonnier(h) {
    for (s = [-1, 1]) hull() for (y = [fix_y0, fix_y1]) translate([0, s*y, 0]) cylinder(d = fix_d, h = h, $fn = 24);
}

// Avant-trou oblong pour les vis des pattes du servo (axe Z, allonge selon X)
module trou_oblong(d, h) { hull() for (t = [-oblong, oblong]) translate([t, 0, 0]) cylinder(d = d, h = h, $fn = 24); }

// Ecrou M3 (piege hexagonal)
module ecrou_m3(h) { cylinder(d = 6.6, h = h, $fn = 6); }

// =====================================================================
//  1. SOCLE  (servo de rotation debout, axe au centre)
// =====================================================================
module socle() {
    difference() {
        union() {
            translate([-socle_cote/2, -socle_cote/2, 0]) plaque_arrondie(socle_cote, socle_cote, socle_ep, 8);
            // logement du servo : les pattes reposent sur le dessus
            translate([cx - sEnv/2, -(sW + jeu_w)/2 - paroi, 0])
                cube([sEnv, sW + jeu_w + 2*paroi, socle_ep + sHp]);
            // anneau anti-basculement du plateau
            difference() {
                cylinder(r = anneau_r, h = anneau_h);
                translate([0, 0, -1]) cylinder(r = anneau_r - anneau_ep, h = anneau_h + 2);
            }
            // nervures entre anneau et plaque
            for (a = [45, 135, 225, 315]) rotate(a)
                translate([anneau_r - 1, -1.5, 0]) cube([12, 3, 10]);
        }
        // poche du servo
        translate([cx - (sL + jeu)/2, -(sW + jeu_w)/2, socle_ep]) cube([sL + jeu, sW + jeu_w, sHp + 1]);
        // avant-trous des vis de pattes
        for (sx = [-1, 1]) for (sy = (sEW > 0 ? [-1, 1] : [0]))
            translate([cx + sx*sEL/2, sy*sEW/2, socle_ep + sHp - 10]) trou_oblong(sDt, 11);
        // sortie du cable du servo (en bas, des deux cotes)
        translate([cx - sEnv/2 - 1, -4, socle_ep]) cube([sEnv + 2, 8, 6]);
        // passage des cables vers le boitier
        translate([cable_x - cable_l/2, -cable_w/2, -1]) plaque_arrondie(cable_l, cable_w, socle_ep + 2, 2);
        // avant-trous (borgnes) pour visser la plaque de nom
        for (sx = [-1, 1]) translate([plq_x + sx*(plq_l/2 - plq_vis_dx), plq_y, socle_ep - plq_pilote_h]) cylinder(d = plq_pilote_d, h = plq_pilote_h + 1, $fn = 24);
        // fixation sur la planche (vis a bois 4 mm)
        for (sx = [-1, 1]) for (sy = [-1, 1])
            translate([sx*(socle_cote/2 - 10), sy*(socle_cote/2 - 10), -1]) {
                cylinder(d = 4.5, h = socle_ep + 2);
                translate([0, 0, socle_ep - 1.5]) cylinder(d1 = 4.5, d2 = 8.5, h = 2.6);
            }
    }
}

// =====================================================================
//  2. PLATEAU TOURNANT  (imprime a plat)
//     + 2 BRAS de fourche separes, emboites dans des mortaises
//       et bloques chacun par une vis M3 x 16 + ecrou
// =====================================================================
// Trou rond avec un conge (arrondi) de rayon rc sur les deux bords, axe Z, de z = 0 a z = h
module trou_conge(d, h, rc) {
    r = d/2; n = 24;
    rotate_extrude($fn = 64) polygon(concat(
        [[0, -1], [r + rc, -1], [r + rc, 0]],
        [for (i = [0 : n]) let (t = -90 - 90*i/n) [r + rc + rc*cos(t), rc + rc*sin(t)]],
        [for (i = [0 : n]) let (t = 180 - 90*i/n) [r + rc + rc*cos(t), h - rc + rc*sin(t)]],
        [[r + rc, h], [r + rc, h + 1], [0, h + 1]]
    ));
}

module plateau() {
    difference() {
        union() {
            cylinder(d = pl_d, h = pl_ep);
            // poutre
            translate([-(A + bras_ep), -bras_l/2, 0]) cube([2*(A + bras_ep), bras_l, pout_h]);
            // pieds qui recoivent les bras
            for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0])
                translate([A - pied_in, -bras_l/2 - nerv, 0]) cube([pied_in + bras_ep + pied_out, bras_l + 2*nerv, pout_h]);
        }
        // rainure sous le plateau : le haut de l'anneau du socle y entre, sans jeu en hauteur
        if (anneau_pen > 0) translate([0, 0, -0.01]) difference() {
            cylinder(r = anneau_r + rainure_jeu, h = anneau_pen + 0.01);
            translate([0, 0, -1]) cylinder(r = anneau_r - anneau_ep - rainure_jeu, h = anneau_pen + 2);
        }
        // logement du palonnier du servo de rotation (dessous)
        translate([0, 0, -0.01]) forme_palonnier(prof_pal + 0.01);
        // creux pour le bossage du servo (le plateau tourne au-dessus)
        translate([0, 0, -0.01]) cylinder(d = d_boss + 3, h = prof_pal - sHa + h_boss + jeu_boss + 0.01);
        // trou d'acces a la vis du palonnier
        translate([0, 0, -1]) cylinder(d = 6, h = pout_h + 2);
        // passage des cables (servo d'inclinaison + cellules) vers le boitier
        translate([cable_px, 0, 0]) trou_conge(cable_d, pout_h, cable_conge);
        // fentes pour fixer le palonnier par le dessus (vis M2 x 6)
        translate([0, 0, -1]) fentes_fixation_palonnier(pl_ep + 2);
        for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0]) {
            // mortaise du bras
            translate([A - jeu_t, -bras_l/2 - jeu_t, 3]) cube([bras_ep + 2*jeu_t, bras_l + 2*jeu_t, pout_h]);
            // vis M3 horizontale (tete a l'exterieur)
            translate([A - 10, 0, z_vis_b]) rotate([0, 90, 0]) cylinder(d = 3.4, h = bras_ep + pied_out + 11, $fn = 24);
            // fente pour glisser l'ecrou M3 par le dessus
            translate([A - 4.4, -3, z_vis_b - 3.2]) cube([2.6, 6, pout_h]);
        }
    }
}

// Bras de fourche (s = 1 : bras droit, cote servo ; s = -1 : bras gauche, cote pivot)
// Profil plat extrude sur l'epaisseur du bras : s'imprime couche sur la face interieure.
module bras(s) {
    mirror([s < 0 ? 1 : 0, 0, 0]) difference() {
        translate([A, 0, 0]) rotate([90, 0, 90]) linear_extrude(bras_ep) union() {
            translate([-bras_l/2, z_tenon]) square([bras_l, bras_h - z_tenon]);
            for (t = [-1, 1]) polygon([[t*bras_l/2, pout_h], [t*(bras_l/2 + nerv), pout_h], [t*bras_l/2, pout_h + 35]]);
        }
        // vis M3 qui bloque le tenon
        translate([A - 1, 0, z_vis_b]) rotate([0, 90, 0]) cylinder(d = 3.4, h = bras_ep + 2, $fn = 24);
        // trou pour attacher les cables (colliers)
        translate([A + bras_ep/2, 0, 45]) rotate([90, 0, 0]) cylinder(d = 4, h = bras_l + 2, center = true);
        if (s > 0) {
            // fenetre du servo d'inclinaison
            translate([A - 1, -(sW + jeu_w)/2, zc_serv - (sL + jeu)/2]) cube([bras_ep + 2, sW + jeu_w, sL + jeu]);
            // avant-trous oblongs des vis de pattes (depuis la face exterieure)
            for (sz = [-1, 1]) for (sy = (sEW > 0 ? [-1, 1] : [0]))
                translate([A + bras_ep + 1, sy*sEW/2, zc_serv + sz*sEL/2]) rotate([0, -90, 0]) trou_oblong(sDt, bras_ep - 0.5);   // borgne : laisse 1,5 mm cote interieur
        } else {
            // trou du pivot (vis M3)
            translate([A - 1, 0, h_axe]) rotate([0, 90, 0]) cylinder(d = 3.4, h = bras_ep + 2, $fn = 24);
        }
    }
}
module plateau_fourche() { plateau(); bras(1); bras(-1); }

// =====================================================================
//  3. SUPPORT DES 4 CELLULES  (plat si inclinaison = 0, imprime a plat)
//     Repere : axe d'inclinaison = axe X, a l'origine.
// =====================================================================
module bloc_incline(sx, sy) {
    P = [sx*g, sy*g, z_pt + h_in];
    difference() {
        translate([sx > 0 ? g : -g - case_, sy > 0 ? g : -g - case_, z_pt - 0.01]) cube([case_, case_, h_in + 1]);
        translate(P) rotate([-sy*inclinaison, sx*inclinaison, 0]) translate([-200, -200, 0]) cube([400, 400, 100]);
    }
}
module poche_cellule(sx, sy) {
    P = [sx*g, sy*g, z_pt + h_in];
    translate(P) rotate([-sy*inclinaison, sx*inclinaison, 0])
        translate([sx*case_/2 - poche/2, sy*case_/2 - poche/2, -prof_poche]) cube([poche, poche, prof_poche + 5]);
}
// Ouverture sous les bornes : du bord du logement jusqu'a fen_p dans la cellule, fen_l de large, centree sur le bord
module ouverture_bornes(sx, sy) {
    P = [sx*g, sy*g, z_pt + h_in];
    h = h_in + e_ep + 2;
    translate(P) rotate([-sy*inclinaison, sx*inclinaison, 0])
        translate([sx*case_/2 - cellule[0]/2, sy*case_/2 - cellule[1]/2, -h])
            translate([sx > 0 ? -(poche - cellule[0])/2 : cellule[0] - fen_p, cellule[1]/2 - fen_l/2, 0])
                plaque_arrondie(fen_p + (poche - cellule[0])/2, fen_l, h, 1.5);
}
// Les deux vis de la cellule (origine = coin mini de la cellule, face arriere en z = 0)
module bornes_cellule(sx) {
    for (j = [-1, 1]) translate([sx > 0 ? bornes_dist : cellule[0] - bornes_dist, cellule[1]/2 + j*bornes_ecart/2, -bornes_h])
        cylinder(d = bornes_d, h = bornes_h, $fn = 24);
}
module support_cellules() {
    difference() {
        union() {
            translate([-S/2, -S/2, z_pb]) cube([S, S, e_ep]);
            for (sx = [-1, 1]) for (sy = [-1, 1]) bloc_incline(sx, sy);
            // tube central pour le clou de calibration
            translate([0, 0, z_pb]) cylinder(d = 2*g + 0.01, h = e_ep + h_in - 2);
        }
        for (sx = [-1, 1]) for (sy = [-1, 1]) {
            poche_cellule(sx, sy);
            // encoche dans le rebord pour faire passer les fils vers la croix centrale
            translate([sx*(g + 0.5) - 3, sy*(g + case_/2) - 3, z_pt + 2]) cube([6, 6, h_in + 2]);
        }
        // trous de passage des fils (dans la croix centrale)
        for (p = [[0, 1], [0, -1], [1, 0], [-1, 0]])
            translate([p[0]*(g + case_/2), p[1]*(g + case_/2), z_pb - 1]) cylinder(d = 5, h = e_ep + h_in + 2);
        // une seule ouverture par cellule, du cote des bornes (bord tourne vers la croix centrale)
        for (sx = [-1, 1]) for (sy = [-1, 1]) ouverture_bornes(sx, sy);
        // trou du clou de calibration (perpendiculaire a la plaque)
        translate([0, 0, z_pb - 1]) cylinder(d = 2.4, h = h_in + e_ep + 2);
        // avant-trous pour visser les flasques par dessous (vis M3 x 10)
        for (sx = [-1, 1]) for (sy = [-1, 1])
            translate([sx*x_vis_fl, sy*y_vis_fl, z_pb - 1]) cylinder(d = 2.6, h = 10);
    }
}

// =====================================================================
//  4. FLASQUES (relient le support a l'axe d'inclinaison)
// =====================================================================
module flasque_base() {
    // plaque verticale (plan YZ) + semelle horizontale sous la plaque du support
    translate([x_flasque - fl_ep, -fl_y, fl_bas]) cube([fl_ep, 2*fl_y, z_pb - fl_bas]);
    translate([x_flasque - fl_ep - fl_semelle, -fl_y, z_pb - 4]) cube([fl_semelle + 0.01, 2*fl_y, 4]);
    // renforts (equerres) entre la plaque verticale et la semelle
    for (s = [-1, 1]) translate([0, s > 0 ? fl_y : -fl_y + 4, 0]) rotate([90, 0, 0]) linear_extrude(4)
        polygon([[x_flasque - fl_ep, z_pb - 4], [x_flasque - fl_ep - fl_semelle + 2, z_pb - 4], [x_flasque - fl_ep, z_pb - 16]]);
}
module trous_semelle() {
    for (sy = [-1, 1]) translate([x_vis_fl, sy*y_vis_fl, z_pb - 6]) cylinder(d = 3.4, h = 8);
}
module flasque_servo() {
    difference() {
        flasque_base();
        // logement du palonnier (face exterieure)
        translate([x_flasque + 0.01, 0, 0]) rotate([0, -90, 0]) forme_palonnier(prof_pal + 0.01);
        // creux pour le bossage du servo
        translate([x_flasque + 0.01, 0, 0]) rotate([0, -90, 0]) cylinder(d = d_boss + 3, h = prof_pal - sHa + h_boss + jeu_boss + 0.01);
        // acces a la vis du palonnier
        translate([x_flasque - fl_ep - 1, 0, 0]) rotate([0, 90, 0]) cylinder(d = 6, h = fl_ep + 2);
        // fentes pour fixer le palonnier depuis la face interieure (vis M2 x 6)
        translate([x_flasque - fl_ep - 1, 0, 0]) rotate([0, 90, 0]) fentes_fixation_palonnier(fl_ep + 2);
        trous_semelle();
    }
}
module flasque_pivot() {
    mirror([1, 0, 0]) difference() {
        translate([-d_pivot, 0, 0]) flasque_base();
        // trou de l'axe M3
        translate([x_flasque - d_pivot - fl_ep - 1, 0, 0]) rotate([0, 90, 0]) cylinder(d = 3.4, h = fl_ep + 2);
        // piege a ecrou M3 (face interieure)
        translate([x_flasque - d_pivot - fl_ep - 0.01, 0, 0]) rotate([0, 90, 0]) ecrou_m3(2.8);
        trous_semelle();
    }
}

// =====================================================================
//  Modeles simplifies (apercu uniquement, non imprimes)
// =====================================================================
module modele_servo(a_pal = 0) {   // servo debout, axe a l'origine (haut de l'axe en z = sHa)
    color("RoyalBlue") {
        translate([cx - sL/2, -sW/2, 0]) cube([sL, sW, sHb]);
        translate([cx - sEnv/2, -sW/2, sHp]) cube([sEnv, sW, sEp]);
        cylinder(d = d_boss, h = h_boss);
    }
    color("White") {
        cylinder(d = 4.8, h = sHa);
        rotate([0, 0, a_pal]) translate([0, 0, sHa - pal_t]) forme_palonnier(pal_t, 0);
    }
}
module modele_cellules() {
    for (sx = [-1, 1]) for (sy = [-1, 1]) {
        P = [sx*g, sy*g, z_pt + h_in];
        translate(P) rotate([-sy*inclinaison, sx*inclinaison, 0])
            translate([sx*case_/2 - cellule[0]/2, sy*case_/2 - cellule[1]/2, -prof_poche + 0.2]) {
                color("MidnightBlue") cube(cellule);
                color("Silver") bornes_cellule(sx);  // bornes du cote de la croix centrale
            }
    }
}


// =====================================================================
//  8. BOITIER  (se place sous le socle ; 4 vis Ø4 x 20 a 25 mm traversent le socle)
//     Imprime tel quel (fond sur le plateau). Le socle ferme le dessus.
//     Alimentation : 2 trous de 6 mm dans la paroi gauche (pas de decoupe USB).
// =====================================================================
module poste_vis(sx, sy) {
    translate([sx*bt_pos, sy*bt_pos, bt_fond - 0.01]) difference() {
        hull() {
            cylinder(d = 12, h = bt_hint + 0.01);
            translate([sx*5 - 1, sy*5 - 1, 0]) cube([2, 2, bt_hint + 0.01]);
        }
        translate([0, 0, bt_hint - bt_vis_prof]) cylinder(d = bt_vis_d, h = bt_vis_prof + 1, $fn = 32);
    }
}
module crochet(x, sy, cy = esp_y, W = esp_W) {      // agrafe qui retient une carte (sy = cote, cy = axe, W = largeur)
    zb = bt_fond + banc_h + esp_pcb;
    y0 = W/2 + 0.4;
    translate([x, cy, 0]) mirror([0, sy < 0 ? 1 : 0, 0]) {
        translate([-4, y0, bt_fond - 0.01]) cube([8, 1.6, zb - bt_fond + 1.8]);
        translate([-4, 0, 0]) rotate([90, 0, 90]) linear_extrude(8)
            polygon([[y0 + 0.3, zb + 0.2], [y0 - 1.0, zb + 0.2], [y0, zb + 1.8], [y0 + 0.3, zb + 1.8]]);
    }
}
// Support d'une carte de prototypage (longueur selon x) : 4 plots + 2 agrafes par grand cote.
// butee_g / butee_d : petites butees aux bouts (gauche / droite) pour qu'elle ne glisse pas
module support_carte(x0, cy, L, W, butee_g = true, butee_d = true) {
    for (sx = [-1, 1]) for (sy = [-1, 1])
        translate([x0 + L/2 + sx*(L/2 - 4.5), cy + sy*(W/2 - 4.5), bt_fond - 0.01]) cylinder(d = banc_w, h = banc_h + 0.01, $fn = 32);
    for (b = [[butee_g, x0 - 2.4], [butee_d, x0 + L + 0.4]]) if (b[0])
        translate([b[1], cy - min(8, W/2 - 2), bt_fond - 0.01]) cube([2, 2*min(8, W/2 - 2), banc_h + esp_pcb + 0.01]);
    for (sy = [-1, 1]) for (f = [0.25, 0.75]) crochet(x0 + f*L, sy, cy, W);
}
// Berceau du bornier vert, sureleve de bn_sous : 2 bouts pinces (bourrelet), rail cote prise, appuis sous les bouts
module support_bornier() {
    z0 = bt_fond + bn_sous;   // dessous du bornier
    // rail sous le cote prise (+y), sur toute la longueur
    translate([bn_x - bn_L/2 - bn_jeu, bn_y + bn_W/2 - bn_rail, bt_fond - 0.01]) cube([bn_L + 2*bn_jeu, bn_rail, bn_sous + 0.01]);
    for (sx = [-1, 1]) {
        xi = bn_x + sx*(bn_L/2 + bn_jeu);   // face interieure du bout
        // bout : du fond jusqu'a bn_mur_h au-dessus du bornier
        translate([sx > 0 ? xi : xi - bn_mur_ep, bn_y - bn_W/2 - bn_mur_ep, bt_fond - 0.01])
            cube([bn_mur_ep, bn_W + 2*bn_mur_ep, bn_sous + bn_mur_h + 0.01]);
        // appui sous le bout du bornier (avant les premieres broches)
        translate([sx > 0 ? xi - bn_appui : xi, bn_y - bn_W/2, bt_fond - 0.01]) cube([bn_appui + 0.01, bn_W, bn_sous + 0.01]);
        // bourrelet horizontal sur la face interieure
        translate([xi, bn_y - bn_W/2 + 2, z0 + bn_bosse_z]) rotate([-90, 0, 0])
            scale([bn_bosse/1.2, 1, 1]) cylinder(r = 1.2, h = bn_W - 4, $fn = 24);
        // petits rebords de coin le long des grands cotes (3 mm de long, 4 mm de haut au-dessus de l'appui)
        for (sy = [-1, 1])
            translate([sx > 0 ? xi - 3 : xi, sy > 0 ? bn_y + bn_W/2 + bn_jeu : bn_y - bn_W/2 - bn_jeu - bn_mur_ep, bt_fond - 0.01])
                cube([3, bn_mur_ep, bn_sous + 4.01]);
    }
}
module boitier() {
    zb = bt_fond + banc_h;
    difference() {
        union() {
            difference() {
                translate([-socle_cote/2, -socle_cote/2, 0]) plaque_arrondie(socle_cote, socle_cote, bt_h, 8);
                translate([-socle_cote/2 + bt_paroi, -socle_cote/2 + bt_paroi, bt_fond])
                    plaque_arrondie(socle_cote - 2*bt_paroi, socle_cote - 2*bt_paroi, bt_h, 8 - bt_paroi);
            }
            for (sx = [-1, 1]) for (sy = [-1, 1]) poste_vis(sx, sy);
            // grande carte : 4 plots (les soudures passent dessous), butee cote USB, agrafes (la paroi sert de butee a gauche)
            support_carte(esp_x0, esp_y, esp_L, esp_W, butee_g = false);
            // petite carte et bornier vert
            support_carte(pc_x - pc_L/2, pc_y, pc_L, pc_W);
            support_bornier();
        }
        // passage des cables vers les cellules fixes (paroi arriere)
        // bas droit (a ras du fond, les cables glissent sans marche), coins du haut arrondis
        translate([pf_x, socle_cote/2 - bt_paroi - 1, 0]) rotate([-90, 0, 0]) mirror([0, 1, 0]) hull() {
            translate([-pf_L/2, pf_z0, 0]) cube([pf_L, 0.01, bt_paroi + 2]);
            for (sx = [-1, 1]) translate([sx*(pf_L/2 - 2), pf_z0 + pf_H - 2, 0]) cylinder(r = 2, h = bt_paroi + 2, $fn = 24);
        }
        // 4 trous fraises pour visser le boitier sur la planche (comme le support fixe)
        for (p = bt_fix) translate([p[0], p[1], 0]) {
            translate([0, 0, -1]) cylinder(d = fx_vis_d, h = bt_fond + 2, $fn = 32);
            translate([0, 0, bt_fond - 2]) cylinder(d1 = fx_vis_d, d2 = 8.5, h = 2.001, $fn = 32);
        }
        // 2 trous ronds dans la paroi avant : connecteur de l'ESP32 (alimentation) et connecteur des cellules fixes
        for (x = [conn_x_esp, conn_x_cel]) translate([x, -socle_cote/2 - 1, bt_fond + conn_z]) rotate([-90, 0, 0]) cylinder(d = conn_d, h = bt_paroi + 2, $fn = 48);
    }
}
// Modeles pour le controle (non imprimes)
module modele_esp32_carte() {
    zb = bt_fond + banc_h;
    translate([esp_x0, esp_y - esp_W/2, zb]) cube([esp_L, esp_W, esp_pcb]);                                   // plaque a bandes
    // ESP32-S3 DevKitC-1 (69 x 25,4 mm) enfichee sur la plaque, bord USB deborde de 5 mm
    translate([esp_x0 + esp_L + 5 - 69, esp_y + esp_W/2 - 2 - 25.4, zb + esp_pcb]) cube([69, 25.4, 8.5 + 1.6 + 3]);
}
module modele_esp32_broches() {   // zone des soudures sous la plaque (a 11 mm des bords, pour laisser les plots libres)
    zb = bt_fond + banc_h;
    translate([esp_x0 + 11, esp_y - esp_W/2 + 11, zb - esp_pins]) cube([esp_L - 22, esp_W - 22, esp_pins]);
}
module modele_esp32() { modele_esp32_carte(); modele_esp32_broches(); }

// =====================================================================
//  Assemblage
// =====================================================================
module assemblage() {
    color("Tan") socle();
    color("White") translate([plq_x - plq_l/2, plq_y - plq_w/2, socle_ep]) plaque_nom();
    color("SlateGray") translate([0, 0, -bt_h]) boitier();
    color("SeaGreen") translate([0, 0, -bt_h]) modele_esp32();
    translate([0, 0, socle_ep]) modele_servo(angle_rotation);
    translate([0, 0, z_plateau + eclate]) rotate([0, 0, angle_rotation]) {
        color("Orange") plateau();
        color("Coral") { bras(1); bras(-1); }
        // servo d'inclinaison : axe vers -x, au niveau de l'axe d'inclinaison
        translate([x_haut_axe, 0, h_axe]) rotate([0, -90, 0]) rotate([0, 0, 180]) translate([0, 0, -sHa]) modele_servo(-angle_inclinaison);
        translate([0, 0, h_axe + eclate]) rotate([angle_inclinaison, 0, 0]) {
            color("Gold") support_cellules();
            color("DarkOrange") { flasque_servo(); flasque_pivot(); }
            translate([0, 0, eclate]) modele_cellules();
            color("Gray") translate([0, 0, z_pb]) cylinder(d = 2.2, h = h_in + e_ep + 25);
        }
    }
}

// =====================================================================
//  9. SUPPORT FIXE A 2 CELLULES  (plein sud, visse sur une planche)
//     Meme logement et meme ouverture de bornes que le support du tracker.
//     Dessous creux : une plaque inclinee portee par 2 flancs et 2 nervures, ouvert a l'arriere.
//     Les bornes sont du cote haut de la cellule : les fils sortent par la fenetre puis par l'arriere (nord).
//     Imprime a plat ; prevoir des supports sous la plaque inclinee (surplomb de 55 deg).
//     Repere : x = est-ouest, y = nord (+) / sud (-), z = vers le haut.
// =====================================================================
fx_angle_a = 35;           // inclinaison de la cellule de gauche (degres, 0 = a plat), face au sud
fx_angle_b = 35;           // inclinaison de la cellule de droite
fx_rim     = 4;            // rebord autour du logement
fx_lp      = poche + 2*fx_rim;   // longueur de la pente (69 mm) = largeur d'un bloc
fx_zb      = 8;            // hauteur de la face avant, mesuree depuis le dessous de la plaque
fx_base    = 4;            // epaisseur de la plaque de base
fx_ecart   = 12;           // espace entre les deux blocs
fx_mx = 14; fx_mav = 12; fx_mar = 12;   // marges de la plaque : cotes, avant, arriere
fx_fen_prof = 16;          // profondeur de l'encoche des bornes
fx_plaq    = 5.5;          // epaisseur de la plaque inclinee (3 mm sous le fond du logement)
fx_paroi   = 3;            // epaisseur des flancs et des nervures
fx_nerv_dx = 17;           // distance des nervures a l'axe du bloc
fx_vis_d   = 4.5;          // trous de la plaque (vis a bois 4 mm)
fx_xa = -(fx_ecart/2 + fx_lp);     // bord gauche du bloc A
fx_xb = fx_ecart/2;                // bord gauche du bloc B
fx_wtot = 2*fx_lp + fx_ecart;
fx_runmax = max(fx_lp*cos(fx_angle_a), fx_lp*cos(fx_angle_b));

// repere de la pente : x = est-ouest, y = montee de la pente, z = normale (face de la cellule)
module repere_pente(x0, a) { translate([x0, 0, fx_zb]) rotate([a, 0, 0]) children(); }

module cale_fixe(x0, a) {
    xs = [fx_paroi, fx_lp/2 - fx_nerv_dx - fx_paroi/2, fx_lp/2 - fx_nerv_dx + fx_paroi/2, fx_lp/2 + fx_nerv_dx - fx_paroi/2, fx_lp/2 + fx_nerv_dx + fx_paroi/2, fx_lp - fx_paroi];
    difference() {
        translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(fx_lp)
            polygon([[0, 0], [fx_lp*cos(a), 0], [fx_lp*cos(a), fx_zb + fx_lp*sin(a)], [0, fx_zb]]);
        // dessous creux : 3 couloirs ouverts vers l'arriere, separes par 2 flancs et 2 nervures
        repere_pente(x0, a) for (k = [0, 2, 4])
            translate([xs[k], -1, -fx_plaq - 200]) cube([xs[k + 1] - xs[k], fx_lp + 200, 200]);
    }
}
module logement_fixe(x0, a) {
    repere_pente(x0, a) {
        translate([fx_rim, fx_rim, -prof_poche]) cube([poche, poche, prof_poche + 8]);
        // encoche sous les bornes, du bord haut de la cellule vers l'arriere
        translate([fx_rim + poche/2 - fen_l/2, fx_rim + (poche - cellule[1])/2 + cellule[1] - fen_p, -fx_fen_prof])
            cube([fen_l, fx_lp, fx_fen_prof + 8]);
    }
}
module support_fixe() {
    difference() {
        union() {
            translate([-fx_wtot/2 - fx_mx, -fx_mav, 0]) plaque_arrondie(fx_wtot + 2*fx_mx, fx_runmax + fx_mav + fx_mar, fx_base, 4);
            cale_fixe(fx_xa, fx_angle_a);
            cale_fixe(fx_xb, fx_angle_b);
        }
        logement_fixe(fx_xa, fx_angle_a);
        logement_fixe(fx_xb, fx_angle_b);
        // 4 trous fraisés sur les cotes (vis a bois)
        for (sx = [-1, 1]) for (y = [12, fx_runmax - 12]) translate([sx*(fx_wtot/2 + fx_mx/2), y, 0]) {
            translate([0, 0, -1]) cylinder(d = fx_vis_d, h = fx_base + 2);
            translate([0, 0, fx_base - 2]) cylinder(d1 = fx_vis_d, d2 = 8.5, h = 2.001);
        }
        // reperes graves dans la marge avant : angle de chaque cellule et SUD
        translate([fx_xa + fx_lp/2, -fx_mav/2, fx_base - 0.6]) linear_extrude(1) text(str(fx_angle_a, "°"), size = 5, halign = "center", valign = "center");
        translate([fx_xb + fx_lp/2, -fx_mav/2, fx_base - 0.6]) linear_extrude(1) text(str(fx_angle_b, "°"), size = 5, halign = "center", valign = "center");
        translate([0, -fx_mav/2, fx_base - 0.6]) linear_extrude(1) text("SUD", size = 4, halign = "center", valign = "center");
    }
}
module modele_cellules_fixes() {
    for (c = [[fx_xa, fx_angle_a], [fx_xb, fx_angle_b]]) repere_pente(c[0], c[1])
        translate([fx_rim + (poche - cellule[0])/2, fx_rim + (poche - cellule[1])/2, -prof_poche + 0.2]) {
            color("MidnightBlue") cube(cellule);
            color("Silver") for (j = [-1, 1])
                translate([cellule[0]/2 + j*bornes_ecart/2, cellule[1] - bornes_dist, -bornes_h]) cylinder(d = bornes_d, h = bornes_h, $fn = 24);
        }
}

// =====================================================================
//  10. PLAQUE DE NOM  (se colle sur le socle, au bord avant)
//      Texte en relief : imprimer d'une couleur, puis changer de filament
//      a la couche de 2,4 mm pour le texte et le cadre.
// =====================================================================
plq_ligne1 = "TRACKER SOLAIRE";             // nom du projet
plq_ligne2 = "HEIG-VD  2026";               // ecole et annee
plq_ligne3 = "Thiébaud & Missègue";         // auteurs
plq_l = 104; plq_w = 27;            // dimensions de la plaque (27 = largeur max : 1,5 mm de l'anneau, 1,5 mm du bord du socle)
plq_vis_dx = 7;                     // distance des trous de vis au bout de la plaque
plq_vis_d  = 3.4;                   // trou de passage (vis M3 a tete fraisee, 5 ou 6 mm de long)
plq_pilote_d = 2.6; plq_pilote_h = 3.4;   // avant-trou borgne dans le socle (reste 0,6 mm sous le fond)
plq_h = 2.4; plq_rel = 0.8;         // epaisseur de la plaque, hauteur du relief
plq_x = 0;  plq_y = -60;            // centre de la plaque sur le socle
module plaque_nom() {
    difference() {
        union() {
            plaque_arrondie(plq_l, plq_w, plq_h, 3);
            translate([0, 0, plq_h - 0.01]) linear_extrude(plq_rel + 0.01) {
                // cadre fin
                difference() {
                    translate([2, 2]) offset(r = 1.5) offset(delta = -1.5) square([plq_l - 4, plq_w - 4]);
                    translate([3, 3]) offset(r = 1) offset(delta = -1) square([plq_l - 6, plq_w - 6]);
                }
                // 3 lignes : projet (plus grand), ecole + annee, auteurs
                translate([plq_l/2, plq_w - 6.7]) text(plq_ligne1, size = 5.0, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
                translate([plq_l/2, plq_w/2 - 0.2]) text(plq_ligne2, size = 4.2, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
                translate([plq_l/2, 6.9])           text(plq_ligne3, size = 4.2, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
            }
        }
        // 2 trous fraises aux deux bouts
        for (sx = [-1, 1]) translate([plq_l/2 + sx*(plq_l/2 - plq_vis_dx), plq_w/2, 0]) {
            translate([0, 0, -1]) cylinder(d = plq_vis_d, h = plq_h + 2, $fn = 32);
            translate([0, 0, plq_h - 1.5]) cylinder(d1 = plq_vis_d, d2 = plq_vis_d + 3.02, h = 1.51, $fn = 32);
        }
    }
}

// =====================================================================
//  Pieces posees dans le bon sens pour l'impression
// =====================================================================
if (piece == "assemblage")       assemblage();
if (piece == "socle")            socle();
if (piece == "plateau")          plateau();
if (piece == "boitier")          boitier();
if (piece == "bras_servo")       rotate([0, -90, 0]) translate([-A, 0, 0]) bras(1);
if (piece == "bras_pivot")       rotate([0, 90, 0]) translate([A, 0, 0]) bras(-1);
if (piece == "support_cellules") translate([0, 0, -z_pb]) support_cellules();
if (piece == "support_fixe")     support_fixe();
if (piece == "plaque")           plaque_nom();
if (piece == "flasque_servo")    rotate([0, 90, 0]) translate([-x_flasque, 0, 0]) flasque_servo();
if (piece == "flasque_pivot")    rotate([0, -90, 0]) translate([x_flasque - d_pivot, 0, 0]) flasque_pivot();

// =====================================================================
//  Controle (usage interne) : un composant de l'assemblage a la fois
// =====================================================================
module repere_fourche() { translate([0, 0, z_plateau + eclate]) rotate([0, 0, angle_rotation]) children(); }
module repere_incl() { repere_fourche() translate([0, 0, h_axe + eclate]) rotate([angle_inclinaison, 0, 0]) children(); }
if (piece == "c_socle")        socle();
if (piece == "c_servo_pan")    translate([0, 0, socle_ep]) modele_servo(angle_rotation);
if (piece == "c_plateau")      repere_fourche() plateau();
if (piece == "c_bras")         repere_fourche() { bras(1); bras(-1); }
if (piece == "c_servo_incl")   repere_fourche() translate([x_haut_axe, 0, h_axe]) rotate([0, -90, 0]) rotate([0, 0, 180]) translate([0, 0, -sHa]) modele_servo(-angle_inclinaison);
if (piece == "c_support")      repere_incl() support_cellules();
if (piece == "c_flasques")     repere_incl() { flasque_servo(); flasque_pivot(); }
if (piece == "c_cellules")     repere_incl() modele_cellules();
if (piece == "c_cellules_fixes") modele_cellules_fixes();
