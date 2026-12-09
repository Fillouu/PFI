
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/ApplicationMelangeur.h"

#include <iostream>
#include <csignal>
#include <cmath>
#include <string>

namespace
{
    volatile std::sig_atomic_t actif = 1;

    void demanderArret(int)
    {
        actif = 0;
    }
}

int main(int argc, char* argv[])
{
    if (argc != 3 && argc != 4)
    {
        std::cerr
            << "Utilisation : "
            << argv[0]
            << " /dev/ttyUSB0 adresse_MQTT"
            << " [poids_max_grammes]\n";

        return 1;
    }

    ConfigurationDosage configuration;

    if (argc == 4)
    {
        try
        {
            std::size_t position = 0;

            configuration.poidsMaxGrammes =
                std::stod(argv[3], &position);

            if (position != std::string(argv[3]).size() ||
                !std::isfinite(configuration.poidsMaxGrammes) ||
                configuration.poidsMaxGrammes <= 0.0)
            {
                throw 1;
            }
        }
        catch (...)
        {
            std::cerr << "Poids maximal invalide.\n";
            return 1;
        }
    }

    std::signal(SIGINT, demanderArret);
    std::signal(SIGTERM, demanderArret);

    ApplicationMelangeur application(
        argv[1], argv[2], configuration
    );

    return application.executer(actif);
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
