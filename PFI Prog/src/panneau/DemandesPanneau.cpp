
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "panneau/DemandesPanneau.h"

// -1 : aucune commande
//  0 : manuel
//  1 : automatique
std::atomic<int> demandeMode{-1};

// Consignes
std::atomic<int> demandeConsigneGB{-1};
std::atomic<int> demandeConsignePB{-1};
std::atomic<int> demandeConsigneTemperature{-1};

// Valves proportionnelles
std::atomic<int> demandeValveManuelleGB{-1};
std::atomic<int> demandeValveManuellePB{-1};
std::atomic<int> demandeValveManuelleEC{-1};
std::atomic<int> demandeValveManuelleEF{-1};

// Arrivees d'eau
std::atomic<int> demandeArriveeEC{-1};
std::atomic<int> demandeArriveeEF{-1};

// Pompe
std::atomic<int> demandePompeManuelle{-1};

// Alarmes
std::atomic<int> demandeSeuilAlarmeGB{-1};
std::atomic<int> demandeSeuilAlarmePB{-1};

const char* topicsAlarmes[] =
{
    "RAM/ALARMES/ETATS/ALR_GB_OVF",
    "RAM/ALARMES/ETATS/ALR_PB_OVF",
    "RAM/ALARMES/ETATS/ALR_GB_NIV_MAX",
    "RAM/ALARMES/ETATS/ALR_PB_NIV_MAX"
};

const char* topicsTemps[] =
{
    "RAM/ALARMES/CMD/TGNIVGB",
    "RAM/ALARMES/CMD/TGNIVPB",
    "RAM/ALARMES/CMD/TRNIVGB",
    "RAM/ALARMES/CMD/TRNIVPB"
};

std::atomic<bool> ackAlarmes[4]{};

std::atomic<int> tempsAlarmes[4]
{
    {3}, {3}, {10}, {10}
};

// Commandes generales
std::atomic<bool> afficherEtatDemande{true};
std::atomic<bool> demandeRearmement{false};

volatile std::sig_atomic_t demandeArretUrgence = 0;
volatile std::sig_atomic_t finProgrammeDemandee = 0;

bool convertirConsigne(
    const std::string& texte,
    int& valeur)
{
    if (texte.empty() || texte.size() > 3)
    {
        return false;
    }

    int resultat = 0;

    for (char caractere : texte)
    {
        if (caractere < '0' || caractere > '9')
        {
            return false;
        }

        resultat = resultat * 10 + (caractere - '0');
    }

    if (resultat > 100)
    {
        return false;
    }

    valeur = resultat;
    return true;
}

void annulerDemandesManuelles()
{
    demandeValveManuelleGB.store(-1);
    demandeValveManuellePB.store(-1);

    demandeValveManuelleEC.store(-1);
    demandeValveManuelleEF.store(-1);

    demandeArriveeEC.store(-1);
    demandeArriveeEF.store(-1);

    demandePompeManuelle.store(-1);
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
