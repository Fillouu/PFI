// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once
#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/CommunicationPanneau.h"

bool appliquerCommandesManuelles(InterfacePanneau& panneau, ControlePanneau& controle,
    PublicationPanneau& publierEtat, bool debordement, bool niveauInvalide,
    bool alarmeNiveauVerrouillee, bool pompeManuelleModifiee,
    bool& commandesManuellesActives, bool& pompeAppliquee, bool& pompeManuelle,
    double& valveManuelleGB, double& valveManuellePB);

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA