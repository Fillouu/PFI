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
    const int nouvelleValveGB = demandeValveManuelleGB.exchange(-1);
    const int nouvelleValvePB = demandeValveManuellePB.exchange(-1);
    const int nouvelleValveEC = demandeValveManuelleEC.exchange(-1);
    const int nouvelleValveEF = demandeValveManuelleEF.exchange(-1);

    // En AUTO, les arrivees appartiennent a ApplicationPanneau.
    // Ne pas consommer une nouvelle commande d'arrivee ici.
    const bool modeManuel = controle.obtenirMode() == "manuel";
    const int nouvelleArriveeEC = modeManuel ? demandeArriveeEC.exchange(-1) : -1;
    const int nouvelleArriveeEF = modeManuel ? demandeArriveeEF.exchange(-1) : -1;

    const bool manuelAutorise = modeManuel &&
        !controle.estArretUrgenceActif() && !debordement &&
        !niveauInvalide && !alarmeNiveauVerrouillee;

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
            std::cerr << "ERREUR CRITIQUE : mise en securite non confirmee\n";
        publierEtat(TopicsMqtt::MODE, controle.obtenirMode());
        std::cerr << "ARRET : erreur commande manuelle\n";
        return false;
    };

    if (!manuelAutorise)
    {
        thermique.reinitialiser();
        if (commandesManuellesActives)
        {
            annulerDemandesManuelles();
            if (!panneau.mettreEnSecuriteSimulateur()) return gererErreur();
            commandesManuellesActives = false;
            pompeAppliquee = false;
            pompeManuelle = false;
            valveManuelleGB = 0.0;
            valveManuellePB = 0.0;
        }
        return true;
    }

    bool modificationNiveaux = pompeManuelleModifiee;
    bool modificationThermique = false;

    if (nouvelleValveGB >= 0 && nouvelleValveGB <= 100)
    {
        valveManuelleGB = nouvelleValveGB;
        modificationNiveaux = true;
    }
    if (nouvelleValvePB >= 0 && nouvelleValvePB <= 100)
    {
        valveManuellePB = nouvelleValvePB;
        modificationNiveaux = true;
    }
    if (nouvelleValveEC >= 0 && nouvelleValveEC <= 100)
    {
        thermique.valveEC = nouvelleValveEC;
        modificationThermique = true;
    }
    if (nouvelleValveEF >= 0 && nouvelleValveEF <= 100)
    {
        thermique.valveEF = nouvelleValveEF;
        modificationThermique = true;
    }
    if (nouvelleArriveeEC == 0 || nouvelleArriveeEC == 1)
    {
        thermique.arriveeEC = nouvelleArriveeEC == 1;
        modificationThermique = true;
    }
    if (nouvelleArriveeEF == 0 || nouvelleArriveeEF == 1)
    {
        thermique.arriveeEF = nouvelleArriveeEF == 1;
        modificationThermique = true;
    }

    // Circuit de circulation GB/PB : conserver la protection existante.
    if (modificationNiveaux)
    {
        const bool demandePompe = pompeManuelle &&
            (valveManuelleGB > 0.0 || valveManuellePB > 0.0);
        if (!demandePompe && !panneau.commanderPompe(false))
            return gererErreur();
        if (!panneau.commanderValveGB(valveManuelleGB) ||
            !panneau.commanderValvePB(valveManuellePB))
            return gererErreur();
        if (demandePompe && !panneau.commanderPompe(true))
            return gererErreur();
        pompeAppliquee = demandePompe;
        commandesManuellesActives = true;
    }

    // Circuits thermiques independants de la pompe principale.
    // Une arrivee OFF coupe le passage d'eau sans modifier la consigne de valve.
    if (modificationThermique)
    {
        CommandesTemperature commandes{};
        commandes.valveEC = thermique.valveEC;
        commandes.valveEF = thermique.valveEF;
        commandes.arriveeEC = thermique.arriveeEC;
        commandes.arriveeEF = thermique.arriveeEF;
        if (!appliquerCommandesTemperature(panneau, commandes))
            return gererErreur();
        commandesManuellesActives = true;
    }

    if (modificationNiveaux || modificationThermique)
    {
        std::cout << "MANUEL GB : " << valveManuelleGB
                  << " % | PB : " << valveManuellePB
                  << " % | EC : " << thermique.valveEC
                  << " % | EF : " << thermique.valveEF
                  << " % | Pompe : " << (pompeAppliquee ? "ON" : "OFF")
                  << std::endl;
    }
    return true;
}
// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
