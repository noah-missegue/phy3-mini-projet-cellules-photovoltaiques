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
.segments{display:grid;grid-template-columns:1fr 1fr;gap:4px;background:var(--bord);border-radius:10px;padding:4px;margin-bottom:16px}
.segments input{position:absolute;opacity:0;pointer-events:none}
.segments label{text-align:center;padding:10px 6px;border-radius:7px;font-weight:600;cursor:pointer;color:var(--doux)}
.segments input:checked+label{background:var(--carte);color:var(--texte);box-shadow:0 1px 3px rgba(0,0,0,.15)}
.grille{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.champ{display:flex;flex-direction:column;gap:4px;min-width:0}
.champ span{font-size:.85rem;color:var(--doux)}
input[type=number],input[type=date],input[type=time]{width:100%;min-width:0;font:inherit;color:var(--texte);
  background:var(--champ);border:1px solid var(--bord);border-radius:8px;padding:10px;appearance:none;-webkit-appearance:none}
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

  <div class="grille" style="margin-top:12px">
    <label class="champ"><span>Latitude (° N)</span><input type="number" id="lat" step="any" inputmode="decimal"></label>
    <label class="champ"><span>Longitude (° E)</span><input type="number" id="lon" step="any" inputmode="decimal"></label>
    <label class="champ"><span>Décalage UTC (h)</span><input type="number" id="utc" step="0.5" inputmode="decimal"></label>
    <label class="champ" id="bloc-facteur"><span>Accélération (×)</span><input type="number" id="facteur" min="1" max="10000" step="1" inputmode="numeric"></label>
  </div>
  <p class="aide" id="aide-mode"></p>

  <div class="boutons">
    <button class="principal" id="btn-lancer">Lancer</button>
    <button class="secondaire" id="btn-arreter">Arrêter</button>
  </div>
  <p class="message" id="message"></p>
</section>

<section class="carte">
  <h2>En direct</h2>
  <div class="mesures">
    <div class="mesure large"><span id="txt-heure-tracker">Heure du tracker</span><b id="v-heure">—</b></div>
    <div class="mesure"><span>Soleil : azimut</span><b id="v-saz">—</b></div>
    <div class="mesure"><span>Soleil : élévation</span><b id="v-sel">—</b></div>
    <div class="mesure"><span>Servo rotation</span><b id="v-raz">—</b></div>
    <div class="mesure"><span>Servo inclinaison</span><b id="v-rinc">—</b></div>
    <div class="mesure"><span>Puissance totale</span><b id="v-ptot">—</b></div>
    <div class="mesure"><span>Énergie totale</span><b id="v-etot">—</b></div>
  </div>
  <table>
    <thead><tr><th>Panneau</th><th>U (V)</th><th>P (mW)</th><th>E (mWh)</th></tr></thead>
    <tbody id="panneaux"></tbody>
  </table>
</section>

<section class="carte">
  <h2>Mesures enregistrées</h2>
  <p class="aide" id="v-memoire" style="margin:0">—</p>
  <div class="ligne-boutons">
    <a class="bouton secondaire" href="/mesures.csv" download="mesures.csv">Télécharger CSV</a>
    <button class="danger" id="btn-effacer">Effacer</button>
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

function mode() { return $("mode-sim").checked ? "simulation" : "normal"; }
function heureTelephone() { return mode() === "normal" && $("heure-tel").checked; }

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
  $("bloc-heure-tel").classList.toggle("cache", sim);
  $("horloge-tel").classList.toggle("cache", !heureTelephone());
  $("bloc-date").classList.toggle("cache", heureTelephone());
  $("bloc-facteur").classList.toggle("cache", !sim);
  $("txt-date").textContent = sim ? "Date simulée" : "Date";
  $("txt-heure").textContent = sim ? "Heure de départ" : "Heure";
  const f = Number($("facteur").value) || 600;
  $("aide-mode").textContent = sim
    ? "Le temps défile ×" + f + " (1 s réelle = " + dureeTexte(f) + "). Rien n'est enregistré, l'énergie n'a pas de sens."
    : "Le tracker suit le soleil en temps réel et enregistre une ligne par minute.";
  majDecalage();
}
function dureeTexte(s) {
  if (s < 60) return s + " s";
  if (s < 3600) return +(s / 60).toFixed(1) + " min";
  return +(s / 3600).toFixed(2) + " h";
}

