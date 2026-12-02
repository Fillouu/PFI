
#pragma once

// DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA

#include <chrono>
#include <fstream>

#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/RegulationBassins.h"

class HistoriquePid
{
public:
    HistoriquePid();

    void enregistrer(
        std::chrono::steady_clock::time_point maintenant,
        double dtReel,
        double dtRegulation,
        const ControlePanneau& controle,
        const PanelReading& lecture,
        const RegulationBassins& regulation,
        bool regulationAutorisee,
        double derniereCommandePidGB,
        double derniereCommandePidPB,
        double valveManuelleGB,
        double valveManuellePB,
        bool pompeAppliquee,
        bool pompeAutoriseeAuto,
        int seuilAlarmeGB,
        int seuilAlarmePB,
        bool alarmeGB,
        bool alarmePB,
        bool alarmeNiveauVerrouillee
    );

private:
    std::ofstream historiquePid;

    std::chrono::steady_clock::time_point debutHistorique;
};

// FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA