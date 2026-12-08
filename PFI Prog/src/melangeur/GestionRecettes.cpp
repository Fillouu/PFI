
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/GestionRecettes.h"

#include <limits>

// ============================================================
// DECODAGE D'UNE RECETTE
// ============================================================

bool GestionRecettes::decoderRecette(
    const std::string& message,
    Recette& recette)
{
    recette = Recette{};

    Recette resultat;

    std::size_t position = 0;

    for (std::size_t i = 0; i < 3; ++i)
    {
        if (position >= message.size())
            return false;

        int valeur = 0;

        bool chiffrePresent = false;

        while (position < message.size())
        {
            const char caractere =
                message[position];

            if (caractere == '-')
                break;

            if (caractere < '0' ||
                caractere > '9')
            {
                return false;
            }

            const int chiffre =
                caractere - '0';

            // Eviter un depassement de capacite.
            if (valeur >
                (std::numeric_limits<int>::max()
                 - chiffre) / 10)
            {
                return false;
            }

            valeur = valeur * 10 + chiffre;

            chiffrePresent = true;

            ++position;
        }

        if (!chiffrePresent)
            return false;

        resultat.grammes[i] = valeur;

        if (i < 2)
        {
            if (position >= message.size() ||
                message[position] != '-')
            {
                return false;
            }

            ++position;
        }
    }

    // Refuser les caracteres supplementaires.
    if (position != message.size())
        return false;

    // Une recette vide est interdite.
    if (resultat.poidsTotal() == 0)
        return false;

    recette = resultat;

    return true;
}

// ============================================================
// AJOUT D'UNE RECETTE DANS LA FILE FIFO
// ============================================================

bool GestionRecettes::ajouter(
    const std::string& message)
{
    Recette nouvelleRecette;

    if (!decoderRecette(
            message,
            nouvelleRecette))
    {
        erreur_ = "Format de recette invalide";

        return false;
    }

    if (recettes_.size() >= MAX_RECETTES)
    {
        erreur_ = "File de recettes pleine";

        return false;
    }

    recettes_.push(nouvelleRecette);

    erreur_.clear();

    return true;
}

// ============================================================
// DEMARRAGE DE LA PLUS ANCIENNE RECETTE
// ============================================================

bool GestionRecettes::demarrer()
{
    if (recetteActive_)
    {
        erreur_ = "Une recette est deja active";

        return false;
    }

    if (recettes_.empty())
    {
        erreur_ = "Aucune recette en attente";

        return false;
    }

    recetteActuelle_ = recettes_.front();

    recettes_.pop();

    recetteActive_ = true;

    etat_ = EtatRecette::EN_COURS;

    erreur_.clear();

    return true;
}

// ============================================================
// COMMANDE STOP
// ============================================================

bool GestionRecettes::suspendre()
{
    if (!recetteActive_ ||
        etat_ != EtatRecette::EN_COURS)
    {
        erreur_ = "Aucune recette en execution";

        return false;
    }

    etat_ = EtatRecette::PAUSE;

    erreur_.clear();

    return true;
}

// ============================================================
// COMMANDE GO APRES UNE PAUSE
// ============================================================

bool GestionRecettes::reprendre()
{
    if (!recetteActive_ ||
        etat_ != EtatRecette::PAUSE)
    {
        erreur_ = "Aucune recette en pause";

        return false;
    }

    etat_ = EtatRecette::EN_COURS;

    erreur_.clear();

    return true;
}

// ============================================================
// COMMANDE FLUSH
// ============================================================

bool GestionRecettes::abandonner()
{
    if (!recetteActive_)
    {
        erreur_ = "Aucune recette a abandonner";

        return false;
    }

    // Detruire uniquement la recette actuelle.
    // Les autres recettes restent dans la file.
    recetteActuelle_ = Recette{};

    recetteActive_ = false;

    etat_ = EtatRecette::ATTENTE;

    erreur_.clear();

    return true;
}

// ============================================================
// FIN NORMALE D'UNE RECETTE
// ============================================================

bool GestionRecettes::terminer()
{
    if (!recetteActive_ ||
        etat_ != EtatRecette::EN_COURS)
    {
        erreur_ = "Aucune recette en execution";

        return false;
    }

    recetteActive_ = false;

    etat_ = EtatRecette::TERMINEE;

    erreur_.clear();

    return true;
}

// ============================================================
// ACCES AUX INFORMATIONS
// ============================================================

bool GestionRecettes::recetteActive() const
{
    return recetteActive_;
}

EtatRecette GestionRecettes::obtenirEtat() const
{
    return etat_;
}

const Recette&
GestionRecettes::obtenirRecette() const
{
    return recetteActuelle_;
}

std::size_t GestionRecettes::nombreRecettes() const
{
    return recettes_.size();
}

std::string GestionRecettes::obtenirErreur() const
{
    return erreur_;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
