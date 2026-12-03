
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "panneau/CommandesManuelles.h"
#include "panneau/DemandesPanneau.h"
#include "panneau/CommandesTemperature.h"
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
    double& valveManuellePB,
    CommandesThermiquesManuelles& thermique)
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

    // Gestion commune des erreurs.
    auto gererErreur = [&]()
    {
        controle.declencherArretUrgence();

        annulerDemandesManuelles();
        thermique.reinitialiser();

        commandesManuellesActives = false;
        pompeAppliquee = false;
        pompeManuelle = false;

        valveManuelleGB = 0.0;
        valveManuellePB = 0.0;

        if (!panneau.mettreEnSecuriteSimulateur())
        {
            std::cerr
                << "ERREUR CRITIQUE : "
                << "mise en securite non confirmee\n";
        }

        publierEtat(
            TopicsMqtt::MODE,
            controle.obtenirMode()
        );

        std::cerr
            << "ARRET : erreur commande manuelle\n";

        return false;
    };

    // Mode manuel interdit.
    if (!manuelAutorise)
    {
        thermique.reinitialiser();

        if (commandesManuellesActives)
        {
            annulerDemandesManuelles();

            if (!panneau.mettreEnSecuriteSimulateur())
                return gererErreur();

            commandesManuellesActives = false;
            pompeAppliquee = false;
            pompeManuelle = false;

            valveManuelleGB = 0.0;
            valveManuellePB = 0.0;
        }

        return true;
    }

    bool modification = pompeManuelleModifiee;

    // Memoriser les commandes GB et PB.
    if (nouvelleValveGB >= 0 &&
        nouvelleValveGB <= 100)
    {
        valveManuelleGB = nouvelleValveGB;
        modification = true;
    }

    if (nouvelleValvePB >= 0 &&
        nouvelleValvePB <= 100)
    {
        valveManuellePB = nouvelleValvePB;
        modification = true;
    }

    // Memoriser les commandes EC et EF.
    if (nouvelleValveEC >= 0 &&
        nouvelleValveEC <= 100)
    {
        thermique.valveEC = nouvelleValveEC;
        modification = true;
    }

    if (nouvelleValveEF >= 0 &&
        nouvelleValveEF <= 100)
    {
        thermique.valveEF = nouvelleValveEF;
        modification = true;
    }

    // Memoriser les demandes des arrivees.
    if (nouvelleArriveeEC == 0 ||
        nouvelleArriveeEC == 1)
    {
        thermique.arriveeEC =
            nouvelleArriveeEC == 1;

        if (nouvelleArriveeEC == 0)
        {
            thermique.valveEC = 0.0;
        }

        modification = true;
    }

    if (nouvelleArriveeEF == 0 ||
        nouvelleArriveeEF == 1)
    {
        thermique.arriveeEF =
            nouvelleArriveeEF == 1;

        if (nouvelleArriveeEF == 0)
        {
            thermique.valveEF = 0.0;
        }

        modification = true;
    }

    // Un arret explicite de la pompe efface
    // les anciennes demandes thermiques.
    if (pompeManuelleModifiee &&
        !pompeManuelle)
    {
        thermique.reinitialiser();
    }

    if (!modification &&
        !commandesManuellesActives)
    {
        return true;
    }

    // Conserver la condition existante
    // de circulation GB/PB.
    const bool demandePompe =
        pompeManuelle &&
        (valveManuelleGB > 0.0 ||
         valveManuellePB > 0.0);

    // Fermer le circuit thermique avant
    // d'arreter la pompe.
    if (!demandePompe)
    {
        if (!fermerCommandesTemperature(panneau))
            return gererErreur();

        if (!panneau.commanderPompe(false))
            return gererErreur();

        pompeAppliquee = false;
    }

    // Commandes des valves GB et PB.
    if (!panneau.commanderValveGB(valveManuelleGB))
        return gererErreur();

    if (!panneau.commanderValvePB(valveManuellePB))
        return gererErreur();

    // Demarrer la pompe si autorisee.
    if (demandePompe)
    {
        if (!panneau.commanderPompe(true))
            return gererErreur();

        pompeAppliquee = true;
    }


    // Interlock des commandes thermiques.
    if (pompeAppliquee && demandePompe)
    {
        const bool chauffage =
            thermique.valveEC > 0.0;

        const bool refroidissement =
            thermique.valveEF > 0.0;

        // Interdire chauffage et refroidissement
        // simultanes tant que non valides.
        if (chauffage && refroidissement)
        {
            if (!fermerCommandesTemperature(panneau))
                return gererErreur();

            thermique.reinitialiser();

            std::cerr
                << "Commandes thermiques refusees : "
                << "EC et EF simultanees\n";
        }
        else
        {
            CommandesTemperature commandes{};

            commandes.valveEC =
                chauffage ? thermique.valveEC : 0.0;

            commandes.valveEF =
                refroidissement ? thermique.valveEF : 0.0;

            commandes.arriveeEC = chauffage;
            commandes.arriveeEF = refroidissement;

            if (!appliquerCommandesTemperature(
                    panneau, commandes))
            {
                return gererErreur();
            }
        }
    }

    commandesManuellesActives = true;

    if (modification)
    {
        std::cout
            << "MANUEL GB : " << valveManuelleGB
            << " % | PB : " << valveManuellePB
            << " % | EC demandee : "
            << thermique.valveEC
            << " % | EF demandee : "
            << thermique.valveEF
            << " % | Pompe : "
            << (pompeAppliquee ? "ON" : "OFF")
            << std::endl;
    }

    return true;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
