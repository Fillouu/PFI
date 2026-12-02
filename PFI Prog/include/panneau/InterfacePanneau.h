// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once

#include <string>
#include "Panneau.h"

class InterfacePanneau
{
public:
    InterfacePanneau();
    ~InterfacePanneau();

    bool connecter(const std::string& port);
    bool lireCapteurs(PanelReading& lecture);

    // Commandes des actionneurs
    bool commanderValveGB(double ouverture);
    bool commanderValvePB(double ouverture);
    bool commanderPompe(bool marche);

    bool commanderValveEC(double ouverture);
    bool commanderValveEF(double ouverture);

    bool commanderArriveeEC(bool ouverte);
    bool commanderArriveeEF(bool ouverte);

    // -1 : inconnue, 0 : OFF accepte, 1 : ON accepte.
    int obtenirCommandeArriveeEC() const;
    int obtenirCommandeArriveeEF() const;

    bool mettreEnSecuriteSimulateur();

    void deconnecter();
    std::string obtenirErreur() const;


private:
    Panel panneau;
    int commandeArriveeEC = -1;
    int commandeArriveeEF = -1;
};
// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