function tic() { $("horloge-tel").textContent = dateIso(new Date()) + "  " + heureIso(new Date()); }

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
  let date;
  if (heureTelephone()) {
    const d = new Date();
    date = dateIso(d) + " " + heureIso(d);
    if (!utcModifie) $("utc").value = -d.getTimezoneOffset() / 60;
  } else {
    if (!$("date").value || !$("heure").value) return message("Choisir la date et l'heure.", "erreur");
    const h = $("heure").value.length === 5 ? $("heure").value + ":00" : $("heure").value;
    date = $("date").value + " " + h;
  }
  if (dernierEtat && dernierEtat.actif && !confirm("Le tracker tourne déjà. Relancer avec ces réglages ?")) return;
  $("btn-lancer").disabled = true;
  try {
    await envoyer("/lancer", {
      mode: mode(), date: date, lat: $("lat").value, lon: $("lon").value,
      utc: $("utc").value, facteur: $("facteur").value
    });
    message(mode() === "simulation" ? "Simulation lancée." : "Suivi du soleil lancé.", "ok");
  } catch (e) { message(e.message, "erreur"); }
  $("btn-lancer").disabled = false;
};

$("btn-arreter").onclick = async () => {
  if (!confirm("Arrêter le tracker ? Il se mettra en position nuit.")) return;
  try { await envoyer("/arreter"); message("Tracker arrêté.", "ok"); }
  catch (e) { message(e.message, "erreur"); }
};

$("btn-effacer").onclick = async () => {
  if (!confirm("Effacer TOUTES les mesures enregistrées ?\nLes avoir téléchargées avant !")) return;
  try { await envoyer("/effacer"); message("Mesures effacées.", "ok"); }
  catch (e) { message(e.message, "erreur"); }
};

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
    if (e.actif && e.simulation) $("mode-sim").checked = true;
    majAffichageMode();
  }
  const b = $("badge");
  if (!e.actif) { b.textContent = "En attente"; b.className = "badge"; }
  else if (e.simulation) { b.textContent = "Simulation ×" + e.facteur; b.className = "badge sim"; }
  else { b.textContent = "Suivi du soleil"; b.className = "badge actif"; }

  $("txt-heure-tracker").textContent = e.simulation && e.actif ? "Heure simulée" : "Heure du tracker";
  $("v-heure").textContent = e.heure || "— (pas lancé)";
  $("v-saz").textContent = e.soleil_az === null ? "—" : e.soleil_az.toFixed(1) + "° " + cardinal(e.soleil_az);
  $("v-sel").textContent = e.soleil_el === null ? "—" : e.soleil_el.toFixed(1) + "°" + (e.soleil_el < 0 ? " (nuit)" : "");
  $("v-raz").textContent = e.servo_az.toFixed(0) + "° → " + e.consigne_az.toFixed(0) + "°";
  $("v-rinc").textContent = e.servo_inc.toFixed(0) + "° → " + e.consigne_inc.toFixed(0) + "°" + (e.retourne ? " ↺" : "");
  $("v-ptot").textContent = fixe(e.p_tot * 1000, 0, " mW");
  $("v-etot").textContent = fixe(e.e_tot * 1000, 2, " mWh");
  $("panneaux").innerHTML = e.panneaux.map((p, i) =>
    "<tr><td>" + (i + 1) + "</td><td>" + p.u.toFixed(3) + "</td><td>" + (p.p * 1000).toFixed(0) +
    "</td><td>" + (p.e * 1000).toFixed(2) + "</td></tr>").join("");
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

const maintenant = new Date();
$("date").value = dateIso(maintenant);
$("heure").value = "06:00:00";
$("facteur").value = 600;
majAffichageMode();
tic(); setInterval(tic, 1000);
rafraichir(); setInterval(rafraichir, 2000);
</script>
</body>
</html>
)rawliteral";
