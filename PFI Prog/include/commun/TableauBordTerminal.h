
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <streambuf>
#include <mutex>
#include <unistd.h>
#include <sys/ioctl.h>
#include <cmath>

class TableauBordTerminal
{
private:

    // Conserver les messages sans faire defiler le terminal.
    class Journal : public std::streambuf
    {
    public:
        std::string dernierMessage() const
        {
            std::lock_guard<std::mutex> garde(verrou_);

            return message_;
        }

    protected:
        int overflow(int c) override
        {
            if (c == traits_type::eof())
                return traits_type::not_eof(c);

            std::lock_guard<std::mutex> garde(verrou_);

            if (c == '\n')
            {
                if (!ligne_.empty())
                    message_ = ligne_;

                ligne_.clear();
            }
            else if (c != '\r' && ligne_.size() < 200)
            {
                ligne_.push_back(static_cast<char>(c));
            }

            return c;
        }

        std::streamsize xsputn(
            const char* texte,
            std::streamsize taille) override
        {
            for (std::streamsize i = 0; i < taille; ++i)
                overflow(texte[i]);

            return taille;
        }

    private:
        mutable std::mutex verrou_;

        std::string ligne_;

        std::string message_ = "Programme initialise.";
    };

public:

    inline static const std::string CYAN  = "\033[96m";
    inline static const std::string VERT  = "\033[92m";
    inline static const std::string ROUGE = "\033[91m";
    inline static const std::string JAUNE = "\033[93m";
    inline static const std::string BLANC = "\033[97m";
    inline static const std::string GRIS  = "\033[90m";
    inline static const std::string GRAS  = "\033[1m";
    inline static const std::string RESET = "\033[0m";

    TableauBordTerminal()
    {
        actif_ = isatty(STDOUT_FILENO);

        if (!actif_)
            return;

        sortieOriginale_ = std::cout.rdbuf();
        erreurOriginale_ = std::cerr.rdbuf();

        envoyer(
            "\033[?1049h"
            "\033[2J"
            "\033[H"
            "\033[?25l"
        );

        std::cout.rdbuf(&journal_);
        std::cerr.rdbuf(&journal_);
    }

    ~TableauBordTerminal()
    {
        restaurer();
    }

    TableauBordTerminal(
        const TableauBordTerminal&) = delete;

    TableauBordTerminal& operator=(
        const TableauBordTerminal&) = delete;

    void restaurer()
    {
        if (!actif_)
            return;

        std::cout.rdbuf(sortieOriginale_);
        std::cerr.rdbuf(erreurOriginale_);

        envoyer(
            "\033[0m"
            "\033[?25h"
            "\033[?1049l"
        );

        actif_ = false;
    }

    static std::string ajuster(
        std::string texte,
        std::size_t largeur)
    {
        for (char& c : texte)
        {
            const unsigned char octet =
                static_cast<unsigned char>(c);

            if (octet < 32 || octet > 126)
                c = ' ';
        }

        if (texte.size() > largeur)
            texte.resize(largeur);

        if (texte.size() < largeur)
            texte.append(largeur - texte.size(), ' ');

        return texte;
    }

    static std::string nombre(
        double valeur,
        int decimales = 2)
    {
        if (!std::isfinite(valeur))
            return "INVALIDE";

        std::ostringstream flux;

        flux << std::fixed
             << std::setprecision(decimales)
             << valeur;

        return flux.str();
    }

    static std::string mesure(
        const std::string& titre,
        const std::string& valeur)
    {
        return ajuster(titre, 24) + valeur;
    }

    void commencer(const std::string& titre)
    {
        nouvellesLignes_.clear();

        std::string entete =
            " PFI - " + titre + " (PI / REEL) ";

        const std::size_t largeur = 90;

        entete = ajuster(
            entete,
            entete.size() > largeur
                ? largeur
                : entete.size()
        );

        const std::size_t gauche =
            (largeur - entete.size()) / 2;

        const std::size_t droite =
            largeur - entete.size() - gauche;

        nouvellesLignes_.push_back(
            GRAS + CYAN +
            std::string(gauche, '=') +
            entete +
            std::string(droite, '=') +
            RESET
        );
    }

    void bordure()
    {
        nouvellesLignes_.push_back(
            CYAN +
            "+" + std::string(42, '-') +
            "+  +" + std::string(42, '-') +
            "+" + RESET
        );
    }

    void ligne(
        const std::string& gauche,
        const std::string& droite,
        const std::string& couleurGauche = BLANC,
        const std::string& couleurDroite = BLANC)
    {
        nouvellesLignes_.push_back(
            cellule(gauche, couleurGauche) +
            "  " +
            cellule(droite, couleurDroite)
        );
    }

    void terminer(const std::string& message = "")
    {
        bordure();

        const std::string contenu =
            message.empty()
            ? journal_.dernierMessage()
            : message;

        nouvellesLignes_.push_back(
            CYAN + "Message : " + RESET +
            ajuster(contenu, 80)
        );

        nouvellesLignes_.push_back(
            GRIS +
            "CTRL+C : quitter | Actualisation automatique"
            + RESET
        );

        nouvellesLignes_.push_back(
            CYAN + std::string(90, '-') + RESET
        );

        afficher();
    }

private:

    static std::string cellule(
        const std::string& contenu,
        const std::string& couleur)
    {
        return CYAN + "| " + RESET +
               couleur + ajuster(contenu, 40) +
               RESET + CYAN + " |" + RESET;
    }

    void envoyer(const std::string& texte)
    {
        if (sortieOriginale_ == nullptr)
            return;

        sortieOriginale_->sputn(
            texte.data(),
            static_cast<std::streamsize>(
                texte.size()
            )
        );

        sortieOriginale_->pubsync();
    }

    void afficher()
    {
        if (!actif_)
        {
            // Sortie redirigee : conserver les logs
            // sans sequences de positionnement.
            for (const auto& ligne : nouvellesLignes_)
            {
                bool sequence = false;

                for (char c : ligne)
                {
                    if (c == '\033')
                    {
                        sequence = true;
                        continue;
                    }

                    if (sequence)
                    {
                        if (c == 'm')
                            sequence = false;

                        continue;
                    }

                    std::cout.put(c);
                }

                std::cout << '\n';
            }

            std::cout << std::flush;

            return;
        }

        winsize taille{};

        if (ioctl(
                STDOUT_FILENO,
                TIOCGWINSZ,
                &taille) != 0)
        {
            return;
        }

        const std::size_t minimumLignes =
            nouvellesLignes_.size() + 1;

        if (taille.ws_col < 91 ||
            taille.ws_row < minimumLignes)
        {
            if (!tailleInvalide_)
            {
                envoyer(
                    "\033[2J\033[H" +
                    JAUNE +
                    std::string("Terminal trop petit.") +
                    RESET +
                    "\nMinimum : 91 colonnes et " +
                    std::to_string(minimumLignes) +
                    " lignes.\n" +
                    "Agrandir la fenetre du terminal."
                );
            }

            tailleInvalide_ = true;

            return;
        }

        if (tailleInvalide_ ||
            anciennesLignes_.size() !=
                nouvellesLignes_.size())
        {
            envoyer("\033[2J\033[H");

            anciennesLignes_.clear();

            anciennesLignes_.resize(
                nouvellesLignes_.size()
            );

            tailleInvalide_ = false;
        }

        std::string miseAJour;

        for (std::size_t i = 0;
             i < nouvellesLignes_.size();
             ++i)
        {
            // Redessiner seulement les lignes modifiees.
            if (anciennesLignes_[i] ==
                nouvellesLignes_[i])
            {
                continue;
            }

            anciennesLignes_[i] =
                nouvellesLignes_[i];

            miseAJour +=
                RESET + "\033[" +
                std::to_string(i + 1) +
                ";1H\033[2K" +
                nouvellesLignes_[i] +
                RESET;
        }

        if (!miseAJour.empty())
            envoyer(miseAJour);
    }

    bool actif_ = false;
    bool tailleInvalide_ = false;

    std::streambuf* sortieOriginale_ = nullptr;
    std::streambuf* erreurOriginale_ = nullptr;

    Journal journal_;

    std::vector<std::string> anciennesLignes_;
    std::vector<std::string> nouvellesLignes_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
