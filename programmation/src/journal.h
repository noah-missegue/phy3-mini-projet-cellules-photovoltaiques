#pragma once
// Journal des mesures : affiche sur le port série ET enregistre dans la mémoire
// flash de l'ESP32 (fichier conservé même sans alimentation).
//
// Commandes à taper dans le moniteur série :
//   lire     -> affiche tout le fichier enregistré
//   info     -> place utilisée / disponible
//   effacer  -> supprime le fichier (après l'avoir récupéré !)

namespace journal {

void demarrer();

// Ligne de données ou commentaire (commençant par '#') : série + fichier
void ecrire(const char* ligne);

// En-tête des colonnes : écrit dans le fichier seulement s'il est encore vide
void ecrireEnTete(const char* ligne);

// À appeler dans loop() : lit et exécute les commandes reçues sur le port série
void traiterCommandes();

}  // namespace journal
