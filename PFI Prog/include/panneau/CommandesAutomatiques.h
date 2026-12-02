// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once
#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/RegulationBassins.h"
#include "panneau/CommunicationPanneau.h"

void appliquerCommandesAutomatiques(InterfacePanneau& panneau, ControlePanneau& controle,
    RegulationBassins& regulation, PublicationPanneau& publierEtat,
    const PanelReading& lecture, double dtRegulation, bool regulationAutorisee,
    bool& sortiesAutoActives, bool& pompeAppliquee,
    double& derniereCommandePidGB, double& derniereCommandePidPB);

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA