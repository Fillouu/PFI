#pragma once

#include <string>

#include "balance/LecteurBalance.h"
#include "balance/MesuresBalance.h"

class ControleBalance
{
public:
    bool connecter(const std::string& port);
    void deconnecter();

    bool actualiser();

    bool estConnecte() const;
    bool communicationValide() const;

    const MesuresBalance& obtenirMesures() const;

    std::string obtenirErreur() const;

private:
    LecteurBalance lecteur_;

    MesuresBalance mesures_;

    bool communicationValide_ = false;

    std::string erreur_;
};
