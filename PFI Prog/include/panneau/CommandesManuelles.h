
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/CommunicationPanneau.h"

struct CommandesThermiquesManuelles
{
    double valveEC = 0.0;
    double valveEF = 0.0;

    bool arriveeEC = false;
    bool arriveeEF = false;

    void reinitialiser()
    {
        valveEC = 0.0;
        valveEF = 0.0;

        arriveeEC = false;
        arriveeEF = false;
    }
};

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
    CommandesThermiquesManuelles& thermique
);

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
