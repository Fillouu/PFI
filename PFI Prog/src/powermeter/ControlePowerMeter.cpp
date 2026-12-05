// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/ControlePowerMeter.h"

#include <iostream>
#include <iomanip>

bool ControlePowerMeter::ouvrir(const char* chemin)
{
    mesures.valide = false;

    return lecteur.ouvrir(chemin);
}

void ControlePowerMeter::fermer()
{
    lecteur.fermer();

    mesures.valide = false;
}

bool ControlePowerMeter::actualiser()
{
    return lecteur.lireMesures(mesures);
}

const MesuresPowerMeter&
ControlePowerMeter::obtenirMesures() const
{
    return mesures;
}

const char* ControlePowerMeter::obtenirErreur() const
{
    return lecteur.obtenirErreur();
}

void ControlePowerMeter::afficher() const
{
    // Effacement et repositionnement du terminal.
    std::cout << "\033[2J\033[H";

    std::cout
        << "============================================\n"
        << "          PFI - POWER METER ELKOR\n"
        << "============================================\n";

    if (!mesures.valide)
    {
        std::cout
            << "Communication : NON VALIDE\n"
            << "Erreur : " << obtenirErreur() << "\n"
            << "============================================\n";

        std::cout << std::flush;

        return;
    }

    std::cout
        << "Communication : OK\n"
        << "============================================\n"
        << std::fixed << std::setprecision(2);

    std::cout
        << "Tension VAN       : " << mesures.van << " V\n"
        << "Tension VBN       : " << mesures.vbn << " V\n"
        << "Tension VAB       : " << mesures.vab << " V\n"
        << "--------------------------------------------\n"
        << "Courant IA        : " << mesures.ia << " A\n"
        << "Courant IB        : " << mesures.ib << " A\n"
        << "--------------------------------------------\n"
        << "Puissance active  : " << mesures.kw << " kW\n"
        << "Facteur puissance : " << mesures.fp * 100.0f << " %\n"
        << "Energie totale    : " << mesures.kwh << " kWh\n"
        << "============================================\n"
        << "CTRL+C pour quitter\n";

    std::cout << std::flush;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA