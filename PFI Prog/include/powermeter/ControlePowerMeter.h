// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include "powermeter/LecteurPowerMeter.h"
#include "powermeter/MesuresPowerMeter.h"

class ControlePowerMeter
{
public:
    bool ouvrir(const char* chemin);

    void fermer();

    bool actualiser();

    void afficher() const;

    bool estOuvert() const;

    const MesuresPowerMeter& obtenirMesures() const;

    const char* obtenirErreur() const;

private:
    LecteurPowerMeter lecteur;

    MesuresPowerMeter mesures;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA