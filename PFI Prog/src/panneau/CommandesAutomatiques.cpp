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
    auto gererErreur = [&]()
    {
        controle.declencherArretUrgence();
        regulation.reinitialiser();
        std::cerr << "ARRET : erreur commande actionneur : "
                  << panneau.obtenirErreur() << std::endl;
        if (!panneau.mettreEnSecuriteSimulateur())
            std::cerr << "ERREUR CRITIQUE : mise en securite non confirmee\n";
        sortiesAutoActives = false;
        pompeAppliquee = false;
        derniereCommandePidGB = 0.0;
        derniereCommandePidPB = 0.0;
        publierEtat(TopicsMqtt::MODE, controle.obtenirMode());
    };

    if (regulationAutorisee)
    {
        const CommandesBassins cmd = regulation.calculer(
            controle.obtenirConsigneGB(), controle.obtenirConsignePB(),
            lecture.niveauGrosBassin, lecture.niveauPetitBassin,
            dtRegulation, true);
        bool succes = true;
        if (!cmd.pompe) succes = panneau.commanderPompe(false);
        if (succes) succes = panneau.commanderValveGB(cmd.valveGB);
        if (succes) succes = panneau.commanderValvePB(cmd.valvePB);
        if (succes && cmd.pompe) succes = panneau.commanderPompe(true);
        if (!succes)
        {
            gererErreur();
            return;
        }
        sortiesAutoActives = true;
        pompeAppliquee = cmd.pompe;
        derniereCommandePidGB = cmd.valveGB;
        derniereCommandePidPB = cmd.valvePB;
        return;
    }

    regulation.reinitialiser();
    derniereCommandePidGB = 0.0;
    derniereCommandePidPB = 0.0;

    // En cas de defaut global, tous les circuits sont fermes.
    if (controle.estArretUrgenceActif())
    {
        if (!panneau.mettreEnSecuriteSimulateur())
            std::cerr << "ERREUR CRITIQUE : arret des actionneurs non confirme\n";
        sortiesAutoActives = false;
        pompeAppliquee = false;
        return;
    }

    // Un arret normal de la pompe ne ferme que le circuit GB/PB.
    // Les arrivees EC/EF restent sous le controle du circuit thermique.
    if (sortiesAutoActives)
    {
        bool succes = panneau.commanderPompe(false);
        if (!panneau.commanderValveGB(0.0)) succes = false;
        if (!panneau.commanderValvePB(0.0)) succes = false;
        if (!succes)
        {
            gererErreur();
            return;
        }
        sortiesAutoActives = false;
        pompeAppliquee = false;
    }
}
// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
