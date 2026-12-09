
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>
#include <chrono>
#include <cmath>

struct MesuresDosage
{
    using Horloge = std::chrono::steady_clock;

    double poids = 0.0;

    double tare = 0.0;

    std::string unite;

    bool valide = false;

    Horloge::time_point derniereReception{};

    static constexpr double
        GRAMMES_PAR_KG = 1000.0;

    static constexpr double
        GRAMMES_PAR_LB = 453.59237;

    bool actualiser(
        double nouveauPoids,
        double nouvelleTare,
        const std::string& nouvelleUnite,
        bool mesureValide,
        Horloge::time_point reception)
    {
        invalider();

        if (!mesureValide ||
            !std::isfinite(nouveauPoids) ||
            !std::isfinite(nouvelleTare))
        {
            return false;
        }

        if (nouvelleUnite != "kg" &&
            nouvelleUnite != "lb")
        {
            return false;
        }

        poids = nouveauPoids;
        tare = nouvelleTare;
        unite = nouvelleUnite;

        derniereReception = reception;

        valide = true;

        return true;
    }

    double facteurConversion() const
    {
        if (unite == "kg")
            return GRAMMES_PAR_KG;

        if (unite == "lb")
            return GRAMMES_PAR_LB;

        return 0.0;
    }

    double poidsGrammes() const
    {
        return poids * facteurConversion();
    }

    double tareGrammes() const
    {
        return tare * facteurConversion();
    }

    bool estFraiche(
        Horloge::time_point maintenant,
        std::chrono::milliseconds delaiMax)
        const
    {
        if (!valide ||
            maintenant < derniereReception)
        {
            return false;
        }

        return
            maintenant - derniereReception
                <= delaiMax;
    }

    void invalider()
    {
        valide = false;
    }
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
