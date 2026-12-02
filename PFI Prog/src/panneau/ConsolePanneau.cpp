// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/ConsolePanneau.h"
#include "panneau/DemandesPanneau.h"
#include <iostream>
#include <algorithm>
#include <thread>
#include <poll.h>
#include <cctype>
#include <sstream>
#include <unistd.h>
#include <termios.h>
#include <iomanip>
#include <array>
#include <sys/ioctl.h>
#include <mutex>
#include <streambuf>
#include <deque>

// La console partage le meme terminal que la regulation PID.
// Les commandes clavier sont traitees par la boucle principale.
void afficherAideConsole()
{
    std::cout << "\nCommandes (ligne puis Entree) :\n"
              << "  manuel | auto  (ou mode manuel | mode auto)\n"
              << "  valve gb 50 | valve pb 0         (manuel, 0-100 %)\n"
              << "  pompe on | pompe off             (manuel et auto)\n"
              << "  valve ec 50 | valve ef 50        (manuel, 0-100 %)\n"
              << "  arrivee ec on | arrivee ec off  (manuel)\n"
              << "  arrivee ef on | arrivee ef off  (manuel)\n"
              << "  alarme gb 80 | alarme pb 80      (seuil 0-100 %, defaut 100)\n"
              << "  consigne gb 50 | consigne pb 75  (auto, 0-100 %)\n"
              << "  consigne temp 25                 (temperature PB, C)\n"
              << "  gains gb 5 0.7 3 | gains pb 2 0.22 2\n"
              << "  gains temp 5 0 0                (PID temperature)\n"
              << "  etat | rearme | aide | arret | quitter\n\n";
}

