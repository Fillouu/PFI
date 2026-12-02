
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <atomic>
#include <csignal>
#include <string>

extern std::atomic<int> demandeMode;

// Consignes
extern std::atomic<int> demandeConsigneGB;
extern std::atomic<int> demandeConsignePB;
extern std::atomic<int> demandeConsigneTemperature;

// Valves proportionnelles
extern std::atomic<int> demandeValveManuelleGB;
extern std::atomic<int> demandeValveManuellePB;
extern std::atomic<int> demandeValveManuelleEC;
extern std::atomic<int> demandeValveManuelleEF;

// Arrivees d'eau
extern std::atomic<int> demandeArriveeEC;
extern std::atomic<int> demandeArriveeEF;

// Pompe
extern std::atomic<int> demandePompeManuelle;

// Alarmes
extern std::atomic<int> demandeSeuilAlarmeGB;
extern std::atomic<int> demandeSeuilAlarmePB;

extern const char* topicsAlarmes[];
extern const char* topicsTemps[];

extern std::atomic<bool> ackAlarmes[4];
extern std::atomic<int> tempsAlarmes[4];

// Commandes generales
extern std::atomic<bool> afficherEtatDemande;
extern std::atomic<bool> demandeRearmement;

extern volatile std::sig_atomic_t demandeArretUrgence;
extern volatile std::sig_atomic_t finProgrammeDemandee;

// Fonctions utilitaires
bool convertirConsigne(const std::string& texte, int& valeur);

void annulerDemandesManuelles();

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
