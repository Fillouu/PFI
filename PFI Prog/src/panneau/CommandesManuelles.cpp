
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "panneau/CommandesManuelles.h"
#include "panneau/DemandesPanneau.h"
#include "commun/TopicsMqtt.h"

#include <iostream>

bool appliquerCommandesManuelles(
    InterfacePanneau& panneau,
    ControlePanneau& controle,
    PublicationPanneau& publierEtat,
    bool debordement,
    bool niveauInvalide,
    bool alarmeNiveauVerrouillee,
    bool pompeManuelleModifiee,
    bool& commandesManuellesActives,
    bool& pompeAppliquee,
    bool& pompeManuelle,
    double& valveManuelleGB,
    double& valveManuellePB)
{
    const int nouvelleValveGB =
        demandeValveManuelleGB.exchange(-1);

    const int nouvelleValvePB =
        demandeValveManuellePB.exchange(-1);

    const int nouvelleValveEC =
        demandeValveManuelleEC.exchange(-1);

    const int nouvelleValveEF =
        demandeValveManuelleEF.exchange(-1);

    const int nouvelleArriveeEC =
        demandeArriveeEC.exchange(-1);

    const int nouvelleArriveeEF =
        demandeArriveeEF.exchange(-1);

    const bool manuelAutorise =
        controle.obtenirMode() == "manuel" &&
        !controle.estArretUrgenceActif() &&
        !debordement &&
        !niveauInvalide &&
        !alarmeNiveauVerrouillee;

    if (manuelAutorise)
    {
        bool modification = pompeManuelleModifiee;
        bool succesTemperature = true;

        const bool modificationTemperature =
            nouvelleValveEC >= 0 ||
            nouvelleValveEF >= 0 ||
            nouvelleArriveeEC >= 0 ||
            nouvelleArriveeEF >= 0;

        // Commandes des valves proportionnelles.
        if (nouvelleValveEC >= 0)
        {
            succesTemperature =
                panneau.commanderValveEC(nouvelleValveEC);
        }

        if (succesTemperature && nouvelleValveEF >= 0)
        {
            succesTemperature =
                panneau.commanderValveEF(nouvelleValveEF);
        }

        // Commandes des arrivees d'eau ON/OFF.
        if (succesTemperature && nouvelleArriveeEC >= 0)
        {
            succesTemperature =
                panneau.commanderArriveeEC(
                    nouvelleArriveeEC == 1);
        }

        if (succesTemperature && nouvelleArriveeEF >= 0)
        {
            succesTemperature =
                panneau.commanderArriveeEF(
                    nouvelleArriveeEF == 1);
        }

        if (!succesTemperature)
        {
            controle.declencherArretUrgence();
            annulerDemandesManuelles();

            if (!panneau.mettreEnSecuriteSimulateur())
            {
                std::cerr
                    << "ERREUR CRITIQUE : "
                    << "mise en securite non confirmee\n";
            }

            commandesManuellesActives = false;
            pompeAppliquee = false;
            pompeManuelle = false;

            valveManuelleGB = 0.0;
            valveManuellePB = 0.0;

            publierEtat(
                TopicsMqtt::MODE,
                controle.obtenirMode()
            );

            std::cerr
                << "ARRET : erreur commande "
                << "eau chaude/froide\n";

            return false;
        }

        // Signaler que des actionneurs manuels
        // ont ete commandes.
        if (modificationTemperature)
        {
            commandesManuellesActives = true;
        }

        // Commandes des valves de niveau.
        if (nouvelleValveGB >= 0)
        {
            valveManuelleGB = nouvelleValveGB;
            modification = true;
        }

        if (nouvelleValvePB >= 0)
        {
            valveManuellePB = nouvelleValvePB;
            modification = true;
        }

        if (modification || commandesManuellesActives)
        {
            const bool demandePompe =
                pompeManuelle &&
                (valveManuelleGB > 0.0 ||
                 valveManuellePB > 0.0);

            bool succes = true;

            if (!demandePompe)
            {
                succes = panneau.commanderPompe(false);
            }

            if (succes)
            {
                succes = panneau.commanderValveGB(
                    valveManuelleGB);
            }

            if (succes)
            {
                succes = panneau.commanderValvePB(
                    valveManuellePB);
            }

            if (succes && demandePompe)
            {
                succes = panneau.commanderPompe(true);
            }

            if (!succes)
            {
                controle.declencherArretUrgence();
                annulerDemandesManuelles();

                std::cerr
                    << "ARRET : erreur commande manuelle"
                    << std::endl;

                if (!panneau.mettreEnSecuriteSimulateur())
                {
                    std::cerr
                        << "ERREUR CRITIQUE : "
                        << "mise en securite non confirmee"
                        << std::endl;
                }

                commandesManuellesActives = false;
                pompeAppliquee = false;
                pompeManuelle = false;

                valveManuelleGB = 0.0;
                valveManuellePB = 0.0;

                publierEtat(
                    TopicsMqtt::MODE,
                    controle.obtenirMode()
                );
            }
            else
            {
                commandesManuellesActives = true;
                pompeAppliquee = demandePompe;

                if (modification)
                {
                    std::cout
                        << "MANUEL GB : " << valveManuelleGB
                        << " % | PB : " << valveManuellePB
                        << " % | Pompe : "
                        << (demandePompe ? "ON" : "OFF")
                        << std::endl;
                }
            }
        }
    }
    else if (commandesManuellesActives)
    {
        annulerDemandesManuelles();

        if (!panneau.mettreEnSecuriteSimulateur())
        {
            std::cerr
                << "ERREUR CRITIQUE : "
                << "arret manuel non confirme"
                << std::endl;

            controle.declencherArretUrgence();
        }

        commandesManuellesActives = false;
        pompeAppliquee = false;
        pompeManuelle = false;

        valveManuelleGB = 0.0;
        valveManuellePB = 0.0;
    }

    return true;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