void traiterLigneConsole(const std::string& ligne, RegulationBassins& regulation, RegulationTemperature& regulationTemperature)
{
    std::istringstream iss(ligne);
    std::string action, cible, valeur, surplus;
    if (!(iss >> action))
        return;
    std::transform(action.begin(), action.end(), action.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    if (action == "aide" || action == "help")
    {
        afficherAideConsole();
        return;
    }
    if (action == "quitter" || action == "q")
    {
        finProgrammeDemandee = 1;
        return;
    }
    if (action == "arret")
    {
        demandeArretUrgence = 1;
        std::cout << "Arret logiciel demande, redemarrer pour reprendre.\n";
        return;
    }
    if (action == "rearme")
    {
        demandeRearmement.store(true);
        return;
    }
    if (action == "etat")
    {
        afficherEtatDemande.store(true);
        return;
    }
    if (action == "auto" || action == "manuel")
    {
        if (iss >> surplus)
            std::cerr << "Commande invalide.\n";
        else
            demandeMode.store(action == "auto" ? 1 : 0);
        return;
    }
    // Accepter aussi "mode auto" et "mode manuel".
    if (action == "mode")
    {
        if (!(iss >> cible) || (iss >> surplus) ||
            (cible != "auto" && cible != "manuel"))
            std::cerr << "Syntaxe : mode manuel | mode auto\n";
        else
            demandeMode.store(cible == "auto" ? 1 : 0);
        return;
    }
    if (action == "pompe")
    {
        if (!(iss >> cible) || (iss >> surplus) ||
            (cible != "on" && cible != "off"))
            std::cerr << "Syntaxe : pompe on | pompe off\n";
        else
            demandePompeManuelle.store(cible == "on" ? 1 : 0);
        return;
    }
    if (!(iss >> cible >> valeur))
    {
        std::cerr << "Commande incomplete; saisir aide.\n";
        return;
    }
    std::transform(cible.begin(), cible.end(), cible.begin(), [](unsigned char c) { return std::tolower(c); });


    if (action == "gains" &&
        (cible == "gb" || cible == "pb" || cible == "temp"))
    {
        double kp, ki, kd;

        std::istringstream kpStream(valeur);

        if (!(kpStream >> kp) ||
            (kpStream >> surplus) ||
            !(iss >> ki >> kd) ||
            (iss >> surplus))
        {
            std::cerr
                << "Syntaxe : gains gb/pb/temp Kp Ki Kd\n";

            return;
        }

        bool valide = false;

        if (cible == "gb")
        {
            valide =
                regulation.reglerGainsGB(kp, ki, kd);
        }
        else if (cible == "pb")
        {
            valide =
                regulation.reglerGainsPB(kp, ki, kd);
        }
        else if (cible == "temp")
        {
            valide =
                regulationTemperature.reglerGains(
                    kp, ki, kd
                );
        }

        if (valide)
        {
            std::cout
                << "Gains " << cible
                << " appliques : Kp=" << kp
                << " Ki=" << ki
                << " Kd=" << kd
                << std::endl;
        }
        else
        {
            std::cerr
                << "Gains invalides (0 a 100).\n";
        }

        return;
    }


    if (iss >> surplus)
    {
        std::cerr << "Trop d'arguments.\n";
        return;
    }

    if (action == "arrivee")
    {
        if ((cible != "ec" && cible != "ef") ||
            (valeur != "on" && valeur != "off"))
        {
            std::cerr
                << "Syntaxe : arrivee ec/ef on/off\n";
            return;
        }

        const int commandeArrivee =
            (valeur == "on") ? 1 : 0;

        if (cible == "ec")
            demandeArriveeEC.store(commandeArrivee);
        else
            demandeArriveeEF.store(commandeArrivee);

        return;
    }

    int nombre = 0;

    if (!convertirConsigne(valeur, nombre))
    {
        std::cerr << "Pourcentage entier invalide (0 a 100).\n";
        return;
    }
    if (action == "alarme" && (cible == "gb" || cible == "pb"))
    {
        if (cible == "gb")
            demandeSeuilAlarmeGB.store(nombre);
        else
            demandeSeuilAlarmePB.store(nombre);
    }
    else if (action == "valve" && cible == "gb")
        demandeValveManuelleGB.store(nombre);

    else if (action == "valve" && cible == "pb")
        demandeValveManuellePB.store(nombre);

    else if (action == "valve" && cible == "ec")
        demandeValveManuelleEC.store(nombre);

    else if (action == "valve" && cible == "ef")
        demandeValveManuelleEF.store(nombre);

    else if (action == "consigne" && cible == "gb")
        demandeConsigneGB.store(nombre);

    else if (action == "consigne" && cible == "pb")
        demandeConsignePB.store(nombre);

    else if (action == "consigne" && cible == "temp")
    demandeConsigneTemperature.store(nombre);

    else
        std::cerr << "Commande inconnue; saisir aide.\n";
}

// Interface terminal : une grille fixe, redessinee uniquement si une valeur change.
// Les messages ne font pas defiler l'ecran et le clavier est lu frequemment.
class JournalTerminal : public std::streambuf
{
public:
    std::string dernierMessage() const
    {
        std::lock_guard<std::mutex> garde(mutex_);
        return message_;
    }
protected:
    int overflow(int caractere) override
    {
        if (caractere == traits_type::eof()) return traits_type::not_eof(caractere);
        std::lock_guard<std::mutex> garde(mutex_);
        if (caractere == '\n')
        {
            if (!ligne_.empty()) message_ = ligne_;
            ligne_.clear();
        }
        else if (caractere != '\r' && ligne_.size() < 220)
            ligne_.push_back(static_cast<char>(caractere));
        return caractere;
    }
    std::streamsize xsputn(const char* texte, std::streamsize taille) override
    {
        for (std::streamsize i = 0; i < taille; ++i) overflow(texte[i]);
        return taille;
    }
private:
    mutable std::mutex mutex_;
    std::string ligne_;
    std::string message_ = "Pret.";
};

class ConsoleInteractive::Impl
{
public:
    Impl()
    {
        actif_ = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
        if (actif_ && tcgetattr(STDIN_FILENO, &ancien_) == 0)
        {
            termios nouveau = ancien_;
            nouveau.c_lflag &= ~(ICANON | ECHO);
            nouveau.c_cc[VMIN] = 0;
            nouveau.c_cc[VTIME] = 0;
            if (tcsetattr(STDIN_FILENO, TCSANOW, &nouveau) == 0)
            {
                restaure_ = true;
                envoyer("\033[?1049h\033[2J\033[H\033[?25h");
                ancienCout_ = std::cout.rdbuf(&journal_);
                ancienCerr_ = std::cerr.rdbuf(&journal_);
                filClavier_ = std::thread([this] { boucleClavier(); });
            }
        }
        if (!restaure_) actif_ = false;
    }

    ~Impl()
    {
        restaurer();
    }

    void restaurer()
    {
        if (restaure_)
        {
            finClavier_.store(true);
            if (filClavier_.joinable()) filClavier_.join();
            std::cout.rdbuf(ancienCout_);
            std::cerr.rdbuf(ancienCerr_);
            tcsetattr(STDIN_FILENO, TCSANOW, &ancien_);
            envoyer("\033[?25h\033[?1049l\033[0m");
            restaure_ = false;
            actif_ = false;
        }
    }

    void lire(RegulationBassins& regulation, RegulationTemperature& regulationTemperature)
    {
        std::deque<std::string> commandes;

        {
            std::lock_guard<std::mutex> garde(ecranMutex_);
            commandes.swap(commandes_);
        }

        for (const auto& commande : commandes)
        {
            traiterLigneConsole(
                commande,
                regulation,
                regulationTemperature
            );
        }
    }

    void afficher(const PanelReading& lecture,const ControlePanneau& controle,double pidGB, double pidPB, bool pompe,
              bool alarmeGB, bool alarmePB,bool alarmeVerrouillee,int seuilGB, int seuilPB,
              int arriveeEC, int arriveeEF,double pidTemperature,bool temperatureActive)
    {
        if (!actif_) return;
        std::lock_guard<std::mutex> garde(ecranMutex_);
        struct winsize ws{};
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) != 0) return;
        if (ws.ws_col < 62 || ws.ws_row < 23)
        {
            if (!tailleInvalide_)
                envoyer("\033[2J\033[HTerminal trop petit : minimum 62 colonnes et 23 lignes.");
            tailleInvalide_ = true;
            return;
        }
        if (tailleInvalide_)
        {
            lignes_.fill("");
            envoyer("\033[2J\033[H");
            tailleInvalide_ = false;
        }
        auto valeurs = [](const std::string& titre, double gb, double pb)
        {
            std::ostringstream v;
            v << std::fixed << std::setprecision(2) << std::left << std::setw(22)
              << titre << std::right << std::setw(10) << gb << "     "
              << std::setw(10) << pb;
            return v.str();
        };

        std::ostringstream temperature;

        temperature << std::fixed << std::setprecision(2)
                    << "Temp. PB : "
                    << lecture.temperaturePetitBassin
                    << " C | Consigne : ";

        if (controle.obtenirConsigneTemperature() >= 0)
        {
            temperature
                << controle.obtenirConsigneTemperature()
                << " C";
        }
        else
        {
            temperature << "NON DEFINIE";
        }


        dessinerLigne(1,  "========== PFI - PANNEAU RAM (PI / REEL) ==========");
        dessinerLigne(2,  "Mode : " + controle.obtenirMode() + "        Pompe : " + (pompe ? "ON" : "OFF"));
        dessinerLigne(3,  "---------------------------------------------------");
        dessinerLigne(4,  "                              GB             PB");
        dessinerLigne(5,  valeurs("Niveau (%)", lecture.niveauGrosBassin, lecture.niveauPetitBassin));
        dessinerLigne(6,  valeurs("Consigne (%)", controle.obtenirConsigneGB(), controle.obtenirConsignePB()));
        dessinerLigne(7,  valeurs("Valve mesuree (%)", lecture.ouvertureValve[1], lecture.ouvertureValve[2]));
        dessinerLigne(8,  valeurs("Sortie PID (%)", pidGB, pidPB));
        dessinerLigne(22, valeurs("Seuil alarme (%)", seuilGB, seuilPB));
        dessinerLigne(9,  std::string("Tige debordement : GB ") + (lecture.debordementGrosBassin ? "OUI" : "NON") + "   PB " + (lecture.debordementPetitBassin ? "OUI" : "NON"));

        dessinerLigne(10, temperature.str());
        std::ostringstream valvesTemperature;
        valvesTemperature << std::fixed << std::setprecision(2)
                          << "Valves mesurees : EC " << lecture.ouvertureValve[0]
                          << " % | EF " << lecture.ouvertureValve[3] << " %";
        dessinerLigne(11, valvesTemperature.str());
        const std::string etatEC = arriveeEC == 1 ? "ON" :
                                   arriveeEC == 0 ? "OFF" : "INCONNU";
        const std::string etatEF = arriveeEF == 1 ? "ON" :
                                   arriveeEF == 0 ? "OFF" : "INCONNU";
        dessinerLigne(12, "Arrivees (cmd acceptees) : EC " + etatEC + " | EF " + etatEF);

        std::ostringstream sortieTemperature;

        sortieTemperature
            << std::fixed
            << std::setprecision(2)
            << "PID temp. : "
            << pidTemperature
            << " % | ";

        if (!temperatureActive)
        {
            sortieTemperature << "INACTIF";
        }
        else if (pidTemperature > 0.0)
        {
            sortieTemperature << "CHAUFFAGE";
        }
        else if (pidTemperature < 0.0)
        {
            sortieTemperature << "REFROIDISSEMENT";
        }
        else
        {
            sortieTemperature << "REPOS";
        }

        dessinerLigne(13, sortieTemperature.str());

        dessinerLigne(14, std::string("Securite : ") +
                          (controle.estArretUrgenceActif() ? "ARRET LOGICIEL / DEFAUT ACTIF" :
                           alarmeVerrouillee ? "DEFAUT - commandes bloquees" : "OK"));
        dessinerLigne(15, std::string("Bassin en alarme : ") +
                          (alarmeGB ? "GB " : "") + (alarmePB ? "PB" : ""));
        dessinerLigne(16, "---------------------------------------------------");
        dessinerLigne(17, "manuel | auto | valve gb 10 | alarme gb 80 | aide");
        dessinerLigne(18, "consigne pb 50 | pompe on/off | rearme | quitter");
        dessinerLigne(19, "Commande : " + saisie_);
        dessinerLigne(20, "Entree : valider | Retour arriere : effacer");
        dessinerLigne(21, "Message : " + journal_.dernierMessage());
        placerCurseur();
    }

