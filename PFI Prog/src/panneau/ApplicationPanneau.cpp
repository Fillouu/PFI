// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <cmath>
#include <csignal>

#include "panneau/ApplicationPanneau.h"
#include "panneau/HistoriquePid.h"
#include "panneau/DemandesPanneau.h"
#include "panneau/CommunicationPanneau.h"
#include "panneau/ConsolePanneau.h"
#include "panneau/CommandesManuelles.h"
#include "panneau/CommandesAutomatiques.h"
#include "panneau/GestionSecurites.h"
#include "panneau/ControlePanneau.h"
#include "panneau/GestionAlarmes.h"
#include "panneau/InterfacePanneau.h"
#include "panneau/RegulationBassins.h"
#include "panneau/RegulationTemperature.h"
#include "panneau/CommandesTemperature.h"

#include "commun/ClientMqtt.h"
#include "commun/TopicsMqtt.h"


void signalArretUrgence(int)
{
    demandeArretUrgence = 1;
}


void demanderFinProgramme(int)
{
    finProgrammeDemandee = 1;
}

int ApplicationPanneau::executer(int argc, char* argv[])
{
    std::cout << "PFI - Panneau RAM" << std::endl;

    std::signal(SIGUSR1, signalArretUrgence);
    std::signal(SIGINT, demanderFinProgramme);
    std::signal(SIGTERM, demanderFinProgramme);

    if (argc < 3)
    {
        std::cerr << "Utilisation : "
                  << argv[0]
                  << " <port serie> <adresse broker MQTT> [--thermique-validee]"
                  << std::endl;
        return 1;
    }

    InterfacePanneau panneau;

    // Connexion au panneau
    if (!panneau.connecter(argv[1]))
    {
        std::cerr << "Erreur de connexion : "
                  << panneau.obtenirErreur()
                  << std::endl;
        return 1;
    }

    std::cout << "Connexion ouverte." << std::endl;

    // Fermer les actionneurs meme si le broker est ensuite inaccessible.
    if (!panneau.mettreEnSecuriteSimulateur())
    {
        std::cerr << "Etat initial non securise : "
                  << panneau.obtenirErreur() << std::endl;
        panneau.deconnecter();
        return 1;
    }

    ClientMqtt mqtt;

    mqtt.definirGestionnaire(traiterCommandeMqtt);

    if (!mqtt.connecter(argv[2]))
    {
        std::cerr << "Impossible de lancer MQTT."
                << std::endl;

        panneau.deconnecter();

        return 1;
    }


    // Attendre la confirmation de connexion du broker MQTT.
    const auto debutConnexion =
        std::chrono::steady_clock::now();

    constexpr auto DELAI_CONNEXION_MQTT =
        std::chrono::seconds(5);

    while (!mqtt.estConnecte() &&
        !finProgrammeDemandee &&
        demandeArretUrgence == 0 &&
        std::chrono::steady_clock::now() -
            debutConnexion < DELAI_CONNEXION_MQTT)
    {
        std::this_thread::sleep_for(
            std::chrono::milliseconds(50)
        );
    }

    if (!mqtt.estConnecte() ||
        finProgrammeDemandee ||
        demandeArretUrgence != 0)
    {
        std::cerr
            << "Connexion MQTT non confirmee ou demarrage annule."
            << std::endl;

        mqtt.deconnecter();
        panneau.deconnecter();

        return 1;
    }

    std::cout << "Connexion MQTT confirmee."
            << std::endl;



    if (!mqtt.abonner(TopicsMqtt::CMD_MODE))
    {
        std::cerr << "Erreur abonnement MQTT au mode."
                << std::endl;

        mqtt.deconnecter();
        panneau.deconnecter();
        return 1;
    }

    std::cout << "Abonnement MQTT au mode demande." << std::endl;

    // Abonnement aux consignes des deux bassins
    if (!mqtt.abonner(TopicsMqtt::CMD_NIV_GB) || !mqtt.abonner(TopicsMqtt::CMD_NIV_PB) || !mqtt.abonner(TopicsMqtt::CMD_TMP_PB))
    {
        std::cerr << "Erreur abonnement consignes MQTT"
                  << std::endl;

        mqtt.deconnecter();
        panneau.deconnecter();
        return 1;
    }

    std::cout << "Abonnements aux consignes demandes."<< std::endl;

    if (!mqtt.abonner(TopicsMqtt::CMD_VALVE_GB) || !mqtt.abonner(TopicsMqtt::CMD_VALVE_PB) || !mqtt.abonner(TopicsMqtt::CMD_VALVE_EC) || !mqtt.abonner(TopicsMqtt::CMD_VALVE_EF) 
        || !mqtt.abonner(TopicsMqtt::CMD_VALVE_EEC) || !mqtt.abonner(TopicsMqtt::CMD_VALVE_EEF) || !mqtt.abonner(TopicsMqtt::CMD_POMPE))
    {
        std::cerr << "Erreur abonnement commandes manuelles"
                  << std::endl;

        panneau.mettreEnSecuriteSimulateur();
        mqtt.deconnecter();
        panneau.deconnecter();
        return 1;
    }

    std::cout << "Abonnements manuels demandes."
              << std::endl;

    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    for (int i = 0; i < 4; ++i)
        if (!mqtt.abonner(topicsAlarmes[i]) || !mqtt.abonner(topicsTemps[i])) {
            std::cerr << "Abonnement alarmes impossible.\n";
            return 1;
        }
    GestionAlarme alarmes[4];
    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    if (!mqtt.abonner("RAM/ALARMES/CMD/NIVLHGB") ||
        !mqtt.abonner("RAM/ALARMES/CMD/NIVLHPB"))
        std::cerr << "Abonnement seuils d'alarme incomplet.\n";

    ControlePanneau controle;

    RegulationBassins regulation;

    RegulationTemperature regulationTemperature;

    // Autorisation thermique du panneau reel.
    // Validation physique requise avant la compilation de mise en service.
    // L'option de lancement reste disponible pour les essais autorises.
    #ifdef PFI_THERMIQUE_VALIDEE
        const bool regulationThermiqueValidee = true;
    #else
        const bool regulationThermiqueValidee =
            argc == 4 && std::string(argv[3]) == "--thermique-validee";
    #endif

    bool sortiesAutoActives = false;

    double valveManuelleGB = 0.0;
    double valveManuellePB = 0.0;

    CommandesThermiquesManuelles thermiqueManuelle;

    bool pompeManuelle = false;
    bool pompeAutoriseeAuto = false;
    bool arriveeECAutoriseeAuto = false;
    bool arriveeEFAutoriseeAuto = false;
    int seuilAlarmeGB = 100;
    int seuilAlarmePB = 100;
    bool commandesManuellesActives = false;

    // Le pilote Panel prend en charge le simulateur et le panneau reel.
    // La securite de depart a ete appliquee avant la connexion MQTT.
    bool pompeAppliquee = false;
    double derniereCommandePidGB = 0.0;
    double derniereCommandePidPB = 0.0;


    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    // Memoriser uniquement les publications acceptees par le client MQTT.
    PublicationPanneau publierEtat(mqtt);
    bool perteMqtt = false;
    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA

    // Publier le mode initial
    if (!publierEtat(TopicsMqtt::MODE,
            controle.obtenirMode()))
    {
        std::cerr << "Erreur publication mode initial"
                << std::endl;
    }


    afficherAideConsole();
    ConsoleInteractive console;
    bool alarmeNiveauVerrouillee = false;
    bool alarmeGB = false;
    bool alarmePB = false;

    // Vrai delta t (la lecture serie prend un temps variable).
    auto derniereIteration = std::chrono::steady_clock::now();

    bool premiereIteration = true;

    HistoriquePid historiquePid;

    while (!finProgrammeDemandee)
    {
        // Detection de la perte de communication MQTT.
        if (!mqtt.estConnecte())
        {
            perteMqtt = true;

            controle.declencherArretUrgence();

            annulerDemandesManuelles();
            demandeMode.store(-1);

            thermiqueManuelle.reinitialiser();

            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;

            pompeManuelle = false;
            pompeAutoriseeAuto = false;

            commandesManuellesActives = false;
            sortiesAutoActives = false;

            regulation.reinitialiser();
            regulationTemperature.reinitialiser();

            std::cerr
                << "\nDEFAUT : PERTE COMMUNICATION MQTT"
                << "\nMise en securite du panneau demandee."
                << std::endl;

            break;
        }

        console.lire(regulation, regulationTemperature);

        if (finProgrammeDemandee)
            break;

        if (demandeArretUrgence != 0 &&
            !controle.estArretUrgenceActif())
        {
            controle.declencherArretUrgence();
            demandeMode.store(-1);
            annulerDemandesManuelles();
            thermiqueManuelle.reinitialiser();
            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;

            pompeManuelle = false;
            pompeAutoriseeAuto = false;
            commandesManuellesActives = false;
            sortiesAutoActives = false;
            valveManuelleGB = 0.0;
            valveManuellePB = 0.0;
            pompeAppliquee = false;

            std::cerr << "\nARRET LOGICIEL DEMANDE"
                    << std::endl;

            if (panneau.mettreEnSecuriteSimulateur())
            {
                std::cout << "Commandes de mise en securite acceptees"
                        << std::endl;
            }
            else
            {
                std::cerr << "ERREUR : mise en securite non confirmee : "
                        << panneau.obtenirErreur()
                        << std::endl;
            }

            if (!publierEtat(TopicsMqtt::MODE,
                            controle.obtenirMode()))
            {
                std::cerr << "Erreur publication mode MQTT"
                        << std::endl;
            }
        }



        int commande = demandeMode.exchange(-1);


        if (commande != -1 && alarmeNiveauVerrouillee)
        {
            std::cerr << "Mode refuse : alarme active, utiliser rearme.\n";
            commande = -1;
        }

        if (commande != -1)
        {
            std::string nouveauMode =
                (commande == 1) ? "auto" : "manuel";

            if (controle.changerMode(nouveauMode))
            {
                regulation.reinitialiser();
                regulationTemperature.reinitialiser();

                // Exiger de nouvelles commandes apres le changement de mode.
                annulerDemandesManuelles();
                thermiqueManuelle.reinitialiser();
                arriveeECAutoriseeAuto = false;
                arriveeEFAutoriseeAuto = false;

                valveManuelleGB = 0.0;
                valveManuellePB = 0.0;
                pompeManuelle = false;
                pompeAutoriseeAuto = false;
                demandePompeManuelle.store(-1);
                commandesManuellesActives = false;

                if (!panneau.mettreEnSecuriteSimulateur())
                {
                    controle.declencherArretUrgence();

                    std::cerr
                        << "ERREUR : changement de mode non securise"
                        << std::endl;
                }
                else if (nouveauMode == "auto")
                {
                    // En AUTO, les deux arrivees sont autorisees par defaut.
                    // Elles ne s'ouvrent physiquement que si les conditions
                    // thermiques sont satisfaites. Une commande OFF reste
                    // prioritaire jusqu'a ON ou une nouvelle entree en AUTO.
                    arriveeECAutoriseeAuto = true;
                    arriveeEFAutoriseeAuto = true;
                }

                sortiesAutoActives = false;
                pompeAppliquee = false;

                std::cout << "\nMode actuel : "
                        << controle.obtenirMode()
                        << std::endl;

                if (!publierEtat(TopicsMqtt::MODE,
                        controle.obtenirMode()))
                {
                    std::cerr << "Erreur publication du mode"
                            << std::endl;
                }
            }
        }


        int nouvelleConsigneGB = demandeConsigneGB.exchange(-1);
        int nouvelleConsignePB = demandeConsignePB.exchange(-1);


        const int nouvelleConsigneTemperature =
            demandeConsigneTemperature.exchange(-1);

        if (nouvelleConsigneTemperature != -1)
        {
            if (alarmeNiveauVerrouillee ||
                controle.estArretUrgenceActif())
            {
                std::cerr
                    << "Consigne temperature refusee : defaut actif.\n";
            }
            else if (controle.definirConsigneTemperature(
                        nouvelleConsigneTemperature))
            {
                std::cout
                    << "Nouvelle consigne temperature PB : "
                    << controle.obtenirConsigneTemperature()
                    << " C"
                    << std::endl;
            }
            else
            {
                std::cerr
                    << "Consigne temperature invalide (5 a 50 C).\n";
            }
        }

        if (nouvelleConsigneGB != -1)
        {
            if (controle.definirConsigneGB(nouvelleConsigneGB))
            {
                std::cout << "\nNouvelle consigne GB : "
                        << controle.obtenirConsigneGB()
                        << " %" << std::endl;
            }
        }

        if (nouvelleConsignePB != -1)
        {
            if (controle.definirConsignePB(nouvelleConsignePB))
            {
                std::cout << "\nNouvelle consigne PB : "
                        << controle.obtenirConsignePB()
                        << " %" << std::endl;
            }
        }

        const int nouveauSeuilGB = demandeSeuilAlarmeGB.exchange(-1);
        const int nouveauSeuilPB = demandeSeuilAlarmePB.exchange(-1);
        if (nouveauSeuilGB >= 0) seuilAlarmeGB = nouveauSeuilGB;
        if (nouveauSeuilPB >= 0) seuilAlarmePB = nouveauSeuilPB;

        const int commandePompe = demandePompeManuelle.exchange(-1);
        bool pompeManuelleModifiee = false;
        if (commandePompe >= 0 && !alarmeNiveauVerrouillee &&
            !controle.estArretUrgenceActif())
        {
            if (controle.obtenirMode() == "auto")
                pompeAutoriseeAuto = commandePompe == 1;
            else
            {
                pompeManuelle = commandePompe == 1;
                pompeManuelleModifiee = true;
            }
        }

        PanelReading lecture{};

        
        
        if (!panneau.lireCapteurs(lecture))
        {
            const std::string erreurSerie =
                panneau.obtenirErreur();

            std::cerr << "\nALARME : PERTE COMMUNICATION SERIE"
                      << std::endl;

            std::cerr << "Detail : " << erreurSerie
                      << std::endl;

            controle.declencherArretUrgence();
            regulation.reinitialiser();
            regulationTemperature.reinitialiser();
            demandeMode.store(-1);

            annulerDemandesManuelles();
            thermiqueManuelle.reinitialiser();
            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;
            sortiesAutoActives = false;
            pompeAppliquee = false;

            const bool securiteOK =
                panneau.mettreEnSecuriteSimulateur();

            if (!securiteOK)
            {
                std::cerr
                    << "ERREUR CRITIQUE : mise en securite "
                    << "non confirmee"
                    << std::endl;
            }

            if (!mqtt.publier(
                    TopicsMqtt::ALARMES,
                    "PERTE_COMMUNICATION_SERIE", true))
            {
                std::cerr
                    << "Erreur publication alarme MQTT"
                    << std::endl;
            }

            mqtt.deconnecter();
            panneau.deconnecter();
            console.restaurer();
            std::cerr << "PERTE COMMUNICATION SERIE : " << erreurSerie << '\n';
            std::cerr << (securiteOK ? "Commandes de securite acceptees.\n" :
                "Mise en securite NON CONFIRMEE : verifier physiquement le panneau.\n");
            return 1;
        }


        bool debordement = false;
        bool niveauInvalide = false;
        const bool defautAvantVerification = alarmeNiveauVerrouillee;
        actualiserSecurites(lecture, panneau, controle, regulation, mqtt,
            publierEtat, alarmes, seuilAlarmeGB, seuilAlarmePB, debordement,
            niveauInvalide, alarmeNiveauVerrouillee, alarmeGB, alarmePB,
            derniereCommandePidGB, derniereCommandePidPB, valveManuelleGB,
            valveManuellePB, commandesManuellesActives, sortiesAutoActives,
            pompeAppliquee, pompeManuelle, pompeAutoriseeAuto);

        if (debordement || niveauInvalide || alarmeNiveauVerrouillee ||
            controle.estArretUrgenceActif())
        {
            thermiqueManuelle.reinitialiser();
            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;
        }

        // Ne pas appliquer de commande dans le cycle du rearmement.
        const bool vientDeRearmer =
            defautAvantVerification && !alarmeNiveauVerrouillee;
        if (vientDeRearmer)
        {
            annulerDemandesManuelles();
            thermiqueManuelle.reinitialiser();
            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;
            demandeMode.store(-1);
            pompeManuelleModifiee = false;
        }

        const bool modeAuto =
            controle.obtenirMode() == "auto";


        const auto maintenant =
            std::chrono::steady_clock::now();

        double dtRegulation =
            std::chrono::duration<double>(
                maintenant - derniereIteration
            ).count();

        const double dtReel = dtRegulation;

        derniereIteration = maintenant;

        const bool premierCycle = premiereIteration;

        premiereIteration = false;

        // Le premier cycle sert uniquement a initialiser
        // la reference temporelle des regulateurs.
        if (premierCycle &&
            std::isfinite(dtRegulation) &&
            dtRegulation >= 0.0 &&
            dtRegulation < 0.01)
        {
            regulation.reinitialiser();
            regulationTemperature.reinitialiser();

            dtRegulation = 1.0;
        }
        else if (!std::isfinite(dtRegulation) ||
                dtRegulation < 0.01 ||
                dtRegulation > 5.0)
        {
            std::cerr
                << "DEFAUT TEMPS CYCLE : dt = "
                << dtRegulation
                << " s"
                << std::endl;

            regulation.reinitialiser();
            regulationTemperature.reinitialiser();

            controle.declencherArretUrgence();

            dtRegulation = 1.0;
        }


        const bool regulationAutorisee =
            !premierCycle &&
            !vientDeRearmer &&
            modeAuto &&
            pompeAutoriseeAuto &&
            !controle.estArretUrgenceActif() &&
            !debordement &&
            !niveauInvalide &&
            !alarmeNiveauVerrouillee &&
            !finProgrammeDemandee && demandeArretUrgence == 0 &&
            mqtt.estConnecte();


        if (premierCycle)
        {
            annulerDemandesManuelles();
            thermiqueManuelle.reinitialiser();
            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;
            demandeMode.store(-1);
            pompeManuelle = false;
            pompeAutoriseeAuto = false;
            pompeManuelleModifiee = false;
        }

        appliquerCommandesAutomatiques(panneau, controle, regulation, publierEtat,
            lecture, dtRegulation, regulationAutorisee, sortiesAutoActives,
            pompeAppliquee, derniereCommandePidGB, derniereCommandePidPB);


        // Le circuit thermique est independant de la pompe GB/PB.
        // Les commandes d'arrivee sont traitees ici uniquement en mode AUTO.
        const bool autoThermiqueSansDefaut =
            controle.obtenirMode() == "auto" &&
            !premierCycle && !vientDeRearmer &&
            !controle.estArretUrgenceActif() &&
            !debordement && !niveauInvalide &&
            !alarmeNiveauVerrouillee &&
            !finProgrammeDemandee && demandeArretUrgence == 0 &&
            mqtt.estConnecte();

        if (controle.obtenirMode() == "auto")
        {
            const int commandeEC = demandeArriveeEC.exchange(-1);
            const int commandeEF = demandeArriveeEF.exchange(-1);
            if (autoThermiqueSansDefaut)
            {
                if (commandeEC == 0 || commandeEC == 1)
                    arriveeECAutoriseeAuto = commandeEC == 1;
                if (commandeEF == 0 || commandeEF == 1)
                    arriveeEFAutoriseeAuto = commandeEF == 1;
            }
            else
            {
                arriveeECAutoriseeAuto = false;
                arriveeEFAutoriseeAuto = false;
            }
        }
        else
        {
            arriveeECAutoriseeAuto = false;
            arriveeEFAutoriseeAuto = false;
        }

        const bool temperatureAutorisee =
            autoThermiqueSansDefaut &&
            controle.obtenirConsigneTemperature() >= 5 &&
            controle.obtenirConsigneTemperature() <= 50 &&
            std::isfinite(lecture.temperaturePetitBassin) &&
            lecture.temperaturePetitBassin >= 5.0 &&
            lecture.temperaturePetitBassin < 50.0 &&
            // Une consigne de niveau PB doit aussi etre definie.
            controle.obtenirConsignePB() > 0 &&
            std::isfinite(lecture.niveauPetitBassin) &&
            lecture.niveauPetitBassin > 0.0 &&
            std::isfinite(dtReel) && dtReel >= 0.01 && dtReel <= 5.0;

        const bool autorisationTemperature =
            regulationThermiqueValidee && temperatureAutorisee;

        CommandesTemperature commandesTemperature =
            regulationTemperature.calculer(
                controle.obtenirConsigneTemperature(),
                lecture.temperaturePetitBassin,
                dtRegulation,
                autorisationTemperature &&
                    (arriveeECAutoriseeAuto || arriveeEFAutoriseeAuto));

        // Les deux arrivees sont autorisees par defaut en AUTO.
        // L'operateur peut les couper; le PID ne determine que
        // l'ouverture des valves proportionnelles EC et EF.
        commandesTemperature.arriveeEC =
            autorisationTemperature && arriveeECAutoriseeAuto;
        commandesTemperature.arriveeEF =
            autorisationTemperature && arriveeEFAutoriseeAuto;

        if (!commandesTemperature.arriveeEC)
            commandesTemperature.valveEC = 0.0;
        if (!commandesTemperature.arriveeEF)
            commandesTemperature.valveEF = 0.0;

        // Ne pas accumuler l'integrale dans un sens bloque.
        if ((!commandesTemperature.arriveeEC &&
             regulationTemperature.obtenirSortiePid() > 0.0) ||
            (!commandesTemperature.arriveeEF &&
             regulationTemperature.obtenirSortiePid() < 0.0))
        {
            regulationTemperature.reinitialiser();
        }

        if (controle.obtenirMode() == "auto")
        {
            bool succesTemperature = true;

            if (autorisationTemperature)
            {
                // Le PID automatique ne doit jamais demander les deux debits.
                if (commandesTemperature.valveEC > 0.0 &&
                    commandesTemperature.valveEF > 0.0)
                {
                    fermerCommandesTemperature(panneau);
                    succesTemperature = false;
                }
                else
                {
                    succesTemperature =
                        appliquerCommandesTemperature(
                            panneau,
                            commandesTemperature
                        );
                }
            }
            else
            {
                regulationTemperature.reinitialiser();

                succesTemperature =
                    fermerCommandesTemperature(panneau);
            }


            if (!succesTemperature)
            {
                controle.declencherArretUrgence();

                regulation.reinitialiser();
                regulationTemperature.reinitialiser();

                annulerDemandesManuelles();
                thermiqueManuelle.reinitialiser();
                arriveeECAutoriseeAuto = false;
                arriveeEFAutoriseeAuto = false;

                demandeMode.store(-1);

                pompeAutoriseeAuto = false;
                pompeManuelle = false;
                pompeAppliquee = false;

                sortiesAutoActives = false;
                commandesManuellesActives = false;

                derniereCommandePidGB = 0.0;
                derniereCommandePidPB = 0.0;

                valveManuelleGB = 0.0;
                valveManuellePB = 0.0;

                if (!panneau.mettreEnSecuriteSimulateur())
                {
                    std::cerr
                        << "ERREUR CRITIQUE : "
                        << "mise en securite non confirmee.\n";
                }

                publierEtat(
                    TopicsMqtt::MODE,
                    controle.obtenirMode()
                );

                std::cerr
                    << "ARRET : erreur regulation temperature.\n";

                continue;
            }
        }

        
        if (!premierCycle && !vientDeRearmer &&
            !finProgrammeDemandee && demandeArretUrgence == 0 &&
            mqtt.estConnecte() && !appliquerCommandesManuelles(
                panneau,
                controle,
                publierEtat,
                debordement,
                niveauInvalide,
                alarmeNiveauVerrouillee,
                pompeManuelleModifiee,
                commandesManuellesActives,
                pompeAppliquee,
                pompeManuelle,
                valveManuelleGB,
                valveManuellePB,
                thermiqueManuelle))
        {
            continue;
        }

        publierMesures(publierEtat,lecture,controle,pompeAppliquee,
            panneau.obtenirCommandeArriveeEC(),panneau.obtenirCommandeArriveeEF()
        );


        // Synchronisation des seuils d'alarme.
        publierEtat(
            TopicsMqtt::SEUIL_ALARME_GB,
            std::to_string(seuilAlarmeGB)
        );

        publierEtat(
            TopicsMqtt::SEUIL_ALARME_PB,
            std::to_string(seuilAlarmePB)
        );

        // Synchronisation des temps de generation.
        publierEtat(
            TopicsMqtt::GENERATION_ALARME_GB,
            std::to_string(tempsAlarmes[0].load())
        );

        publierEtat(
            TopicsMqtt::GENERATION_ALARME_PB,
            std::to_string(tempsAlarmes[1].load())
        );

        // Synchronisation des temps de repetition.
        publierEtat(
            TopicsMqtt::REPETITION_ALARME_GB,
            std::to_string(tempsAlarmes[2].load())
        );

        publierEtat(
            TopicsMqtt::REPETITION_ALARME_PB,
            std::to_string(tempsAlarmes[3].load())
        );


        historiquePid.enregistrer(maintenant, dtReel, dtRegulation, controle,
            lecture, regulation, regulationAutorisee, derniereCommandePidGB,
            derniereCommandePidPB, valveManuelleGB, valveManuellePB,
            pompeAppliquee, pompeAutoriseeAuto, seuilAlarmeGB, seuilAlarmePB,
            alarmeGB, alarmePB, alarmeNiveauVerrouillee);

        // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
        historiquePid.enregistrerTemperature(maintenant, dtReel, dtRegulation,
            controle, lecture, regulationTemperature, commandesTemperature,
            autorisationTemperature && (arriveeECAutoriseeAuto || arriveeEFAutoriseeAuto) &&
                !controle.estArretUrgenceActif(), pompeAppliquee,
            panneau.obtenirCommandeArriveeEC(), panneau.obtenirCommandeArriveeEF(),
            alarmeGB, alarmePB, alarmeNiveauVerrouillee);
        // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA

        // Le tableau reste a sa place et se met a jour a chaque lecture.

        console.afficher(
            lecture,
            controle,
            derniereCommandePidGB,
            derniereCommandePidPB,
            pompeAppliquee,
            alarmeGB,
            alarmePB,
            alarmeNiveauVerrouillee,
            seuilAlarmeGB,
            seuilAlarmePB,
            panneau.obtenirCommandeArriveeEC(),
            panneau.obtenirCommandeArriveeEF(),
            regulationTemperature.obtenirSortiePid(),
            autorisationTemperature &&
                (arriveeECAutoriseeAuto || arriveeEFAutoriseeAuto) &&
                !controle.estArretUrgenceActif()
        );

        for (int i = 0; i < 50 && !finProgrammeDemandee; ++i)
        {
            console.lire(regulation, regulationTemperature);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

    
    
    std::cout << "\nARRET DU PROGRAMME DEMANDE"
              << std::endl;

    annulerDemandesManuelles();
    thermiqueManuelle.reinitialiser();
    arriveeECAutoriseeAuto = false;
    arriveeEFAutoriseeAuto = false;
    regulation.reinitialiser();
    regulationTemperature.reinitialiser();
    controle.declencherArretUrgence();

    const bool securiteOK =
        panneau.mettreEnSecuriteSimulateur();


    if (mqtt.estConnecte())
    {
        if (securiteOK)
        {
            publierEtat(TopicsMqtt::POMPE, "off");

            publierEtat(TopicsMqtt::VALVE_EEC, "off");
            publierEtat(TopicsMqtt::VALVE_EEF, "off");

            PanelReading lectureFinale{};

            if (panneau.lireCapteurs(lectureFinale))
            {
                publierMesures(
                    publierEtat,
                    lectureFinale,
                    controle,
                    false,
                    panneau.obtenirCommandeArriveeEC(),
                    panneau.obtenirCommandeArriveeEF()
                );
            }
            else
            {
                // Positions reelles non confirmees.
                publierEtat(TopicsMqtt::VALVE_GB, "");
                publierEtat(TopicsMqtt::VALVE_PB, "");
                publierEtat(TopicsMqtt::VALVE_EC, "");
                publierEtat(TopicsMqtt::VALVE_EF, "");
            }
        }
        else
        {
            // Fermeture non confirmee : ne pas afficher
            // un etat securitaire qui pourrait etre faux.
            publierEtat(TopicsMqtt::POMPE, "");

            publierEtat(TopicsMqtt::VALVE_EEC, "");
            publierEtat(TopicsMqtt::VALVE_EEF, "");

            publierEtat(TopicsMqtt::VALVE_GB, "");
            publierEtat(TopicsMqtt::VALVE_PB, "");
            publierEtat(TopicsMqtt::VALVE_EC, "");
            publierEtat(TopicsMqtt::VALVE_EF, "");
        }
    }


    if (securiteOK)
    {
        std::cout << "Commandes de mise en securite acceptees"
                  << std::endl;
    }
    else
    {
        std::cerr << "ERREUR CRITIQUE : "
                  << "mise en securite non confirmee : "
                  << panneau.obtenirErreur()
                  << std::endl;
    }

    const std::string erreurFermeture = securiteOK ? "" : panneau.obtenirErreur();
    mqtt.deconnecter();
    panneau.deconnecter();

    console.restaurer();
    if (perteMqtt)
        std::cerr << "Perte MQTT : arret securitaire, relancer le programme.\n";
    if (securiteOK)
        std::cout << "Commandes de mise en securite acceptees.\n";
    else
        std::cerr << "MISE EN SECURITE NON CONFIRMEE : " << erreurFermeture << " ; verifier physiquement le panneau.\n";
    std::cout << "Fermeture du programme Panneau RAM"
              << std::endl;

    return (securiteOK && !perteMqtt) ? 0 : 1;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
