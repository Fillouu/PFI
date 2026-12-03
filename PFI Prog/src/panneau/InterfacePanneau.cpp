// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/InterfacePanneau.h"
#include <cmath>
#include <limits>

InterfacePanneau::InterfacePanneau()
{
}

InterfacePanneau::~InterfacePanneau()
{
    deconnecter();
}

bool InterfacePanneau::connecter(const std::string& port)
{
    commandeArriveeEC = -1;
    commandeArriveeEF = -1;
    return panneau.open(port.c_str());
}


bool InterfacePanneau::lireCapteurs(PanelReading& lecture)
{
    if (!panneau.read(lecture))
    {
        return false;
    }

    // Calibration de la valve EC.
    lecture.ouvertureValve[0] =
        (lecture.courant[0] - 1.61) / 15.93 * 100.0;

    // Calibration de la valve EF.
    lecture.ouvertureValve[3] =
        (20.0 - lecture.courant[3]) / 15.90 * 100.0;

    return true;
}


bool InterfacePanneau::commanderValveGB(double ouverture)
{
    if (!std::isfinite(ouverture) ||
        ouverture < 0.0 || ouverture > 100.0)
    {
        return false;
    }

    return panneau.setValve(
        Valve::LargeTank, ouverture
    );
}

bool InterfacePanneau::commanderValvePB(double ouverture)
{
    if (!std::isfinite(ouverture) ||
        ouverture < 0.0 || ouverture > 100.0)
    {
        return false;
    }

    return panneau.setValve(
        Valve::SmallTank, ouverture
    );
}

bool InterfacePanneau::commanderPompe(bool marche)
{
    return panneau.setPump(marche);
}


bool InterfacePanneau::commanderValveEC(double ouverture)
{
    if (!std::isfinite(ouverture) ||
        ouverture < 0.0 || ouverture > 100.0)
    {
        return false;
    }

    return panneau.setValve(
        Valve::HotWater, ouverture
    );
}

bool InterfacePanneau::commanderValveEF(double ouverture)
{
    if (!std::isfinite(ouverture) ||
        ouverture < 0.0 || ouverture > 100.0)
    {
        return false;
    }

    return panneau.setValve(
        Valve::ColdWater, ouverture
    );
}

bool InterfacePanneau::commanderArriveeEC(bool ouverte)
{
    const bool succes = panneau.setHotWater(ouverte);
    commandeArriveeEC = succes ? (ouverte ? 1 : 0) : -1;
    return succes;
}

bool InterfacePanneau::commanderArriveeEF(bool ouverte)
{
    const bool succes = panneau.setColdWater(ouverte);
    commandeArriveeEF = succes ? (ouverte ? 1 : 0) : -1;
    return succes;
}


int InterfacePanneau::obtenirCommandeArriveeEC() const
{
    return commandeArriveeEC;
}

int InterfacePanneau::obtenirCommandeArriveeEF() const
{
    return commandeArriveeEF;
}

void InterfacePanneau::deconnecter()
{
    panneau.close();
    commandeArriveeEC = -1;
    commandeArriveeEF = -1;
}

std::string InterfacePanneau::obtenirErreur() const
{
    return panneau.lastError();
}


bool InterfacePanneau::mettreEnSecuriteSimulateur()
{
    bool succes = true;

    // Arreter la pompe en priorite
    if (!panneau.setPump(false))
        succes = false;

    // Couper les arrivees d'eau
    if (!commanderArriveeEC(false))
        succes = false;

    if (!commanderArriveeEF(false))
        succes = false;

    // Fermer les valves proportionnelles
    if (!panneau.setValve(Valve::HotWater, 0.0))
        succes = false;

    if (!panneau.setValve(Valve::ColdWater, 0.0))
        succes = false;

    if (!panneau.setValve(Valve::LargeTank, 0.0))
        succes = false;

    if (!panneau.setValve(Valve::SmallTank, 0.0))
        succes = false;

    return succes;
}
// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