private:
    void boucleClavier()
    {
        while (!finClavier_.load())
        {
            pollfd fd{};
            fd.fd = STDIN_FILENO;
            fd.events = POLLIN;
            if (poll(&fd, 1, 30) <= 0 || !(fd.revents & POLLIN)) continue;
            char c = 0;
            if (::read(STDIN_FILENO, &c, 1) != 1) continue;
            std::lock_guard<std::mutex> garde(ecranMutex_);
            if (etatEchap_ != 0)
            {
                if (etatEchap_ == 1 && c == '[') { etatEchap_ = 2; continue; }
                if (etatEchap_ == 2 && c >= '0' && c <= '9') { etatEchap_ = 3; continue; }
                if (etatEchap_ == 3 && c != '~') continue;
                etatEchap_ = 0;
                continue;
            }
            if (c == '\033') { etatEchap_ = 1; continue; }
            if (c == '\r' || c == '\n')
            {
                if (!saisie_.empty()) commandes_.push_back(saisie_);
                saisie_.clear();
            }
            else if (c == 127 || c == 8)
            {
                if (!saisie_.empty()) saisie_.pop_back();
            }
            else if (c == 3)
                finProgrammeDemandee = 1;
            else if (static_cast<unsigned char>(c) >= 32 && saisie_.size() < 40)
                saisie_.push_back(c);
            dessinerLigne(19, "Commande : " + saisie_);
            placerCurseur();
        }
    }
    static void envoyer(const std::string& valeur)
    {
        const char* ptr = valeur.data();
        std::size_t reste = valeur.size();
        while (reste > 0)
        {
            const ssize_t n = ::write(STDOUT_FILENO, ptr, reste);
            if (n <= 0) return;
            ptr += n;
            reste -= static_cast<std::size_t>(n);
        }
    }
    void dessinerLigne(int numero, const std::string& texte)
    {
        if (lignes_[numero] == texte) return;
        lignes_[numero] = texte;
        envoyer("\033[" + std::to_string(numero) + ";1H\033[2K" + texte);
    }
    void placerCurseur()
    {
        envoyer("\033[19;" + std::to_string(12 + saisie_.size()) + "H");
    }
    bool actif_ = false;
    bool restaure_ = false;
    bool tailleInvalide_ = false;
    int etatEchap_ = 0;
    termios ancien_{};
    std::streambuf* ancienCout_ = nullptr;
    std::streambuf* ancienCerr_ = nullptr;
    JournalTerminal journal_;
    std::mutex ecranMutex_;
    std::atomic<bool> finClavier_{false};
    std::thread filClavier_;
    std::deque<std::string> commandes_;
    std::array<std::string, 23> lignes_{};
    std::string saisie_;
};

ConsoleInteractive::ConsoleInteractive() : impl_(new Impl) {}

ConsoleInteractive::~ConsoleInteractive() = default;

void ConsoleInteractive::restaurer() 
{ 
    impl_->restaurer(); 
}

void ConsoleInteractive::lire(RegulationBassins& regulation, RegulationTemperature& regulationTemperature) 
{ 
    impl_->lire(regulation, regulationTemperature); 
}


void ConsoleInteractive::afficher(const PanelReading& lecture,const ControlePanneau& controle,double pidGB,
    double pidPB,bool pompe,bool alarmeGB,bool alarmePB,bool alarmeVerrouillee,int seuilGB,
    int seuilPB,int arriveeEC,int arriveeEF,double pidTemperature,bool temperatureActive)
{
    impl_->afficher(
        lecture,
        controle,
        pidGB,
        pidPB,
        pompe,
        alarmeGB,
        alarmePB,
        alarmeVerrouillee,
        seuilGB,
        seuilPB,
        arriveeEC,
        arriveeEF,
        pidTemperature,
        temperatureActive
    );
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA