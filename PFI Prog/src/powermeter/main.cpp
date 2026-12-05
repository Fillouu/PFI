// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/ControlePowerMeter.h"
#include "powermeter/CommunicationPowerMeter.h"
#include "powermeter/GestionAlarmePowerMeter.h"
#include "commun/ClientMqtt.h"

#include <iostream>
#include <chrono>
#include <thread>
#include <csignal>

namespace
{
    volatile std::sig_atomic_t programmeActif = 1;

    constexpr const char* TOPIC_ALARME =
        "RAM/ALARMES/ETATS/ALR_CNX_POW";

    GestionAlarmePowerMeter* gestionAlarme = nullptr;

    void demanderArret(int)
    {
        programmeActif = 0;
    }

    void receptionMqtt(
        const std::string& topic,
        const std::string& message)
    {
        if (gestionAlarme != nullptr)
        {
            gestionAlarme->recevoirMessage(
                topic,
                message
            );
        }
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

    GestionAlarmePowerMeter alarme(mqtt);

    gestionAlarme = &alarme;

    mqtt.definirGestionnaire(receptionMqtt);

    std::cout << "PFI - Power Meter ELKOR\n";

    // Ouverture du port serie.
    if (!controle.ouvrir(cheminPort))
    {
        std::cerr
            << "Erreur de connexion : "
            << controle.obtenirErreur()
            << std::endl;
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
    bool abonnementAlarme = false;

    constexpr auto DELAI_RECONNEXION =
        std::chrono::seconds(2);

    auto prochaineReconnexionSerie =
        std::chrono::steady_clock::now();

    auto prochaineReconnexionMqtt =
        std::chrono::steady_clock::now();

    while (programmeActif)
    {
        const auto debut =
            std::chrono::steady_clock::now();

        // Reconnexion automatique du port serie.
        if (!controle.estOuvert() &&
            debut >= prochaineReconnexionSerie)
        {
            controle.ouvrir(cheminPort);

            prochaineReconnexionSerie =
                std::chrono::steady_clock::now() +
                DELAI_RECONNEXION;
        }

        // Acquisition des mesures.
        bool mesuresValides = false;

        if (controle.estOuvert())
        {
            mesuresValides = controle.actualiser();

            if (!mesuresValides)
            {
                prochaineReconnexionSerie =
                    std::chrono::steady_clock::now() +
                    DELAI_RECONNEXION;
            }
        }

        // Reconnexion au serveur MQTT.
        if (!mqtt.estConnecte() &&
            debut >= prochaineReconnexionMqtt)
        {
            mqtt.deconnecter();

            mqtt.connecter(adresseMqtt);

            prochaineReconnexionMqtt =
                std::chrono::steady_clock::now() +
                DELAI_RECONNEXION;
        }

        // Etat de la communication MQTT.
        const bool mqttConnecte =
            mqtt.estConnecte();

        if (mqttConnecte)
        {
            // Retour de la communication MQTT.
            if (!mqttPrecedemmentConnecte)
            {
                communication.reinitialiser();
                alarme.reinitialiserPublication();

                abonnementAlarme = false;
            }

            // Abonnement au topic de reconnaissance.
            if (!abonnementAlarme)
            {
                abonnementAlarme =
                    mqtt.abonner(TOPIC_ALARME);
            }

            // Publication des mesures.
            if (mesuresValides)
            {
                communication.publierMesures(
                    controle.obtenirMesures()
                );
            }
        }
        else
        {
            communication.reinitialiser();

            abonnementAlarme = false;
        }

        // Detection et traitement des alarmes.
        alarme.actualiser(mesuresValides);

        mqttPrecedemmentConnecte = mqttConnecte;

        // Affichage local.
        controle.afficher();

        std::cout
            << "MQTT : "
            << (mqttConnecte
                ? "CONNECTE"
                : "DECONNECTE")
            << '\n';

        std::cout
            << "Alarme communication : "
            << (alarme.estActive()
                ? "ACTIVE - ACK ATTENDU"
                : "AUCUNE ALARME NON RECONNUE")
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

    gestionAlarme = nullptr;

    controle.fermer();

    std::cout
        << "\nArret du Power Meter termine."
        << std::endl;

    return 0;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA