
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
#include <cmath>

// ============================================================
// AIDE ET COMMANDES CONSOLE
// ============================================================

void afficherAideConsole()
{
    std::cout
        << "\nCommandes (ligne puis Entree) :\n"
        << "  manuel | auto (ou mode manuel | mode auto)\n"
        << "  valve gb 50 | valve pb 0 (manuel, 0-100 %)\n"
        << "  pompe on | pompe off (manuel et auto)\n"
        << "  valve ec 50 | valve ef 50 (manuel, 0-100 %)\n"
        << "  arrivee ec on | arrivee ec off (manuel)\n"
        << "  arrivee ef on | arrivee ef off (manuel)\n"
        << "  alarme gb 80 | alarme pb 80 (0-100 %)\n"
        << "  consigne gb 50 | consigne pb 75 (auto)\n"
        << "  consigne temp 25 (temperature PB, C)\n"
        << "  gains gb 5 0.7 3 | gains pb 2 0.22 2\n"
        << "  gains temp 5 0 0 (PID temperature)\n"
        << "  etat | rearme | aide | arret | quitter\n\n";
}

void traiterLigneConsole(
    const std::string& ligne,
    RegulationBassins& regulation,
    RegulationTemperature& regulationTemperature)
{
    std::istringstream iss(ligne);

    std::string action;
    std::string cible;
    std::string valeur;
    std::string surplus;

    if (!(iss >> action))
        return;

    std::transform(
        action.begin(),
        action.end(),
        action.begin(),
        [](unsigned char c)
        {
            return std::tolower(c);
        }
    );

    // Afficher l'aide.
    if (action == "aide" || action == "help")
    {
        afficherAideConsole();
        return;
    }

    // Quitter le programme.
    if (action == "quitter" || action == "q")
    {
        finProgrammeDemandee = 1;
        return;
    }

    // Arret logiciel.
    if (action == "arret")
    {
        demandeArretUrgence = 1;

        std::cout
            << "Arret logiciel demande, "
            << "redemarrer pour reprendre.\n";

        return;
    }

    // Rearmement des alarmes.
    if (action == "rearme")
    {
        demandeRearmement.store(true);
        return;
    }

    // Demande d'affichage de l'etat.
    if (action == "etat")
    {
        afficherEtatDemande.store(true);
        return;
    }

    // Changement de mode.
    if (action == "auto" || action == "manuel")
    {
        if (iss >> surplus)
        {
            std::cerr << "Commande invalide.\n";
        }
        else
        {
            demandeMode.store(
                action == "auto" ? 1 : 0
            );
        }

        return;
    }

    // Accepter aussi mode auto et mode manuel.
    if (action == "mode")
    {
        if (!(iss >> cible) ||
            (iss >> surplus) ||
            (cible != "auto" && cible != "manuel"))
        {
            std::cerr
                << "Syntaxe : mode manuel | mode auto\n";
        }
        else
        {
            demandeMode.store(
                cible == "auto" ? 1 : 0
            );
        }

        return;
    }

    // Commande de la pompe.
    if (action == "pompe")
    {
        if (!(iss >> cible) ||
            (iss >> surplus) ||
            (cible != "on" && cible != "off"))
        {
            std::cerr
                << "Syntaxe : pompe on | pompe off\n";
        }
        else
        {
            demandePompeManuelle.store(
                cible == "on" ? 1 : 0
            );
        }

        return;
    }

    if (!(iss >> cible >> valeur))
    {
        std::cerr
            << "Commande incomplete; saisir aide.\n";

        return;
    }

    std::transform(
        cible.begin(),
        cible.end(),
        cible.begin(),
        [](unsigned char c)
        {
            return std::tolower(c);
        }
    );

    // ========================================================
    // REGLAGE DES GAINS PID
    // ========================================================

    if (action == "gains" &&
        (cible == "gb" ||
         cible == "pb" ||
         cible == "temp"))
    {
        double kp;
        double ki;
        double kd;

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

    // ========================================================
    // ARRIVEES D'EAU CHAUDE ET FROIDE
    // ========================================================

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
            valeur == "on" ? 1 : 0;

        if (cible == "ec")
        {
            demandeArriveeEC.store(commandeArrivee);
        }
        else
        {
            demandeArriveeEF.store(commandeArrivee);
        }

        return;
    }

    // ========================================================
    // COMMANDES NUMERIQUES
    // ========================================================

    int nombre = 0;

    if (!convertirConsigne(valeur, nombre))
    {
        std::cerr
            << "Pourcentage entier invalide (0 a 100).\n";

        return;
    }

    if (action == "alarme" &&
        (cible == "gb" || cible == "pb"))
    {
        if (cible == "gb")
            demandeSeuilAlarmeGB.store(nombre);
        else
            demandeSeuilAlarmePB.store(nombre);
    }

    else if (action == "valve" && cible == "gb")
    {
        demandeValveManuelleGB.store(nombre);
    }

    else if (action == "valve" && cible == "pb")
    {
        demandeValveManuellePB.store(nombre);
    }

    else if (action == "valve" && cible == "ec")
    {
        demandeValveManuelleEC.store(nombre);
    }

    else if (action == "valve" && cible == "ef")
    {
        demandeValveManuelleEF.store(nombre);
    }

    else if (action == "consigne" && cible == "gb")
    {
        demandeConsigneGB.store(nombre);
    }

    else if (action == "consigne" && cible == "pb")
    {
        demandeConsignePB.store(nombre);
    }

    else if (action == "consigne" && cible == "temp")
    {
        demandeConsigneTemperature.store(nombre);
    }

    else
    {
        std::cerr
            << "Commande inconnue; saisir aide.\n";
    }
}

// ============================================================
// JOURNAL DU TERMINAL
// ============================================================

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
        if (caractere == traits_type::eof())
        {
            return traits_type::not_eof(caractere);
        }

        std::lock_guard<std::mutex> garde(mutex_);

        if (caractere == '\n')
        {
            if (!ligne_.empty())
                message_ = ligne_;

            ligne_.clear();
        }
        else if (caractere != '\r' &&
                 ligne_.size() < 220)
        {
            ligne_.push_back(
                static_cast<char>(caractere)
            );
        }

        return caractere;
    }

    std::streamsize xsputn(
        const char* texte,
        std::streamsize taille) override
    {
        for (std::streamsize i = 0; i < taille; ++i)
        {
            overflow(texte[i]);
        }

        return taille;
    }

private:

    mutable std::mutex mutex_;

    std::string ligne_;
    std::string message_ = "Pret.";
};

// ============================================================
// INTERFACE INTERACTIVE DU TERMINAL
// ============================================================

class ConsoleInteractive::Impl
{
public:

    Impl()
    {
        actif_ =
            isatty(STDIN_FILENO) &&
            isatty(STDOUT_FILENO);

        if (actif_ &&
            tcgetattr(STDIN_FILENO, &ancien_) == 0)
        {
            termios nouveau = ancien_;

            nouveau.c_lflag &= ~(ICANON | ECHO);

            nouveau.c_cc[VMIN] = 0;
            nouveau.c_cc[VTIME] = 0;

            if (tcsetattr(
                    STDIN_FILENO,
                    TCSANOW,
                    &nouveau) == 0)
            {
                restaure_ = true;

                envoyer(
                    "\033[?1049h"
                    "\033[2J"
                    "\033[H"
                    "\033[?25h"
                );

                ancienCout_ =
                    std::cout.rdbuf(&journal_);

                ancienCerr_ =
                    std::cerr.rdbuf(&journal_);

                filClavier_ =
                    std::thread(
                        [this]
                        {
                            boucleClavier();
                        }
                    );
            }
        }

        if (!restaure_)
            actif_ = false;
    }

    ~Impl()
    {
        restaurer();
    }

    // ========================================================
    // RESTAURATION DU TERMINAL
    // ========================================================

    void restaurer()
    {
        if (restaure_)
        {
            finClavier_.store(true);

            if (filClavier_.joinable())
                filClavier_.join();

            std::cout.rdbuf(ancienCout_);
            std::cerr.rdbuf(ancienCerr_);

            tcsetattr(
                STDIN_FILENO,
                TCSANOW,
                &ancien_
            );

            envoyer(
                "\033[0m"
                "\033[?25h"
                "\033[?1049l"
            );

            restaure_ = false;
            actif_ = false;
        }
    }

