#pragma once
// Journal des mesures : affiche sur le port série ET enregistre dans la mémoire
// flash de l'ESP32 (fichiers conservés même sans alimentation).
// Un seul fichier CSV, /mesures.csv : panneaux mobiles, cellules fixes (x2) et consommation.
//
// Les fichiers se téléchargent aussi depuis la page web (boutons "Télécharger").
// Commandes à taper dans le moniteur série :
//   lire     -> affiche le fichier enregistré
//   info     -> place utilisée / disponible
//   effacer  -> supprime le fichier (après l'avoir récupéré !)

#include <cstddef>

namespace journal {

void demarrer();

constexpr const char* FICHIER = "/mesures.csv";

// Ligne de données ou en-tête : série + fichier
void ecrire(const char* ligne);

// Pour la page web
bool memoire(size_t& utilise, size_t& total);  // false si la mémoire est inaccessible
void effacer();

// À appeler dans loop() : lit et exécute les commandes reçues sur le port série
void traiterCommandes();

}  // namespace journal
