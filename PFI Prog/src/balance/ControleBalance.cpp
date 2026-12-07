#include "balance/ControleBalance.h"

bool ControleBalance::connecter(const std::string& port)
{
    deconnecter();

    if (!lecteur_.connecter(port))
    {
        erreur_ = lecteur_.obtenirErreur();

        return false;
    }

    erreur_.clear();

    return true;
}

void ControleBalance::deconnecter()
{
    lecteur_.deconnecter();

    communicationValide_ = false;

    mesures_ = MesuresBalance{};
}

bool ControleBalance::actualiser()
{
    MesuresBalance nouvellesMesures;

    if (!lecteur_.lire(nouvellesMesures))
    {
        erreur_ = lecteur_.obtenirErreur();

        deconnecter();

        return false;
    }

    mesures_ = nouvellesMesures;

    communicationValide_ = true;

    erreur_.clear();

    return true;
}

bool ControleBalance::estConnecte() const
{
    return lecteur_.estConnecte();
}

bool ControleBalance::communicationValide() const
{
    return communicationValide_;
}

const MesuresBalance& ControleBalance::obtenirMesures() const
{
    return mesures_;
}

std::string ControleBalance::obtenirErreur() const
{
    return erreur_;
}
