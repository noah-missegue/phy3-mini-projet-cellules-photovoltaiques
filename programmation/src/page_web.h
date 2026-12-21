#pragma once
// Page web de commande, servie par l'ESP32 sur http://192.168.4.1
// (HTML + CSS + JavaScript dans un seul texte, stocké en mémoire flash).
#include <pgmspace.h>

const char PAGE_WEB[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Tracker solaire</title>
<style>
:root{
  --fond:#f4f1ea;--carte:#fffdf8;--texte:#1f1d1a;--doux:#6b665d;--bord:#e2dccf;
  --accent:#d9822b;--accent-texte:#fff;--ok:#2f8a4e;--sim:#3b6fd1;--danger:#c0392b;
  --champ:#fff;
}
@media (prefers-color-scheme:dark){:root{
  --fond:#15140f;--carte:#201e18;--texte:#eeeae0;--doux:#a39d90;--bord:#36322a;
  --accent:#f0a04b;--accent-texte:#1b1205;--ok:#5cc27e;--sim:#7da2ef;--danger:#ef6b5b;
  --champ:#2a2720;
}}
*{box-sizing:border-box}
body{margin:0;background:var(--fond);color:var(--texte);
  font:16px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;-webkit-text-size-adjust:100%}
main{max-width:560px;margin:0 auto;padding:16px 16px 40px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:4px 0 16px}
h1{font-size:1.35rem;margin:0}
h2{font-size:1rem;margin:0 0 12px;color:var(--doux);font-weight:600;text-transform:uppercase;letter-spacing:.04em}
.badge{padding:6px 12px;border-radius:999px;font-size:.85rem;font-weight:600;white-space:nowrap;
  background:var(--bord);color:var(--texte)}
.badge.actif{background:var(--ok);color:#fff}
.badge.sim{background:var(--sim);color:#fff}
.badge.perdu{background:var(--danger);color:#fff}
.carte{background:var(--carte);border:1px solid var(--bord);border-radius:14px;padding:16px;margin-bottom:16px}
.segments{display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;background:var(--bord);border-radius:10px;padding:4px;margin-bottom:16px}
.segments input{position:absolute;opacity:0;pointer-events:none}
.segments label{text-align:center;padding:10px 6px;border-radius:7px;font-weight:600;cursor:pointer;color:var(--doux)}
.segments input:checked+label{background:var(--carte);color:var(--texte);box-shadow:0 1px 3px rgba(0,0,0,.15)}
.grille{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.champ{display:flex;flex-direction:column;gap:4px;min-width:0}
.champ span{font-size:.85rem;color:var(--doux)}
input[type=number],input[type=text],input[type=date],input[type=time]{width:100%;min-width:0;font:inherit;color:var(--texte);
  background:var(--champ);border:1px solid var(--bord);border-radius:8px;padding:10px;appearance:none;-webkit-appearance:none}
.signe{display:flex;gap:6px}
.signe button{padding:0 14px;font-size:1.1rem;flex:none}
.case{display:flex;align-items:center;gap:10px;margin-bottom:12px;cursor:pointer}
.case input{width:20px;height:20px;accent-color:var(--accent)}
.aide{font-size:.85rem;color:var(--doux);margin:8px 0 0}
.horloge-tel{font-variant-numeric:tabular-nums;font-size:1.1rem;font-weight:600;margin:0 0 12px}
.boutons{display:grid;grid-template-columns:2fr 1fr;gap:10px;margin-top:16px}
button,.bouton{font:inherit;font-weight:600;border:0;border-radius:10px;padding:13px;cursor:pointer;text-align:center;text-decoration:none}
.principal{background:var(--accent);color:var(--accent-texte)}
.secondaire{background:var(--bord);color:var(--texte)}
.danger{background:transparent;color:var(--danger);border:1px solid var(--danger)}
button:disabled{opacity:.5;cursor:default}
.principal:disabled{background:var(--doux);color:var(--fond);opacity:1}
.message{margin:12px 0 0;font-size:.9rem;min-height:1.2em}
.message.erreur{color:var(--danger)}
.message.ok{color:var(--ok)}
.cache{display:none!important}
.mesures{display:grid;grid-template-columns:1fr 1fr;gap:12px 16px}
.mesure span{display:block;font-size:.8rem;color:var(--doux)}
.mesure b{font-size:1.15rem;font-variant-numeric:tabular-nums}
.mesure.large{grid-column:1/-1}
table{width:100%;border-collapse:collapse;margin-top:14px;font-variant-numeric:tabular-nums;font-size:.92rem}
th,td{text-align:right;padding:6px 4px;border-top:1px solid var(--bord)}
th:first-child,td:first-child{text-align:left}
th{font-weight:600;color:var(--doux);font-size:.8rem}
.ligne-boutons{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}
.curseur{display:flex;flex-direction:column;gap:6px;margin-bottom:16px}
.curseur div{display:flex;justify-content:space-between;align-items:baseline;gap:8px}
.curseur span{font-size:.85rem;color:var(--doux)}
.curseur b{font-variant-numeric:tabular-nums;font-size:1.1rem}
.curseur input{width:100%;height:32px;accent-color:var(--accent)}
.curseur input:disabled{opacity:.4}
</style>
</head>
<body>
<main>
<header>
  <h1>☀ Tracker solaire</h1>
  <span id="badge" class="badge">Connexion…</span>
</header>

<section class="carte">
  <h2>Lancer</h2>
  <div class="segments" role="radiogroup">
    <input type="radio" name="mode" id="mode-normal" value="normal" checked>
    <label for="mode-normal">Suivi du soleil</label>
    <input type="radio" name="mode" id="mode-sim" value="simulation">
    <label for="mode-sim">Simulation</label>
    <input type="radio" name="mode" id="mode-test" value="test">
    <label for="mode-test">Test moteurs</label>
  </div>

  <label class="case" id="bloc-heure-tel">
    <input type="checkbox" id="heure-tel" checked>
    <span>Utiliser l'heure du téléphone</span>
  </label>
  <p class="horloge-tel" id="horloge-tel"></p>

  <div class="grille" id="bloc-date">
    <label class="champ"><span id="txt-date">Date</span><input type="date" id="date"></label>
    <label class="champ"><span id="txt-heure">Heure</span><input type="time" id="heure" step="1"></label>
  </div>

  <div class="grille" id="bloc-coords" style="margin-top:12px">
    <div class="champ geo"><span>Latitude (° N, − = Sud)</span>
      <div class="signe"><input type="number" id="lat" step="any" inputmode="decimal"><button type="button" class="secondaire" data-signe="lat" aria-label="Changer le signe de la latitude">±</button></div></div>
    <div class="champ geo"><span>Longitude (° E, − = Ouest)</span>
      <div class="signe"><input type="number" id="lon" step="any" inputmode="decimal"><button type="button" class="secondaire" data-signe="lon" aria-label="Changer le signe de la longitude">±</button></div></div>
    <label class="champ geo"><span>Décalage UTC (h)</span><input type="number" id="utc" step="0.5" inputmode="decimal"></label>
    <label class="champ" id="bloc-facteur"><span>Accélération (×)</span><input type="number" id="facteur" min="1" max="10000" step="1" inputmode="numeric"></label>
    <label class="champ" id="bloc-ualim"><span>Tension de l'alimentation (V)</span><input type="number" id="ualim" min="3" max="7" step="0.01" inputmode="decimal"></label>
  </div>

  <div id="bloc-test">
    <label class="curseur">
      <div><span>Servo rotation (azimut)</span><b id="t-az-v">—</b></div>
      <span id="t-az-reel">Position réelle : —</span>
      <input type="range" id="t-az" min="0" max="180" step="1" value="0">
    </label>
    <label class="curseur">
      <div><span>Servo inclinaison (panneaux)</span><b id="t-inc-v">—</b></div>
      <span id="t-inc-reel">Position réelle : —</span>
      <input type="range" id="t-inc" min="0" max="180" step="1" value="90">
    </label>
    <div class="ligne-boutons" style="grid-template-columns:1fr 1fr 1fr;margin-top:0">
      <button class="secondaire" data-az="0" data-inc="0">Position 0</button>
      <button class="secondaire" data-az="90" data-inc="90">Milieu</button>
      <button class="secondaire" data-az="180" data-inc="90">Rotation 180°</button>
      <button class="secondaire" data-az="90" data-inc="0">Incl. 0°</button>
      <button class="secondaire" data-az="90" data-inc="45">Incl. 45°</button>
      <button class="secondaire" data-az="90" data-inc="180">Incl. 180°</button>
    </div>
    <p class="horloge-tel" id="t-duree" style="margin:16px 0 0"></p>
    <table>
      <thead><tr><th>Panneau (en direct)</th><th>U (V)</th><th>P (mW)</th><th>E (mWh)</th></tr></thead>
      <tbody id="t-panneaux"></tbody>
    </table>
  </div>
  <p class="aide" id="aide-mode"></p>

  <div class="boutons" id="bloc-boutons">
    <button class="principal" id="btn-lancer">Lancer</button>
    <button class="secondaire" id="btn-arreter">Arrêter</button>
    <button class="secondaire" id="btn-pos0" style="grid-column:1/-1">Position 0</button>
    <button class="danger" id="btn-reset" style="grid-column:1/-1">Reset (temps et énergies à zéro)</button>
  </div>
  <p class="message" id="message"></p>
</section>

<section class="carte" id="carte-direct">
  <h2>En direct</h2>
  <div class="mesures">
    <div class="mesure large"><span id="txt-heure-tracker">Heure du tracker</span><b id="v-heure">—</b></div>
    <div class="mesure"><span>Soleil : azimut</span><b id="v-saz">—</b></div>
    <div class="mesure"><span>Soleil : élévation</span><b id="v-sel">—</b></div>
    <div class="mesure"><span>Servo rotation</span><b id="v-raz">—</b></div>
    <div class="mesure"><span>Servo inclinaison</span><b id="v-rinc">—</b></div>
    <div class="mesure"><span>Puissance totale (mobiles)</span><b id="v-ptot">—</b></div>
    <div class="mesure"><span>Énergie totale (mobiles)</span><b id="v-etot">—</b></div>
    <div class="mesure"><span id="txt-ptot-fixes">Puissance totale (fixes)</span><b id="v-ptot-fixes">—</b></div>
    <div class="mesure"><span id="txt-etot-fixes">Énergie totale (fixes)</span><b id="v-etot-fixes">—</b></div>
    <div class="mesure"><span id="txt-pconso">Consommation (servos + ESP32)</span><b id="v-pconso">—</b></div>
    <div class="mesure"><span>Énergie consommée</span><b id="v-econso">—</b></div>
    <div class="mesure large"><span>Bilan net (énergie mobiles − énergie consommée)</span><b id="v-enet">—</b></div>
  </div>
  <table>
    <thead><tr><th>Panneau</th><th>U (V)</th><th>P (mW)</th><th>E (mWh)</th></tr></thead>
    <tbody id="panneaux"></tbody>
  </table>
  <p class="aide" id="aide-fixes">Cellules fixes : P et E sont multipliées par 2 (2 cellules = 4 panneaux fixes équivalents).</p>
</section>

<section class="carte" id="carte-mesures">
  <h2>Mesures enregistrées</h2>
  <p class="aide" id="v-memoire" style="margin:0">—</p>
  <div class="ligne-boutons">
    <a class="bouton secondaire" href="/mesures.csv" download="mesures.csv">CSV panneaux mobiles</a>
    <a class="bouton secondaire" href="/mesures_fixes.csv" download="mesures_fixes.csv">CSV cellules fixes</a>
    <button class="danger" id="btn-effacer" style="grid-column:1/-1">Effacer les deux fichiers</button>
  </div>
</section>
</main>

<script>
const $ = id => document.getElementById(id);
const deux = n => String(n).padStart(2, "0");
const dateIso = d => d.getFullYear() + "-" + deux(d.getMonth() + 1) + "-" + deux(d.getDate());
const heureIso = d => deux(d.getHours()) + ":" + deux(d.getMinutes()) + ":" + deux(d.getSeconds());
const POINTS = ["N","NE","E","SE","S","SO","O","NO"];
const cardinal = az => POINTS[Math.round(az / 45) % 8];

let utcModifie = false;   // l'utilisateur a changé le décalage à la main
let premierEtat = true;   // pré-remplir les champs une seule fois
let dernierEtat = null;

function mode() { return $("mode-test").checked ? "test" : $("mode-sim").checked ? "simulation" : "normal"; }
// Simulation : toujours l'heure du téléphone, la journée simulée démarre à l'appui sur Lancer
function heureTelephone() { return mode() === "simulation" || (mode() === "normal" && $("heure-tel").checked); }

// Décalage UTC du téléphone pour la date choisie (gère l'heure d'été)
function decalageTelephone() {
  let d = new Date();
  if (!heureTelephone() && $("date").value) {
    const t = new Date($("date").value + "T" + ($("heure").value || "12:00"));
    if (!isNaN(t)) d = t;
  }
  return -d.getTimezoneOffset() / 60;
}
function majDecalage() { if (!utcModifie) $("utc").value = decalageTelephone(); }

function majAffichageMode() {
  const sim = mode() === "simulation";
  const test = mode() === "test";
  $("bloc-heure-tel").classList.toggle("cache", sim || test);
  $("horloge-tel").classList.toggle("cache", !heureTelephone());
  $("bloc-date").classList.toggle("cache", heureTelephone() || test);
  // Test moteurs : seule la tension de l'alimentation est utile (énergie consommée du test)
  document.querySelectorAll("#bloc-coords .geo").forEach(x => x.classList.toggle("cache", test));
  $("bloc-test").classList.toggle("cache", !test);
  // « En direct » et « Mesures enregistrées » : seulement en suivi du soleil
  $("carte-direct").classList.toggle("cache", mode() !== "normal");
  $("carte-mesures").classList.toggle("cache", mode() !== "normal");
  $("btn-lancer").classList.remove("cache");
  $("btn-lancer").disabled = $("btn-arreter").disabled = false;
  $("btn-reset").classList.toggle("cache", !test);
  $("btn-pos0").classList.toggle("cache", test);
  $("bloc-facteur").classList.toggle("cache", !sim);
  $("bloc-ualim").classList.toggle("cache", sim);  // consommation : suivi du soleil et test de production
  if (test) { majTest(); return; }
  majLancer();
  const f = Number($("facteur").value) || 600;
  $("aide-mode").textContent = sim
    ? "Journée d'aujourd'hui à cette position, en accéléré ×" + f + " (1 s réelle = " + dureeTexte(f) + ") : "
      + "elle démarre tout de suite au lever du soleil et s'arrête toute seule au coucher, en position 0. Rien n'est enregistré."
    : "Le tracker suit le soleil en temps réel et enregistre une ligne par minute, du lever au coucher du soleil. "
      + "Entrer la tension réglée sur l'alimentation : elle sert à calculer l'énergie consommée.";
  majDecalage();
}
// Suivi du soleil / simulation : Lancer seulement à l'arrêt et en position 0
function majLancer() {
  const e = dernierEtat;
  const libre = e && !e.actif && !e.test_prod;
  $("btn-lancer").disabled = !(libre && e.pos0);
  $("btn-pos0").disabled = !libre || e.pos0;
  $("btn-pos0").textContent = !e ? "Position 0"
    : e.actif || e.test_prod ? "Position 0 (arrêter d'abord)"
    : e.pos0 ? "En position 0 : prêt à lancer"
    : "Position 0 (obligatoire avant Lancer)";
}
function dureeTexte(s) {
  if (s < 60) return s + " s";
  if (s < 3600) return +(s / 60).toFixed(1) + " min";
  return +(s / 3600).toFixed(2) + " h";
}

// ----- Test des moteurs -----
// Les curseurs fixent la consigne ; l'ESP32 y amène les servos à 20°/s au plus.
// Rotation affichée : 0° en position 0 (Est), 180° après le demi-tour (Ouest).
// Le servo, lui, est à 180° en position 0 : on convertit dans les deux sens ici.
const rotation = az => 180 - az;
let curseursInitialises = false;
let envoiEnCours = false, envoiEnAttente = false;

function majValeursCurseurs() {
  $("t-az-v").textContent = $("t-az").value + "°";
  $("t-inc-v").textContent = $("t-inc").value + "°";
}

function majTest() {
  const e = dernierEtat;
  if (e && !curseursInitialises) {  // partir de la position actuelle des servos
    curseursInitialises = true;
    $("t-az").value = Math.round(rotation(e.consigne_az));
    $("t-inc").value = Math.round(e.consigne_inc);
  }
  majValeursCurseurs();
  // Test de production : E n'a de sens que depuis un Lancer fait dans cet onglet
  const testFait = e && e.test_fait;
  if (e) {
    // Production de chaque panneau mobile, mise à jour à chaque lecture de l'état
    const en = v => testFait ? (v * 1000).toFixed(3) : "—";
    const ligne = (nom, p) => "<tr><td>" + nom + "</td><td>" + p.u.toFixed(3)
      + "</td><td>" + (p.p * 1000).toFixed(0) + "</td><td>" + en(p.e) + "</td></tr>";
    const total = (nom, p, en_) => "<tr><th>" + nom + "</th><th></th><th>" + (p * 1000).toFixed(0) + "</th><th>" + en(en_) + "</th></tr>";
    // Cellules fixes : P et E déjà multipliées par facteur_fixes (comme dans « En direct »)
    $("t-panneaux").innerHTML = e.panneaux.map((p, i) => ligne(i + 1, p)).join("")
      + total("Total mobiles", e.p_tot, e.e_tot)
      + e.fixes.map((p, i) => ligne("Fixe " + (i + 1) + " ×" + e.facteur_fixes, p)).join("")
      + total("Total fixes", e.p_tot_fixes, e.e_tot_fixes)
      // Consommation (servos + ESP32) et bilan net, mesurés pendant le test seulement
      + "<tr><td>Consommation" + (e.test_prod ? " (" + e.i_conso.toFixed(3) + " A)" : "") + "</td><td>"
      + (testFait ? e.ualim.toFixed(2) : "") + "</td><td>" + (e.test_prod ? (e.p_conso * 1000).toFixed(0) : "—")
      + "</td><td>" + en(e.e_conso) + "</td></tr>"
      + "<tr><th>Bilan net mobiles</th><th></th><th></th><th>" + en(e.e_tot - e.e_conso) + "</th></tr>";
    $("t-duree").textContent = !testFait ? ""
      : (e.test_prod ? "Test en cours : " : e.test_duree > 0 ? "Test terminé : " : "Test à zéro : ") + dureeHms(e.test_duree);
    $("t-az-reel").textContent = "Position réelle : " + rotation(e.servo_az).toFixed(0) + "°";
    $("t-inc-reel").textContent = "Position réelle : " + e.servo_inc.toFixed(0) + "°";
  }
  const bloque = !e || e.actif || e.test_prod;
  document.querySelectorAll("#bloc-test input, #bloc-test button").forEach(x => x.disabled = bloque);
  // Lancer (test de production) : seulement quand les panneaux sont arrivés au milieu
  const pret = e && !bloque && [e.consigne_az, e.consigne_inc, e.servo_az, e.servo_inc].every(a => Math.abs(a - 90) < 0.5);
  $("bloc-boutons").classList.remove("cache");
  $("btn-lancer").disabled = !pret;
  $("btn-arreter").disabled = !(e && (e.actif || e.test_prod));
  $("btn-reset").disabled = !e || e.actif;
  $("aide-mode").textContent = !e ? "Connexion à l'ESP32…"
    : e.actif ? "Le tracker tourne : appuyer sur Arrêter pour tester les moteurs."
    : e.test_prod ? "Test de production en cours : les panneaux restent au milieu. Arrêter pour finir le test."
    : "Rotation : 0° = Est (cellules fixes, position 0), 90° = Sud, 180° = Ouest. "
      + "Inclinaison : 0° = panneaux vers l'avant, 90° = à plat, 180° = vers l'arrière. "
      + "Les servos bougent à 20°/s au plus. "
      + (pret ? "Panneaux au milieu : Lancer démarre le test de production (énergie de chaque panneau jusqu'à Arrêter)."
              : "Pour un test de production, appuyer sur Milieu puis attendre que les panneaux y soient : Lancer devient actif.");
}
function dureeHms(s) {
  return Math.floor(s / 3600) + " h " + deux(Math.floor(s / 60) % 60) + " min " + deux(Math.floor(s) % 60) + " s";
}

// Envoie la dernière position des curseurs, sans empiler les requêtes pendant qu'on glisse
async function envoyerServos() {
  if (envoiEnCours) { envoiEnAttente = true; return; }
  envoiEnCours = true;
  do {
    envoiEnAttente = false;
    try { await envoyer("/servos", { az: rotation($("t-az").value), inc: $("t-inc").value }); message("", ""); }
    catch (e) { message(e.message, "erreur"); break; }
  } while (envoiEnAttente);
  envoiEnCours = false;
}

["t-az", "t-inc"].forEach(id => $(id).oninput = () => { majValeursCurseurs(); envoyerServos(); });
document.querySelectorAll("#bloc-test button").forEach(b => b.onclick = () => {
  $("t-az").value = b.dataset.az;
  $("t-inc").value = b.dataset.inc;
  majValeursCurseurs();
  envoyerServos();
});

function tic() { const d = new Date(); $("horloge-tel").textContent = dateIso(d) + "  " + heureIso(d); }

function message(texte, type) {
  const m = $("message");
  m.textContent = texte;
  m.className = "message" + (type ? " " + type : "");
}

async function envoyer(url, donnees) {
  const r = await fetch(url, { method: "POST", body: new URLSearchParams(donnees || {}) });
  const texte = await r.text();
  if (!r.ok) throw new Error(texte || ("Erreur " + r.status));
  afficherEtat(JSON.parse(texte));
}

$("btn-lancer").onclick = async () => {
  if (mode() === "test") {
    const ua = parseFloat($("ualim").value);
    if (!(ua >= 3 && ua <= 7)) return message("Entrer la tension de l'alimentation (3 à 7 V).", "erreur");
    $("btn-lancer").disabled = true;
    try { await envoyer("/test_production", { ualim: $("ualim").value }); message("Test de production lancé.", "ok"); }
    catch (e) { message(e.message, "erreur"); majTest(); }
    return;
  }
  let date;
  const u = parseFloat($("ualim").value);
  if (mode() === "normal" && !(u >= 3 && u <= 7)) return message("Entrer la tension de l'alimentation (3 à 7 V).", "erreur");
  if (heureTelephone()) {
    const d = new Date();
    date = dateIso(d) + " " + heureIso(d);
    if (!utcModifie) $("utc").value = -d.getTimezoneOffset() / 60;
  } else {
    if (!$("date").value || !$("heure").value) return message("Choisir la date et l'heure.", "erreur");
    const h = $("heure").value.length === 5 ? $("heure").value + ":00" : $("heure").value;
    date = $("date").value + " " + h;
  }
  $("btn-lancer").disabled = true;
  try {
    await envoyer("/lancer", {
      mode: mode(), date: date, lat: $("lat").value, lon: $("lon").value,
      utc: $("utc").value, facteur: $("facteur").value, ualim: $("ualim").value
    });
    message(mode() === "simulation" ? "Simulation lancée." : "Suivi du soleil lancé.", "ok");
  } catch (e) { message(e.message, "erreur"); }
  majLancer();
};

$("btn-pos0").onclick = async () => {
  try { await envoyer("/position0"); message("Retour en position 0…", "ok"); }
  catch (e) { message(e.message, "erreur"); }
};

$("btn-arreter").onclick = async () => {
  if (dernierEtat && dernierEtat.test_prod) {
    try { await envoyer("/arreter"); message("Test de production arrêté.", "ok"); }
    catch (e) { message(e.message, "erreur"); }
    return;
  }
  if (!confirm("Arrêter le tracker ? Il se mettra en position 0 (tourné vers les cellules fixes).")) return;
  try { await envoyer("/arreter"); curseursInitialises = false; message("Tracker arrêté.", "ok"); }
  catch (e) { message(e.message, "erreur"); }
};

$("btn-reset").onclick = async () => {
  if (!confirm("Remettre le temps du test et l'énergie de tous les panneaux à zéro ?")) return;
  try { await envoyer("/test_reset"); message("Test remis à zéro.", "ok"); }
  catch (e) { message(e.message, "erreur"); }
};

$("btn-effacer").onclick = async () => {
  if (!confirm("Effacer TOUTES les mesures enregistrées (les deux fichiers) ?\nLes avoir téléchargées avant !")) return;
  try { await envoyer("/effacer"); message("Mesures effacées.", "ok"); }
  catch (e) { message(e.message, "erreur"); }
};

// Bouton ± : le clavier numérique des téléphones n'a souvent pas de signe moins
document.querySelectorAll("[data-signe]").forEach(b => b.onclick = () => {
  const champ = $(b.dataset.signe);
  const v = parseFloat(champ.value);
  champ.value = isNaN(v) ? "-" : String(-v);
  if (isNaN(v)) champ.type = "text";  // pour pouvoir taper la suite après le « - »
  champ.focus();
});
["lat", "lon"].forEach(id => $(id).addEventListener("blur", () => { $(id).type = "number"; }));

document.querySelectorAll("input[name=mode]").forEach(r => r.onchange = majAffichageMode);
$("heure-tel").onchange = majAffichageMode;
$("date").onchange = majDecalage;
$("heure").onchange = majDecalage;
$("facteur").oninput = majAffichageMode;
$("utc").oninput = () => { utcModifie = true; };

function fixe(v, n, unite) { return v === null || v === undefined ? "—" : v.toFixed(n) + (unite || ""); }

function afficherEtat(e) {
  dernierEtat = e;
  if (premierEtat) {
    premierEtat = false;
    $("lat").value = e.lat;
    $("lon").value = e.lon;
    $("facteur").value = e.facteur;
    $("ualim").value = e.ualim;
    if (e.actif && e.simulation) $("mode-sim").checked = true;
    if (e.test_prod) $("mode-test").checked = true;
    majAffichageMode();
  }
  const b = $("badge");
  if (e.test_prod) { b.textContent = "Test de production"; b.className = "badge sim"; }
  else if (!e.actif) { b.textContent = "En attente"; b.className = "badge"; }
  else if (e.simulation) { b.textContent = "Simulation ×" + e.facteur; b.className = "badge sim"; }
  else if (!e.journee) { b.textContent = "Attente du lever du soleil"; b.className = "badge actif"; }
  else { b.textContent = "Suivi du soleil"; b.className = "badge actif"; }

  $("txt-heure-tracker").textContent = e.simulation && e.actif ? "Heure simulée" : "Heure du tracker";
  $("v-heure").textContent = e.heure || "— (pas lancé)";
  $("v-saz").textContent = e.soleil_az === null ? "—" : e.soleil_az.toFixed(1) + "° " + cardinal(e.soleil_az);
  $("v-sel").textContent = e.soleil_el === null ? "—" : e.soleil_el.toFixed(1) + "°" + (e.soleil_el < 0 ? " (nuit)" : "");
  $("v-raz").textContent = rotation(e.servo_az).toFixed(0) + "° → " + rotation(e.consigne_az).toFixed(0) + "°";
  $("v-rinc").textContent = e.servo_inc.toFixed(0) + "° → " + e.consigne_inc.toFixed(0) + "°" + (e.retourne ? " ↺" : "");
  $("v-ptot").textContent = fixe(e.p_tot * 1000, 0, " mW");
  $("v-etot").textContent = fixe(e.e_tot * 1000, 2, " mWh");
  const ligne = (nom, p) => "<tr><td>" + nom + "</td><td>" + p.u.toFixed(3) + "</td><td>" + (p.p * 1000).toFixed(0) +
    "</td><td>" + (p.e * 1000).toFixed(2) + "</td></tr>";
  const fx = "×" + e.facteur_fixes;
  $("panneaux").innerHTML = e.panneaux.map((p, i) => ligne(i + 1, p)).join("")
    + e.fixes.map((p, i) => ligne("Fixe " + (i + 1) + " " + fx, p)).join("");
  $("v-ptot-fixes").textContent = fixe(e.p_tot_fixes * 1000, 0, " mW");
  $("v-etot-fixes").textContent = fixe(e.e_tot_fixes * 1000, 2, " mWh");
  // Consommation : seulement pendant le suivi du soleil
  $("txt-pconso").textContent = e.conso
    ? "Consommation (" + e.i_conso.toFixed(3) + " A sous " + e.ualim.toFixed(2) + " V)"
    : "Consommation (servos + ESP32)";
  $("v-pconso").textContent = e.conso ? fixe(e.p_conso * 1000, 0, " mW") : "—";
  $("v-econso").textContent = e.conso ? fixe(e.e_conso * 1000, 2, " mWh") : "—";
  $("v-enet").textContent = e.conso ? fixe((e.e_tot - e.e_conso) * 1000, 2, " mWh") : "—";
  $("aide-fixes").textContent = "Cellules fixes : P et E sont multipliées par " + e.facteur_fixes
    + " (" + e.fixes.length + " cellules = " + Math.round(e.fixes.length * e.facteur_fixes) + " panneaux fixes équivalents).";
  if (mode() === "test") majTest(); else majLancer();
  $("v-memoire").textContent = e.memoire_totale
    ? "Mémoire : " + Math.round(e.memoire_utilisee / 1024) + " / " + Math.round(e.memoire_totale / 1024) + " ko utilisés"
    : "Mémoire flash inaccessible.";
}

async function rafraichir() {
  try {
    const r = await fetch("/etat", { cache: "no-store" });
    afficherEtat(await r.json());
  } catch (e) {
    const b = $("badge");
    b.textContent = "Connexion perdue"; b.className = "badge perdu";
  }
}

$("date").value = dateIso(new Date());
$("heure").value = "06:00:00";
$("facteur").value = 600;
majAffichageMode();
tic(); setInterval(tic, 1000);
rafraichir(); setInterval(rafraichir, 2000);
</script>
</body>
</html>
)rawliteral";
