// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/CommandesTemperature.h"

#include <cmath>

bool fermerCommandesTemperature(InterfacePanneau& panneau)
{
    bool succes = true;
    if (!panneau.commanderArriveeEC(false)) succes = false;
    if (!panneau.commanderArriveeEF(false)) succes = false;
    if (!panneau.commanderValveEC(0.0)) succes = false;
    if (!panneau.commanderValveEF(0.0)) succes = false;
    return succes;
}

bool appliquerCommandesTemperature(
    InterfacePanneau& panneau,
    const CommandesTemperature& commandes)
{
    if (!std::isfinite(commandes.valveEC) ||
        !std::isfinite(commandes.valveEF) ||
        commandes.valveEC < 0.0 || commandes.valveEC > 100.0 ||
        commandes.valveEF < 0.0 || commandes.valveEF > 100.0)
    {
        fermerCommandesTemperature(panneau);
        return false;
    }

    // Les arrivees et les ouvertures sont deux commandes distinctes.
    // Couper d'abord les arrivees demandees OFF.
    if ((!commandes.arriveeEC && !panneau.commanderArriveeEC(false)) ||
        (!commandes.arriveeEF && !panneau.commanderArriveeEF(false)))
    {
        fermerCommandesTemperature(panneau);
        return false;
    }

    // Fermer d'abord les valves a zero avant d'ouvrir les autres.
    // En AUTO, cela evite de commander EC et EF ouvertes en meme temps
    // lors d'un passage du chauffage au refroidissement ou inversement.
    if ((commandes.valveEC == 0.0 && !panneau.commanderValveEC(0.0)) ||
        (commandes.valveEF == 0.0 && !panneau.commanderValveEF(0.0)) ||
        (commandes.valveEC > 0.0 && !panneau.commanderValveEC(commandes.valveEC)) ||
        (commandes.valveEF > 0.0 && !panneau.commanderValveEF(commandes.valveEF)))
    {
        fermerCommandesTemperature(panneau);
        return false;
    }

    if ((commandes.arriveeEC && !panneau.commanderArriveeEC(true)) ||
        (commandes.arriveeEF && !panneau.commanderArriveeEF(true)))
    {
        fermerCommandesTemperature(panneau);
        return false;
    }
    return true;
}
// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
