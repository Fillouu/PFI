
#pragma once

#include <string>

enum class ModePanneau
{
    MANUEL,
    AUTOMATIQUE
};

class ControlePanneau
{
public:
    ControlePanneau();

    bool changerMode(const std::string& nouveauMode);

    std::string obtenirMode() const;

    bool definirConsigneGB(int consigne);
    bool definirConsignePB(int consigne);

    int obtenirConsigneGB() const;
    int obtenirConsignePB() const;

    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA

    bool definirConsigneTemperature(int consigne);
    int obtenirConsigneTemperature() const;

    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA

    void declencherArretUrgence();
    bool estArretUrgenceActif() const;

private:
    ModePanneau modeActuel;

    bool arretUrgenceActif = false;

    int consigneGB = 0;
    int consignePB = 0;

    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA

    int consigneTemperature = -1;

    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
};
