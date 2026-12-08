
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>

#include "melangeur/EtatMelangeur.h"
#include "melangeur/LecteurMelangeur.h"

class ControleMelangeur
{
public:
    bool connecter(const std::string& port);

    void deconnecter();

    bool actualiser();

    bool estConnecte() const;

    bool communicationValide() const;

    bool definirMode(ModeMelangeur mode);

    ModeMelangeur obtenirMode() const;

    bool commanderManuel(
        Moteur moteur,
        bool marche
    );

    bool commanderAutomatique(
        Moteur moteur,
        bool marche
    );

    bool arreterTousMoteurs();

    const EtatMelangeur& obtenirEtat() const;

    std::string obtenirErreur() const;

private:
    bool commander(
        Moteur moteur,
        bool marche
    );

    bool traiterErreur(
        const std::string& message
    );

    LecteurMelangeur lecteur_;

    EtatMelangeur etat_;

    ModeMelangeur mode_ =
        ModeMelangeur::MANUEL;

    bool communicationValide_ = false;

    std::string erreur_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
