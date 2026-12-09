
#include "balance/ControleBalance.h"
#include "balance/CommunicationBalance.h"
#include "balance/GestionAlarmeBalance.h"
#include "commun/TableauBordTerminal.h"
#include "commun/ClientMqtt.h"

#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <csignal>

namespace
{
    volatile std::sig_atomic_t programmeActif = 1;

    GestionAlarmeBalance* gestionAlarme = nullptr;

    constexpr auto DELAI_RECONNEXION =
        std::chrono::seconds(2);

    constexpr auto PERIODE =
        std::chrono::milliseconds(100);

    constexpr auto AGE_ACQUISITION_MAX =
        std::chrono::milliseconds(500);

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

    
    void afficher(TableauBordTerminal& terminal,const ControleBalance& controle,bool mqttConnecte,bool alarmeActive)
    {
        using T = TableauBordTerminal;

        const MesuresBalance& mesures =
            controle.obtenirMesures();

        const bool serieOK =
            controle.communicationValide();

        const bool mesureOK = mesures.valide;

        const std::string poids =
            mesureOK
            ? T::nombre(mesures.poids, 3) +
            " " + mesures.unite
            : "INDISPONIBLE";

        const std::string tare =
            mesureOK
            ? T::nombre(mesures.tare, 3) +
            " " + mesures.unite
            : "INDISPONIBLE";

        terminal.commencer("BALANCE TOLEDO PANTHER");

        terminal.bordure();

        terminal.ligne(
            "MESURES DE LA BALANCE",
            "ETAT ET COMMUNICATION",
            T::GRAS + T::CYAN,
            T::GRAS + T::CYAN
        );

        terminal.ligne(
            T::mesure("Poids actuel :", poids),
            std::string("RS-232 : ") +
                (serieOK ? "OK" : "NON VALIDE"),
            mesureOK ? T::BLANC : T::ROUGE,
            serieOK ? T::VERT : T::ROUGE
        );

        terminal.ligne(
            T::mesure("Tare :", tare),
            std::string("MQTT : ") +
                (mqttConnecte
                    ? "CONNECTE" : "DECONNECTE"),
            mesureOK ? T::BLANC : T::ROUGE,
            mqttConnecte ? T::VERT : T::ROUGE
        );

        terminal.ligne(
            T::mesure(
                "Unite :",
                mesureOK
                    ? mesures.unite : "---"
            ),
            "Protocole : RS-232"
        );

        terminal.ligne(
            T::mesure(
                "Type de poids :",
                mesureOK
                    ? (mesures.net ? "NET" : "BRUT")
                    : "---"
            ),
            "Configuration : 9600 / 7E1"
        );

        terminal.bordure();

        terminal.ligne(
            "ETAT DE LA MESURE",
            "ALARMES ET SECURITE",
            T::GRAS + T::CYAN,
            T::GRAS + T::CYAN
        );

        terminal.ligne(
            std::string("Stabilite : ") +
                (!mesureOK
                    ? "INCONNUE"
                    : mesures.mouvement
                        ? "EN MOUVEMENT"
                        : "STABLE"),
            "Alarme : ALR_CNX_BAL",
            !mesureOK
                ? T::JAUNE
                : mesures.mouvement
                    ? T::JAUNE : T::VERT,
            T::BLANC
        );

        terminal.ligne(
            std::string("Surcapacite : ") +
                (!serieOK
                    ? "INCONNUE"
                    : mesures.surcapacite ? "OUI" : "NON"),
            alarmeActive
                ? "ACTIVE - ACK ATTENDU"
                : "AUCUNE ALARME NON RECONNUE",
            !serieOK
                ? T::JAUNE
                : mesures.surcapacite
                    ? T::ROUGE : T::VERT,
            alarmeActive ? T::ROUGE : T::VERT
        );

        terminal.ligne(
            std::string("Mesure : ") +
                (mesureOK ? "VALIDE" : "INVALIDE"),
            "Acquisition continue",
            mesureOK ? T::VERT : T::ROUGE,
            T::GRIS
        );

        terminal.ligne(
            "Periode cible : 100 ms",
            "Reconnexion automatique",
            T::GRIS,
            T::GRIS
        );

        std::string message;

        if (!serieOK)
            message = controle.obtenirErreur();
        else if (mesures.surcapacite)
            message = "Attention : surcapacite.";
        else if (!mqttConnecte)
            message = "Connexion MQTT indisponible.";
        else if (!mesureOK)
            message = "Mesure invalide.";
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

    const std::string cheminPort = argv[1];
    const std::string adresseMqtt = argv[2];

    TableauBordTerminal terminal;

    ControleBalance controle;

    ClientMqtt mqtt("PFI_Balance");

    CommunicationBalance communication(mqtt);

    GestionAlarmeBalance alarme(mqtt);

    gestionAlarme = &alarme;

    mqtt.definirGestionnaire(receptionMqtt);

    std::cout
        << "PFI - Balance Toledo Panther"
        << std::endl;

    controle.connecter(cheminPort);

    mqtt.connecter(adresseMqtt);

    bool mqttPrecedemmentConnecte = false;
    bool abonnementAlarme = false;

    auto prochaineReconnexionSerie =
        std::chrono::steady_clock::now() +
        DELAI_RECONNEXION;

    auto prochaineReconnexionMqtt =
        std::chrono::steady_clock::now() +
        DELAI_RECONNEXION;

    while (programmeActif)
    {
        const auto debut =
            std::chrono::steady_clock::now();

        // Reconnexion automatique du port serie.
        if (!controle.estConnecte() &&
            debut >= prochaineReconnexionSerie)
        {
            controle.connecter(cheminPort);

            prochaineReconnexionSerie =
                std::chrono::steady_clock::now() +
                DELAI_RECONNEXION;
        }

        // Acquisition des mesures.
        bool communicationSerieValide = false;

        if (controle.estConnecte())
        {
            communicationSerieValide =
                controle.actualiser();

            if (!communicationSerieValide)
            {
                prochaineReconnexionSerie =
                    std::chrono::steady_clock::now() +
                    DELAI_RECONNEXION;

                communication.reinitialiser();
            }
        }


        const auto instantAcquisition =
            std::chrono::steady_clock::now();


        // Reconnexion automatique MQTT.
        if (!mqtt.estConnecte() &&
            std::chrono::steady_clock::now() >=
                prochaineReconnexionMqtt)
        {
            mqtt.deconnecter();

            communication.reinitialiser();

            mqttPrecedemmentConnecte = false;
            abonnementAlarme = false;

            mqtt.connecter(adresseMqtt);

            prochaineReconnexionMqtt =
                std::chrono::steady_clock::now() +
                DELAI_RECONNEXION;
        }

        const bool mqttConnecte =
            mqtt.estConnecte();

        if (mqttConnecte)
        {
            // Republier les valeurs apres reconnexion.
            if (!mqttPrecedemmentConnecte)
            {
                communication.reinitialiser();

                alarme.reinitialiserPublication();

                abonnementAlarme = false;
            }

            // Abonnement aux messages ACK.
            if (!abonnementAlarme)
            {
                abonnementAlarme =
                    mqtt.abonner(
                        GestionAlarmeBalance::TOPIC
                    );
            }


            // Publication officielle sur changement.
            if (communicationSerieValide)
            {
                communication.publierMesures(
                    controle.obtenirMesures()
                );
            }

            // Verifier que l'acquisition n'est pas
            // devenue trop ancienne entre-temps.
            const bool acquisitionRecente = communicationSerieValide &&

                std::chrono::steady_clock::now() - instantAcquisition <= AGE_ACQUISITION_MAX;

            // Publication periodique pour le melangeur.
            // Publier egalement lorsque la mesure
            // ou la communication serie est invalide.
            communication.publierMesurePeriodique(
                controle.obtenirMesures(),
                acquisitionRecente
            );
        }
        else
        {
            communication.reinitialiser();

            abonnementAlarme = false;
        }

        // Surveillance de la communication RS-232.
        alarme.actualiser(
            communicationSerieValide
        );

        mqttPrecedemmentConnecte = mqttConnecte;

        // Affichage local des mesures.
        afficher(
            terminal,
            controle,
            mqttConnecte,
            alarme.alarmeActive()
        );

        if (programmeActif)
        {
            std::this_thread::sleep_until(
                debut + PERIODE
            );
        }
    }

    // Fermeture propre du programme.
    mqtt.deconnecter();

    gestionAlarme = nullptr;

    controle.deconnecter();

    terminal.restaurer();

    std::cout
        << "\nArret de la balance termine."
        << std::endl;

    return 0;
}
