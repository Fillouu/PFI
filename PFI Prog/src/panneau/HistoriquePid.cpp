
#include "panneau/HistoriquePid.h"

#include <iostream>
#include <iomanip>
#include <locale>
#include <sys/stat.h>

// DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA

// Creation du fichier CSV au demarrage.
HistoriquePid::HistoriquePid()
{
    mkdir("logs", 0755);

    historiquePid.open(
        "logs/pid_niveaux.csv",
        std::ios::out | std::ios::trunc
    );

    debutHistorique =
        std::chrono::steady_clock::now();

    if (historiquePid.is_open())
    {
        historiquePid.imbue(std::locale::classic());

        historiquePid
            << "temps_s,dt_reel_s,dt_pid_s,"
            << "mode,regulation_autorisee,"
            << "consigne_GB,consigne_PB,"
            << "niveau_GB,niveau_PB,"
            << "erreur_GB,erreur_PB,"
            << "sortie_PID_GB,sortie_PID_PB,"
            << "valve_GB_mesuree,valve_PB_mesuree,"
            << "valve_GB_manuelle,valve_PB_manuelle,"
            << "courant_GB_mA,courant_PB_mA,"
            << "Kp_GB,Ki_GB,Kd_GB,"
            << "Kp_PB,Ki_PB,Kd_PB,"
            << "pompe_appliquee,pompe_autorisee,"
            << "temperature_PB,"
            << "seuil_alarme_GB,seuil_alarme_PB,"
            << "alarme_GB,alarme_PB,"
            << "debordement_GB,debordement_PB,"
            << "securite_verrouillee,arret_logiciel\n";

        historiquePid.flush();
    }
    else
    {
        std::cerr << "Impossible de creer "
                  << "logs/pid_niveaux.csv\n";
    }
}

// Enregistrement des mesures a chaque iteration.
void HistoriquePid::enregistrer(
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
)
{
    if (historiquePid.is_open() && historiquePid.good())
    {
        const double temps =
            std::chrono::duration<double>(
                maintenant - debutHistorique).count();

        const double erreurGB =
            controle.obtenirConsigneGB()
            - lecture.niveauGrosBassin;

        const double erreurPB =
            controle.obtenirConsignePB()
            - lecture.niveauPetitBassin;

        const Pid& pidGB = regulation.obtenirPidGB();
        const Pid& pidPB = regulation.obtenirPidPB();

        historiquePid
            << std::fixed << std::setprecision(6)

            << temps << ','
            << dtReel << ','
            << dtRegulation << ','

            << controle.obtenirMode() << ','
            << regulationAutorisee << ','

            << controle.obtenirConsigneGB() << ','
            << controle.obtenirConsignePB() << ','

            << lecture.niveauGrosBassin << ','
            << lecture.niveauPetitBassin << ','

            << erreurGB << ','
            << erreurPB << ','

            << derniereCommandePidGB << ','
            << derniereCommandePidPB << ','

            << lecture.ouvertureValve[1] << ','
            << lecture.ouvertureValve[2] << ','

            << valveManuelleGB << ','
            << valveManuellePB << ','

            << lecture.courant[1] << ','
            << lecture.courant[2] << ','

            << pidGB.obtenirKp() << ','
            << pidGB.obtenirKi() << ','
            << pidGB.obtenirKd() << ','

            << pidPB.obtenirKp() << ','
            << pidPB.obtenirKi() << ','
            << pidPB.obtenirKd() << ','

            << pompeAppliquee << ','
            << pompeAutoriseeAuto << ','

            << lecture.temperaturePetitBassin << ','

            << seuilAlarmeGB << ','
            << seuilAlarmePB << ','

            << alarmeGB << ','
            << alarmePB << ','

            << lecture.debordementGrosBassin << ','
            << lecture.debordementPetitBassin << ','

            << alarmeNiveauVerrouillee << ','
            << controle.estArretUrgenceActif()

            << '\n';

        historiquePid.flush();
    }
}

// FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