    // ========================================================
    // TRAITEMENT DES COMMANDES
    // ========================================================

    void lire(
        RegulationBassins& regulation,
        RegulationTemperature& regulationTemperature)
    {
        std::deque<std::string> commandes;

        {
            std::lock_guard<std::mutex>
                garde(ecranMutex_);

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

    // ========================================================
    // NOUVEAU TABLEAU DE BORD
    // ========================================================

    void afficher(
        const PanelReading& lecture,
        const ControlePanneau& controle,
        double pidGB,
        double pidPB,
        bool pompe,
        bool alarmeGB,
        bool alarmePB,
        bool alarmeVerrouillee,
        int seuilGB,
        int seuilPB,
        int arriveeEC,
        int arriveeEF,
        double pidTemperature,
        bool temperatureActive)
    {
        if (!actif_)
            return;

        std::lock_guard<std::mutex>
            garde(ecranMutex_);

        struct winsize ws{};

        if (ioctl(
                STDOUT_FILENO,
                TIOCGWINSZ,
                &ws) != 0)
        {
            return;
        }

        // Dimensions minimales du tableau.
        if (ws.ws_col < 111 || ws.ws_row < 27)
        {
            if (!tailleInvalide_)
            {
                envoyer(
                    "\033[0m\033[2J\033[H"
                    "Terminal trop petit.\n"
                    "Minimum : 111 colonnes et 27 lignes.\n"
                    "Agrandir la fenetre du terminal."
                );
            }

            tailleInvalide_ = true;
            return;
        }

        if (tailleInvalide_)
        {
            lignes_.fill("");

            envoyer("\033[2J\033[H");

            tailleInvalide_ = false;
        }

        // Couleurs ANSI.
        const std::string CYAN  = "\033[96m";
        const std::string VERT  = "\033[92m";
        const std::string ROUGE = "\033[91m";
        const std::string JAUNE = "\033[93m";
        const std::string BLANC = "\033[97m";
        const std::string GRIS  = "\033[90m";
        const std::string GRAS  = "\033[1m";
        const std::string RESET = "\033[0m";

        // Formatage des nombres avec deux decimales.
        auto nombre = [](double valeur)
        {
            std::ostringstream texte;

            texte
                << std::fixed
                << std::setprecision(2)
                << valeur;

            return texte.str();
        };

        // Ajustement du texte a une largeur fixe.
        auto ajuster = [](
            std::string texte,
            std::size_t largeur)
        {
            for (char& c : texte)
            {
                const unsigned char caractere =
                    static_cast<unsigned char>(c);

                if (caractere < 32 ||
                    caractere > 126)
                {
                    c = ' ';
                }
            }

            if (texte.size() > largeur)
            {
                texte.resize(largeur);
            }

            if (texte.size() < largeur)
            {
                texte += std::string(
                    largeur - texte.size(),
                    ' '
                );
            }

            return texte;
        };

        // Formatage des valeurs GB/PB.
        auto valeurs = [&](
            const std::string& titre,
            double gb,
            double pb)
        {
            std::ostringstream texte;

            texte
                << std::left
                << std::setw(24)
                << titre
                << std::right
                << std::setw(12)
                << nombre(gb)
                << std::setw(12)
                << nombre(pb);

            return texte.str();
        };

        // Construction d'une cellule encadree.
        auto cellule = [&](
            const std::string& texte,
            const std::string& couleur)
        {
            return
                CYAN + "| " + RESET +
                couleur + ajuster(texte, 50) +
                RESET + CYAN + " |" + RESET;
        };

        // Construction des deux colonnes.
        auto deuxColonnes = [&](
            int ligne,
            const std::string& gauche,
            const std::string& droite,
            const std::string& couleurGauche,
            const std::string& couleurDroite)
        {
            dessinerLigne(
                ligne,
                cellule(gauche, couleurGauche) +
                "  " +
                cellule(droite, couleurDroite)
            );
        };

        const std::string bordure =
            CYAN +
            "+" + std::string(52, '-') +
            "+  +" + std::string(52, '-') +
            "+" + RESET;

        const std::string separateur =
            CYAN +
            std::string(110, '-') +
            RESET;

        // Etat des arrivees d'eau.
        auto etatArrivee = [](int etat)
        {
            if (etat == 1)
                return std::string("ON");

            if (etat == 0)
                return std::string("OFF");

            return std::string("INCONNU");
        };

        // Etat du PID de temperature.
        std::string modeTemperature = "INACTIF";
        std::string couleurTemperature = JAUNE;

        if (temperatureActive)
        {
            if (pidTemperature > 0.0)
            {
                modeTemperature = "CHAUFFAGE";
                couleurTemperature = ROUGE;
            }
            else if (pidTemperature < 0.0)
            {
                modeTemperature = "REFROIDISSEMENT";
                couleurTemperature = CYAN;
            }
            else
            {
                modeTemperature = "REPOS";
                couleurTemperature = VERT;
            }
        }

        // Etat des securites.
        std::string securite = "OK";
        std::string couleurSecurite = VERT;

        if (controle.estArretUrgenceActif())
        {
            securite =
                "ARRET LOGICIEL / DEFAUT ACTIF";

            couleurSecurite = ROUGE;
        }
        else if (alarmeVerrouillee)
        {
            securite =
                "DEFAUT - COMMANDES BLOQUEES";

            couleurSecurite = ROUGE;
        }

        // Identification des bassins en alarme.
        std::string bassinsAlarme;

        if (alarmeGB)
            bassinsAlarme += "GB ";

        if (alarmePB)
            bassinsAlarme += "PB";

        if (bassinsAlarme.empty())
            bassinsAlarme = "AUCUN";

        // Consigne de temperature.
        const int consigneTemp =
            controle.obtenirConsigneTemperature();

        const std::string consigneTemperature =
            consigneTemp >= 0
            ? std::to_string(consigneTemp) + " C"
            : "NON DEFINIE";

        // Etat des capteurs de debordement.
        const bool debordement =
            lecture.debordementGrosBassin ||
            lecture.debordementPetitBassin;

        // ====================================================
        // ENTETE DU TABLEAU DE BORD
        // ====================================================

        dessinerLigne(
            1,
            GRAS + CYAN +
            "=========================== "
            "PFI - PANNEAU RAM (PI / REEL)"
            " ==========================="
            + RESET
        );

        deuxColonnes(
            2,
            "MODE : " + controle.obtenirMode() +
            "        POMPE : " +
                (pompe ? "ON" : "OFF"),
            "SECURITE : " + securite,
            BLANC,
            couleurSecurite
        );

        dessinerLigne(3, bordure);

        // ====================================================
        // MESURES ET SECURITES
        // ====================================================

        deuxColonnes(
            4,
            "VALEURS DU PROCEDE",
            "ETAT ET SECURITE",
            GRAS + CYAN,
            GRAS + CYAN
        );

        std::ostringstream enteteMesures;

        enteteMesures
            << std::left
            << std::setw(24)
            << "PARAMETRE"
            << std::right
            << std::setw(12)
            << "GB"
            << std::setw(12)
            << "PB";

        deuxColonnes(
            5,
            enteteMesures.str(),
            "Bassin en alarme : " + bassinsAlarme,
            CYAN,
            (alarmeGB || alarmePB) ? ROUGE : VERT
        );

        deuxColonnes(
            6,
            valeurs(
                "Niveau (%)",
                lecture.niveauGrosBassin,
                lecture.niveauPetitBassin
            ),
            "Seuil alarme GB : " +
                std::to_string(seuilGB) + " %",
            BLANC,
            BLANC
        );

        deuxColonnes(
            7,
            valeurs(
                "Consigne (%)",
                controle.obtenirConsigneGB(),
                controle.obtenirConsignePB()
            ),
            "Seuil alarme PB : " +
                std::to_string(seuilPB) + " %",
            BLANC,
            BLANC
        );

        deuxColonnes(
            8,
            valeurs(
                "Valve mesuree (%)",
                lecture.ouvertureValve[1],
                lecture.ouvertureValve[2]
            ),
            "Debordement : " +
                std::string(
                    debordement ? "OUI" : "NON"
                ),
            BLANC,
            debordement ? ROUGE : VERT
        );

        deuxColonnes(
            9,
            valeurs(
                "Sortie PID (%)",
                pidGB,
                pidPB
            ),
            "Verrouillage niveau : " +
                std::string(
                    alarmeVerrouillee
                    ? "ACTIF"
                    : "NON"
                ),
            BLANC,
            alarmeVerrouillee ? ROUGE : VERT
        );

        deuxColonnes(
            10,
            std::string("Tige GB : ") +
                (lecture.debordementGrosBassin
                    ? "OUI" : "NON") +
                "       Tige PB : " +
                (lecture.debordementPetitBassin
                    ? "OUI" : "NON"),
            "",
            debordement ? ROUGE : VERT,
            BLANC
        );

        dessinerLigne(11, bordure);

        // ====================================================
        // TEMPERATURE ET COMMANDES RAPIDES
        // ====================================================

        deuxColonnes(
            12,
            "TEMPERATURE DU PETIT BASSIN",
            "COMMANDES RAPIDES",
            GRAS + CYAN,
            GRAS + CYAN
        );

        deuxColonnes(
            13,
            "Temperature : " +
                nombre(
                    lecture.temperaturePetitBassin
                ) + " C",
            "manuel | auto",
            BLANC,
            VERT
        );

        deuxColonnes(
            14,
            "Consigne    : " +
                consigneTemperature,
            "valve gb/pb/ec/ef 0-100",
            consigneTemp >= 0 ? BLANC : JAUNE,
            VERT
        );

        deuxColonnes(
            15,
            "Sortie PID  : " +
                nombre(pidTemperature) + " %",
            "consigne gb/pb 0-100",
            BLANC,
            VERT
        );

        deuxColonnes(
            16,
            "Etat PID    : " +
                modeTemperature,
            "consigne temp 25",
            couleurTemperature,
            VERT
        );

        deuxColonnes(
            17,
            "VALVES EC / EF (MESUREES)",
            "gains gb/pb/temp Kp Ki Kd",
            GRAS + CYAN,
            VERT
        );

        const std::string affichageEC =
            std::isfinite(lecture.ouvertureValve[0])
            ? nombre(lecture.ouvertureValve[0]) + " %"
            : "INVALIDE";

        const std::string affichageEF =
            std::isfinite(lecture.ouvertureValve[3])
            ? nombre(lecture.ouvertureValve[3]) + " %"
            : "INVALIDE";

        deuxColonnes(
            18,
            "EC : " + affichageEC +
            "  |  EF : " + affichageEF,
            "arrivee ec/ef on/off",
            BLANC,
            VERT
        );

        deuxColonnes(
            19,
            "ARRIVEES (COMMANDES ACCEPTEES)",
            "pompe on/off | alarme gb/pb 80",
            GRAS + CYAN,
            VERT
        );

        deuxColonnes(
            20,
            "EC : " +
                etatArrivee(arriveeEC) +
                "        EF : " +
                etatArrivee(arriveeEF),
            "etat | aide | rearme",
            (arriveeEC < 0 || arriveeEF < 0)
                ? JAUNE
                : BLANC,
            VERT
        );

        deuxColonnes(
            21,
            "Courants relus : EC " +
                nombre(lecture.courant[0]) +
                " mA | EF " +
                nombre(lecture.courant[3]) + " mA",
            "arret | quitter",
            BLANC,
            JAUNE
        );

        dessinerLigne(22, bordure);

        // ====================================================
        // MESSAGES ET COMMANDE
        // ====================================================

        dessinerLigne(
            23,
            CYAN + "Message : " + RESET +
            ajuster(
                journal_.dernierMessage(),
                100
            )
        );

        dessinerLigne(
            24,
            VERT + "> Commande : " +
            RESET + saisie_
        );

        dessinerLigne(
            25,
            GRIS +
            "Entree : valider | Retour arriere : effacer"
            " | aide : commandes disponibles" +
            RESET
        );

        dessinerLigne(26, separateur);

        placerCurseur();
    }

private:

    // ========================================================
    // THREAD DE LECTURE DU CLAVIER
    // ========================================================

    void boucleClavier()
    {
        while (!finClavier_.load())
        {
            pollfd fd{};

            fd.fd = STDIN_FILENO;
            fd.events = POLLIN;

            if (poll(&fd, 1, 30) <= 0 ||
                !(fd.revents & POLLIN))
            {
                continue;
            }

            char c = 0;

            if (::read(STDIN_FILENO, &c, 1) != 1)
                continue;

            std::lock_guard<std::mutex>
                garde(ecranMutex_);

            // Gestion des sequences d'echappement.
            if (etatEchap_ != 0)
            {
                if (etatEchap_ == 1 && c == '[')
                {
                    etatEchap_ = 2;
                    continue;
                }

                if (etatEchap_ == 2 &&
                    c >= '0' && c <= '9')
                {
                    etatEchap_ = 3;
                    continue;
                }

                if (etatEchap_ == 3 && c != '~')
                    continue;

                etatEchap_ = 0;
                continue;
            }

            if (c == '\033')
            {
                etatEchap_ = 1;
                continue;
            }

            // Validation de la commande.
            if (c == '\r' || c == '\n')
            {
                if (!saisie_.empty())
                {
                    commandes_.push_back(saisie_);
                }

                saisie_.clear();
            }

            // Retour arriere.
            else if (c == 127 || c == 8)
            {
                if (!saisie_.empty())
                    saisie_.pop_back();
            }

            // Demande d'arret.
            else if (c == 3)
            {
                finProgrammeDemandee = 1;
            }

            // Ajout d'un caractere.
            else if (
                static_cast<unsigned char>(c) >= 32 &&
                static_cast<unsigned char>(c) <= 126 &&
                saisie_.size() < 40)
            {
                saisie_.push_back(c);
            }

            // Mise a jour de la zone de commande.
            if (!tailleInvalide_)
            {
                dessinerLigne(
                    24,
                    "\033[92m> Commande : \033[0m" +
                    saisie_
                );

                placerCurseur();
            }
        }
    }

    // ========================================================
    // ECRITURE DANS LE TERMINAL
    // ========================================================

    static void envoyer(const std::string& valeur)
    {
        const char* ptr = valeur.data();

        std::size_t reste = valeur.size();

        while (reste > 0)
        {
            const ssize_t n =
                ::write(
                    STDOUT_FILENO,
                    ptr,
                    reste
                );

            if (n <= 0)
                return;

            ptr += n;

            reste -=
                static_cast<std::size_t>(n);
        }
    }

    // Redessiner uniquement les lignes modifiees.
    void dessinerLigne(
        int numero,
        const std::string& texte)
    {
        if (numero <= 0 ||
            static_cast<std::size_t>(numero)
                >= lignes_.size())
        {
            return;
        }

        if (lignes_[numero] == texte)
            return;

        lignes_[numero] = texte;

        envoyer(
            "\033[0m\033[" +
            std::to_string(numero) +
            ";1H\033[2K" +
            texte +
            "\033[0m"
        );
    }

    // Positionner le curseur dans la zone de commande.
    void placerCurseur()
    {
        if (tailleInvalide_)
            return;

        envoyer(
            "\033[24;" +
            std::to_string(14 + saisie_.size()) +
            "H"
        );
    }

    // ========================================================
    // VARIABLES INTERNES
    // ========================================================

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

    // Indices 1 a 26 pour les lignes du tableau.
    std::array<std::string, 27> lignes_{};

    std::string saisie_;
};

// ============================================================
// INTERFACE PUBLIQUE
// ============================================================

ConsoleInteractive::ConsoleInteractive()
    : impl_(new Impl)
{
}

ConsoleInteractive::~ConsoleInteractive() = default;

void ConsoleInteractive::restaurer()
{
    impl_->restaurer();
}

void ConsoleInteractive::lire(
    RegulationBassins& regulation,
    RegulationTemperature& regulationTemperature)
{
    impl_->lire(
        regulation,
        regulationTemperature
    );
}

void ConsoleInteractive::afficher(
    const PanelReading& lecture,
    const ControlePanneau& controle,
    double pidGB,
    double pidPB,
    bool pompe,
    bool alarmeGB,
    bool alarmePB,
    bool alarmeVerrouillee,
    int seuilGB,
    int seuilPB,
    int arriveeEC,
    int arriveeEF,
    double pidTemperature,
    bool temperatureActive)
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
