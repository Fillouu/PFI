// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/HistoriquePid.h"
#include <iostream>
#include <iomanip>
#include <locale>
#include <sys/stat.h>
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <limits>
#include <exception>
#include <string>
#include <sstream>
#include <unistd.h>

HistoriquePid::HistoriquePid()
{
    mkdir("logs", 0755);

    historiquePid.open("logs/pid_niveaux.csv", std::ios::out | std::ios::trunc);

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

    // Trouver le numero maximal des essais thermiques existants.
    const std::string prefixe = "pid_temperature_essai_";
    unsigned long dernier = 0;
    if (DIR* dossier = opendir("logs"))
    {
        while (dirent* entree = readdir(dossier))
        {
            const std::string fichier = entree->d_name;
            if (fichier.compare(0, prefixe.size(), prefixe) != 0 ||
                fichier.size() <= prefixe.size() + 4 ||
                fichier.substr(fichier.size() - 4) != ".csv")
                continue;

            const std::string numero = fichier.substr(
                prefixe.size(), fichier.size() - prefixe.size() - 4);
            if (numero.find_first_not_of("0123456789") != std::string::npos)
                continue;

            try
            {
                const unsigned long valeur = std::stoul(numero);
                if (valeur > dernier)
                    dernier = valeur;
            }
            catch (const std::exception&)
            {
                // Ignorer les noms non representables.
            }
        }
        closedir(dossier);
    }

    // Reserver un nouveau nom sans ecraser un fichier existant.
    std::ostringstream nom;
    while (dernier < std::numeric_limits<unsigned long>::max())
    {
        ++dernier;
        nom.str("");
        nom.clear();
        nom << "logs/" << prefixe << std::setw(2)
            << std::setfill('0') << dernier << ".csv";

        const int fd = open(nom.str().c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
        if (fd >= 0)
        {
            close(fd);
            historiqueTemperature.open(nom.str(), std::ios::out | std::ios::app);
            break;
        }
        if (errno != EEXIST)
            break;
    }
    if (historiqueTemperature.is_open())
    {
        historiqueTemperature.imbue(std::locale::classic());
        historiqueTemperature << "temps_s,dt_reel_s,dt_pid_s,mode,pid_temp_autorise,"
            "consigne_temp_C,temperature_PB_C,erreur_temp_C,Kp_temp,Ki_temp,Kd_temp,"
            "sortie_PID_temp,commande_EC,commande_EF,"
            "valve_EC_mesuree,valve_EF_mesuree,courant_EC_mA,courant_EF_mA,"
            "arrivee_EC_acceptee,arrivee_EF_acceptee,consigne_GB,consigne_PB,"
            "niveau_GB,niveau_PB,pompe_appliquee,alarme_GB,alarme_PB,"
            "debordement_GB,debordement_PB,securite_verrouillee,arret_logiciel\n";
        historiqueTemperature.flush();
    }
    else
    {
        std::cerr << "Impossible de creer le CSV thermique : " << nom.str() << '\n';
        erreurTemperatureSignalee = true;
    }

}

void HistoriquePid::enregistrer(std::chrono::steady_clock::time_point maintenant, double dtReel,
        double dtRegulation, const ControlePanneau& controle,
        const PanelReading& lecture, const RegulationBassins& regulation,
        bool regulationAutorisee, double derniereCommandePidGB,
        double derniereCommandePidPB, double valveManuelleGB,
        double valveManuellePB, bool pompeAppliquee, bool pompeAutoriseeAuto,
        int seuilAlarmeGB, int seuilAlarmePB, bool alarmeGB, bool alarmePB,
        bool alarmeNiveauVerrouillee)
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

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

// DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
void HistoriquePid::enregistrerTemperature(std::chrono::steady_clock::time_point maintenant,
        double dtReel, double dtRegulation,
        const ControlePanneau& controle, const PanelReading& lecture,
        const RegulationTemperature& regulation,
        const CommandesTemperature& commandes,
        bool autorisation, bool pompeAppliquee,
        int arriveeEC, int arriveeEF, bool alarmeGB, bool alarmePB,
        bool securiteVerrouillee)
{
    if (!historiqueTemperature.good() || !historiqueTemperature.is_open())
        return;
    const double temps = std::chrono::duration<double>(maintenant - debutHistorique).count();
    const Pid& pid = regulation.obtenirPidTemperature();
    const int consigne = controle.obtenirConsigneTemperature();
    historiqueTemperature << std::fixed << std::setprecision(6)
        << temps << ',' << dtReel << ',' << dtRegulation << ','
        << controle.obtenirMode() << ',' << autorisation << ','
        << consigne << ',' << lecture.temperaturePetitBassin << ',';
    if (consigne >= 0)
        historiqueTemperature << consigne - lecture.temperaturePetitBassin;
    historiqueTemperature << ',' << pid.obtenirKp() << ',' << pid.obtenirKi() << ',' << pid.obtenirKd() << ','
        << regulation.obtenirSortiePid() << ',';
    // En manuel, les commandes automatiques ne sont pas applicables.
    if (controle.obtenirMode() == "auto")
        historiqueTemperature << commandes.valveEC << ',' << commandes.valveEF;
    else
        historiqueTemperature << ',';
    historiqueTemperature << ',' << lecture.ouvertureValve[0] << ',' << lecture.ouvertureValve[3] << ','
        << lecture.courant[0] << ',' << lecture.courant[3] << ','
        << arriveeEC << ',' << arriveeEF << ','
        << controle.obtenirConsigneGB() << ',' << controle.obtenirConsignePB() << ','
        << lecture.niveauGrosBassin << ',' << lecture.niveauPetitBassin << ','
        << pompeAppliquee << ',' << alarmeGB << ',' << alarmePB << ','
        << lecture.debordementGrosBassin << ',' << lecture.debordementPetitBassin << ','
        << securiteVerrouillee << ',' << controle.estArretUrgenceActif() << '\n';
    historiqueTemperature.flush();
    if (!historiqueTemperature.good() && !erreurTemperatureSignalee)
    {
        std::cerr << "Erreur ecriture CSV thermique.\n";
        erreurTemperatureSignalee = true;
    }
}
// FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
