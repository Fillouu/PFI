// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once
#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/RegulationBassins.h"
#include "panneau/GestionAlarmes.h"
#include "panneau/CommunicationPanneau.h"

void actualiserSecurites(const PanelReading& lecture, InterfacePanneau& panneau,
    ControlePanneau& controle, RegulationBassins& regulation,
    ClientMqtt& mqtt, PublicationPanneau& publierEtat, GestionAlarme (&alarmes)[4],
    int seuilAlarmeGB, int seuilAlarmePB, bool& debordement, bool& niveauInvalide,
    bool& alarmeNiveauVerrouillee, bool& alarmeGB, bool& alarmePB,
    double& derniereCommandePidGB, double& derniereCommandePidPB,
    double& valveManuelleGB, double& valveManuellePB, bool& commandesManuellesActives,
    bool& sortiesAutoActives, bool& pompeAppliquee, bool& pompeManuelle,
    bool& pompeAutoriseeAuto);

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA