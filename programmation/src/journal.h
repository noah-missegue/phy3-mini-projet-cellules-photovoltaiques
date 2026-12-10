#pragma once
// Journal des mesures : affiche sur le port série ET enregistre dans la mémoire
// flash de l'ESP32 (fichiers conservés même sans alimentation).
// Deux fichiers CSV :
//   /mesures.csv        -> les 4 panneaux mobiles (GPIO 4 à 7)
//   /mesures_fixes.csv  -> les 2 cellules fixes, x2 (4 panneaux fixes équivalents)
//
// Les fichiers se téléchargent aussi depuis la page web (boutons "Télécharger").
// Commandes à taper dans le moniteur série :
//   lire     -> affiche les deux fichiers enregistrés
//   info     -> place utilisée / disponible
//   effacer  -> supprime les deux fichiers (après les avoir récupérés !)

#include <cstddef>

namespace journal {

void demarrer();

constexpr const char* FICHIER       = "/mesures.csv";        // panneaux mobiles
constexpr const char* FICHIER_FIXES = "/mesures_fixes.csv";  // cellules fixes

// Ligne de données ou commentaire (commençant par '#') : série + fichier
void ecrire(const char* fichier, const char* ligne);

// Même ligne dans les deux fichiers (repères # Démarrage, # Arrêt), affichée une fois
void ecrireTous(const char* ligne);

// En-tête des colonnes : écrit dans le fichier seulement s'il est encore vide
void ecrireEnTete(const char* fichier, const char* ligne);

// Pour la page web
bool memoire(size_t& utilise, size_t& total);  // false si la mémoire est inaccessible
void effacer();  // les deux fichiers

// À appeler dans loop() : lit et exécute les commandes reçues sur le port série
void traiterCommandes();

}  // namespace journal
