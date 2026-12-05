// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/ControlePowerMeter.h"

#include <iostream>
#include <chrono>
#include <thread>
#include <csignal>

namespace
{
    volatile std::sig_atomic_t programmeActif = 1;

    void demanderArret(int)
    {
        programmeActif = 0;
    }
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr
            << "Utilisation : "
            << argv[0]
            << " /dev/ttyUSB0\n";

        return 1;
    }

    std::signal(SIGINT, demanderArret);
    std::signal(SIGTERM, demanderArret);

    const char* cheminPort = argv[1];

    ControlePowerMeter controle;

    std::cout << "PFI - Power Meter ELKOR\n";

    // Ouverture initiale du port serie.
    if (!controle.ouvrir(cheminPort))
    {
        std::cerr
            << "Erreur de connexion : "
            << controle.obtenirErreur()
            << std::endl;

        return 1;
    }

    const auto periode =
        std::chrono::milliseconds(500);

    // Boucle principale d'acquisition.
    while (programmeActif)
    {
        const auto debut =
            std::chrono::steady_clock::now();

        controle.actualiser();

        controle.afficher();

        if (programmeActif)
        {
            std::this_thread::sleep_until(
                debut + periode
            );
        }
    }

    // Fermeture propre de la communication.
    controle.fermer();

    std::cout
        << "\nArret du Power Meter termine."
        << std::endl;

    return 0;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA