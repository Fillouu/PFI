// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/ControlePowerMeter.h"
#include "powermeter/CommunicationPowerMeter.h"
#include "commun/ClientMqtt.h"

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
    if (argc != 3)
    {
        std::cerr
            << "Utilisation : "
            << argv[0]
            << " /dev/ttyUSB0 adresse_MQTT\n";

        return 1;
    }

    std::signal(SIGINT, demanderArret);
    std::signal(SIGTERM, demanderArret);

    const char* cheminPort = argv[1];
    const char* adresseMqtt = argv[2];

    ControlePowerMeter controle;

    ClientMqtt mqtt("PFI_PowerMeter");

    CommunicationPowerMeter communication(mqtt);

    std::cout << "PFI - Power Meter ELKOR\n";

    // Ouverture du port serie.
    if (!controle.ouvrir(cheminPort))
    {
        std::cerr
            << "Erreur de connexion : "
            << controle.obtenirErreur()
            << std::endl;

        return 1;
    }

    // Connexion au serveur MQTT.
    if (!mqtt.connecter(adresseMqtt))
    {
        std::cerr
            << "Connexion MQTT impossible."
            << std::endl;
    }

    const auto periode =
        std::chrono::milliseconds(500);

    bool mqttPrecedemmentConnecte = false;

    while (programmeActif)
    {
        const auto debut =
            std::chrono::steady_clock::now();

        // Acquisition des huit mesures.
        controle.actualiser();

        // Affichage local.
        controle.afficher();

        const bool mqttConnecte =
            mqtt.estConnecte();

        // Detection du retour de la connexion MQTT.
        if (mqttConnecte && !mqttPrecedemmentConnecte)
        {
            communication.reinitialiser();
        }

        // Publication des mesures valides.
        if (mqttConnecte)
        {
            communication.publierMesures(
                controle.obtenirMesures()
            );
        }
        else
        {
            communication.reinitialiser();
        }

        mqttPrecedemmentConnecte = mqttConnecte;

        std::cout
            << "MQTT : "
            << (mqttConnecte ? "CONNECTE" : "DECONNECTE")
            << std::endl;

        if (programmeActif)
        {
            std::this_thread::sleep_until(
                debut + periode
            );
        }
    }

    // Fermeture propre des communications.
    mqtt.deconnecter();

    controle.fermer();

    std::cout
        << "\nArret du Power Meter termine."
        << std::endl;

    return 0;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA