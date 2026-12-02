#include "panneau/CommandesTemperature.h"

#include <cmath>

bool fermerCommandesTemperature(
    InterfacePanneau& panneau)
{
    bool succes = true;

    // Fermer les arrivees d'eau.
    if (!panneau.commanderArriveeEC(false))
        succes = false;

    if (!panneau.commanderArriveeEF(false))
        succes = false;

    // Fermer les valves proportionnelles.
    if (!panneau.commanderValveEC(0.0))
        succes = false;

    if (!panneau.commanderValveEF(0.0))
        succes = false;

    return succes;
}

bool appliquerCommandesTemperature(
    InterfacePanneau& panneau,
    const CommandesTemperature& commandes)
{
    // Verifier les valeurs des commandes.
    if (!std::isfinite(commandes.valveEC) ||
        !std::isfinite(commandes.valveEF) ||
        commandes.valveEC < 0.0 ||
        commandes.valveEC > 100.0 ||
        commandes.valveEF < 0.0 ||
        commandes.valveEF > 100.0)
    {
        fermerCommandesTemperature(panneau);
        return false;
    }

    const bool chauffage =
        commandes.valveEC > 0.0;

    const bool refroidissement =
        commandes.valveEF > 0.0;

    // Interdire les commandes contradictoires.
    if ((chauffage && refroidissement) ||
        commandes.arriveeEC != chauffage ||
        commandes.arriveeEF != refroidissement)
    {
        fermerCommandesTemperature(panneau);
        return false;
    }

    // Chauffage.
    if (chauffage)
    {
        // Couper le refroidissement en premier.
        if (!panneau.commanderArriveeEF(false) ||
            !panneau.commanderValveEF(0.0))
        {
            fermerCommandesTemperature(panneau);
            return false;
        }

        if (!panneau.commanderValveEC(
                commandes.valveEC) ||
            !panneau.commanderArriveeEC(true))
        {
            fermerCommandesTemperature(panneau);
            return false;
        }

        return true;
    }

    // Refroidissement.
    if (refroidissement)
    {
        // Couper le chauffage en premier.
        if (!panneau.commanderArriveeEC(false) ||
            !panneau.commanderValveEC(0.0))
        {
            fermerCommandesTemperature(panneau);
            return false;
        }

        if (!panneau.commanderValveEF(
                commandes.valveEF) ||
            !panneau.commanderArriveeEF(true))
        {
            fermerCommandesTemperature(panneau);
            return false;
        }

        return true;
    }

    // Aucune demande de chauffage ou refroidissement.
    return fermerCommandesTemperature(panneau);
}