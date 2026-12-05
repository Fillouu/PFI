// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once
#include <chrono>
#include <fstream>
#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/RegulationBassins.h"
#include "panneau/RegulationTemperature.h"

class HistoriquePid
{
public:
    HistoriquePid();
    void enregistrer(std::chrono::steady_clock::time_point maintenant, double dtReel,
        double dtRegulation, const ControlePanneau& controle,
        const PanelReading& lecture, const RegulationBassins& regulation,
        bool regulationAutorisee, double derniereCommandePidGB,
        double derniereCommandePidPB, double valveManuelleGB,
        double valveManuellePB, bool pompeAppliquee, bool pompeAutoriseeAuto,
        int seuilAlarmeGB, int seuilAlarmePB, bool alarmeGB, bool alarmePB,
        bool alarmeNiveauVerrouillee);
    void enregistrerTemperature(std::chrono::steady_clock::time_point maintenant,
        double dtReel, double dtRegulation,
        const ControlePanneau& controle, const PanelReading& lecture,
        const RegulationTemperature& regulation,
        const CommandesTemperature& commandes,
        bool autorisation, bool pompeAppliquee,
        int arriveeEC, int arriveeEF, bool alarmeGB, bool alarmePB,
        bool securiteVerrouillee);
private:
    std::ofstream historiqueTemperature;
    bool erreurTemperatureSignalee = false;
    std::ofstream historiquePid;
    std::chrono::steady_clock::time_point debutHistorique;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
