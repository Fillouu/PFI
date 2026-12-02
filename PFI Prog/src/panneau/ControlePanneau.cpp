
#include "panneau/ControlePanneau.h"

// DEBUT DU CODE GENERE AVEC L'AIDE D'UNE IA

ControlePanneau::ControlePanneau()
    : modeActuel(ModePanneau::MANUEL)
{
}

bool ControlePanneau::changerMode(
    const std::string& nouveauMode)
{
    if (nouveauMode == "manuel")
    {
        modeActuel = ModePanneau::MANUEL;
        return true;
    }

    if (nouveauMode == "auto")
    {
        if (arretUrgenceActif)
        {
            return false;
        }

        modeActuel = ModePanneau::AUTOMATIQUE;
        return true;
    }

    return false;
}

std::string ControlePanneau::obtenirMode() const
{
    if (modeActuel == ModePanneau::AUTOMATIQUE)
    {
        return "auto";
    }

    return "manuel";
}

bool ControlePanneau::definirConsigneGB(int consigne)
{
    if (consigne < 0 || consigne > 100)
    {
        return false;
    }

    consigneGB = consigne;
    return true;
}

bool ControlePanneau::definirConsignePB(int consigne)
{
    if (consigne < 0 || consigne > 100)
    {
        return false;
    }

    consignePB = consigne;
    return true;
}

int ControlePanneau::obtenirConsigneGB() const
{
    return consigneGB;
}

int ControlePanneau::obtenirConsignePB() const
{
    return consignePB;
}

// Validation de la consigne de temperature.
// Plage provisoire basee sur la calibration du capteur.
bool ControlePanneau::definirConsigneTemperature(
    int consigne)
{
    if (consigne < 5 || consigne > 50)
    {
        return false;
    }

    consigneTemperature = consigne;
    return true;
}

int ControlePanneau::obtenirConsigneTemperature() const
{
    return consigneTemperature;
}

void ControlePanneau::declencherArretUrgence()
{
    arretUrgenceActif = true;
    modeActuel = ModePanneau::MANUEL;
}

bool ControlePanneau::estArretUrgenceActif() const
{
    return arretUrgenceActif;
}

// FIN DU CODE GENERE AVEC L'AIDE D'UNE IA
