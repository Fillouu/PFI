// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/CommandesAutomatiques.h"
#include "commun/TopicsMqtt.h"
#include <iostream>

void appliquerCommandesAutomatiques(InterfacePanneau& panneau, ControlePanneau& controle,
    RegulationBassins& regulation, PublicationPanneau& publierEtat,
    const PanelReading& lecture, double dtRegulation, bool regulationAutorisee,
    bool& sortiesAutoActives, bool& pompeAppliquee,
    double& derniereCommandePidGB, double& derniereCommandePidPB)
{
    if (regulationAutorisee)
    {
        CommandesBassins cmd = regulation.calculer(
            controle.obtenirConsigneGB(),
            controle.obtenirConsignePB(),
            lecture.niveauGrosBassin,
            lecture.niveauPetitBassin,
            dtRegulation,
            true
        );

        bool succes = true;

        if (!cmd.pompe)
        {
            succes = panneau.commanderPompe(false);
        }

        if (succes)
        {
            succes = panneau.commanderValveGB(cmd.valveGB);
        }

        if (succes)
        {
            succes = panneau.commanderValvePB(cmd.valvePB);
        }

        if (succes && cmd.pompe)
        {
            succes = panneau.commanderPompe(true);
        }

        if (!succes)
        {
            controle.declencherArretUrgence();
            regulation.reinitialiser();

            std::cerr << "ARRET : erreur commande actionneur : "
                    << panneau.obtenirErreur()
                    << std::endl;

            if (!panneau.mettreEnSecuriteSimulateur())
            {
                std::cerr << "ERREUR CRITIQUE : "
                        << "mise en securite non confirmee"
                        << std::endl;
            }

            sortiesAutoActives = false;
            pompeAppliquee = false;
            publierEtat(TopicsMqtt::MODE, controle.obtenirMode());
        }
        else
        {
            sortiesAutoActives = true;
            pompeAppliquee = cmd.pompe;

            // Conserver les sorties PID pour la commande etat.
            // Aucun affichage periodique pendant la saisie.
            derniereCommandePidGB = cmd.valveGB;
            derniereCommandePidPB = cmd.valvePB;
        }
    }
    else
    {
        regulation.reinitialiser();
        derniereCommandePidGB = 0.0;
        derniereCommandePidPB = 0.0;

        if (sortiesAutoActives ||
            controle.estArretUrgenceActif())
        {
            if (!panneau.mettreEnSecuriteSimulateur())
            {
                std::cerr << "ERREUR CRITIQUE : "
                        << "arret des actionneurs non confirme"
                        << std::endl;

                controle.declencherArretUrgence();
            }

            sortiesAutoActives = false;
            pompeAppliquee = false;
        }
    }


}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA