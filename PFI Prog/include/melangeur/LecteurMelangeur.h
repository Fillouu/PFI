// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>

#include "SerialPort.h"
#include "melangeur/EtatMelangeur.h"

class LecteurMelangeur
{
public:
    bool connecter(const std::string& port);

    void deconnecter();

    bool estConnecte() const;

    bool lireEtat(EtatMelangeur& etat);

    bool commanderMoteur(
        Moteur moteur,
        bool marche
    );

    bool arreterTousMoteurs();

    std::string obtenirErreur() const;

    static bool decoderEtat(
        const std::string& trame,
        EtatMelangeur& etat
    );

private:
    bool echanger(
        const std::string& commande,
        std::string& reponse
    );

    SerialPort portSerie_;

    std::string erreur_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA