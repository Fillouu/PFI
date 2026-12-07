// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/ControlePowerMeter.h"
#include "powermeter/CommunicationPowerMeter.h"
#include "powermeter/GestionAlarmePowerMeter.h"
#include "commun/TableauBordTerminal.h"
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

    void receptionMqtt(const std::string& topic,const std::string& message)
    {
        if (gestionAlarme != nullptr)
        {
            gestionAlarme->recevoirMessage(
                topic,
                message
            );
        }
    }


    void afficher(TableauBordTerminal& terminal,const ControlePowerMeter& controle,bool mqttConnecte,bool alarmeActive)
    {
        using T = TableauBordTerminal;

        const auto& mesures =
            controle.obtenirMesures();

        const bool valide = mesures.valide;

        auto valeur = [&](double nombre,
                        const std::string& unite)
        {
            return valide
                ? T::nombre(nombre, 2) + " " + unite
                : "INDISPONIBLE";
        };

        terminal.commencer("POWER METER ELKOR");

        terminal.bordure();

        terminal.ligne(
            "MESURES ELECTRIQUES",
            "ETAT ET COMMUNICATION",
            T::GRAS + T::CYAN,
            T::GRAS + T::CYAN
        );

        terminal.ligne(
            T::mesure(
                "Tension VAN :",
                valeur(mesures.van, "V")
            ),
            std::string("RS-485 : ") +
                (valide ? "OK" : "NON VALIDE"),
            valide ? T::BLANC : T::ROUGE,
            valide ? T::VERT : T::ROUGE
        );

        terminal.ligne(
            T::mesure(
                "Tension VBN :",
                valeur(mesures.vbn, "V")
            ),
            std::string("MQTT : ") +
                (mqttConnecte
                    ? "CONNECTE" : "DECONNECTE"),
            valide ? T::BLANC : T::ROUGE,
            mqttConnecte ? T::VERT : T::ROUGE
        );

        terminal.ligne(
            T::mesure(
                "Tension VAB :",
                valeur(mesures.vab, "V")
            ),
            "Protocole : Modbus RTU"
        );

        terminal.ligne(
            T::mesure(
                "Courant IA :",
                valeur(mesures.ia, "A")
            ),
            "Configuration : 9600 / 8N1"
        );

        terminal.ligne(
            T::mesure(
                "Courant IB :",
                valeur(mesures.ib, "A")
            ),
            "Adresse Modbus : 2"
        );

        terminal.bordure();

        terminal.ligne(
            "PUISSANCE ET ENERGIE",
            "ALARMES ET SECURITE",
            T::GRAS + T::CYAN,
            T::GRAS + T::CYAN
        );

        terminal.ligne(
            T::mesure(
                "Puissance active :",
                valeur(mesures.kw, "kW")
            ),
            "Alarme : ALR_CNX_POW"
        );

        terminal.ligne(
            T::mesure(
                "Facteur puissance :",
                valeur(mesures.fp * 100.0, "%")
            ),
            alarmeActive
                ? "ACTIVE - ACK ATTENDU"
                : "AUCUNE ALARME NON RECONNUE",
            T::BLANC,
            alarmeActive ? T::ROUGE : T::VERT
        );

        terminal.ligne(
            T::mesure(
                "Energie totale :",
                valeur(mesures.kwh, "kWh")
            ),
            std::string("Mesures : ") +
                (valide ? "VALIDES" : "INVALIDES"),
            T::BLANC,
            valide ? T::VERT : T::ROUGE
        );

        terminal.ligne(
            "Periode cible : 500 ms",
            "Reconnexion automatique",
            T::GRIS,
            T::GRIS
        );

        std::string message;

        if (!valide)
            message = controle.obtenirErreur();
        else if (!mqttConnecte)
            message = "Connexion MQTT indisponible.";
        else
            message = "Acquisition valide.";

        terminal.terminer(message);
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

    TableauBordTerminal terminal;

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
        afficher(
            terminal,
            controle,
            mqttConnecte,
            alarme.estActive()
        );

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

    terminal.restaurer();

    std::cout
        << "\nArret du Power Meter termine."
        << std::endl;

    return 0;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA