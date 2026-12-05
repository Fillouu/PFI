

#include "panneau/RegulationTemperature.h"

#include <cmath>

RegulationTemperature::RegulationTemperature()
    : pidTemperature_(18.0, 0.05, 5.0)
{
    pidTemperature_.definirLimites(-100.0, 100.0);
}

void RegulationTemperature::reinitialiser()
{
    pidTemperature_.reinitialiser();

    sortiePid_ = 0.0;
}

CommandesTemperature RegulationTemperature::calculer(
    double consigne,
    double temperature,
    double dt,
    bool autorise)
{
    CommandesTemperature commandes;

    // Verification de l'autorisation et des mesures.
    if (!autorise ||
        !std::isfinite(consigne) ||
        !std::isfinite(temperature) ||
        !std::isfinite(dt) ||
        consigne < 5.0 ||
        consigne > 50.0 ||
        temperature < 5.0 ||
        temperature > 50.0 ||
        dt <= 0.0 ||
        dt > 5.0)
    {
        reinitialiser();

        return commandes;
    }

    // Calcul de la sortie du PID.
    sortiePid_ = pidTemperature_.calculer(
        consigne,
        temperature,
        dt
    );

    // Chauffage.
    if (sortiePid_ > 0.0)
    {
        commandes.valveEC = sortiePid_;
        commandes.valveEF = 0.0;

        commandes.arriveeEC = true;
        commandes.arriveeEF = false;
    }

    // Refroidissement.
    else if (sortiePid_ < 0.0)
    {
        commandes.valveEC = 0.0;
        commandes.valveEF = -sortiePid_;

        commandes.arriveeEC = false;
        commandes.arriveeEF = true;
    }

    return commandes;
}

bool RegulationTemperature::reglerGains(
    double kp,
    double ki,
    double kd)
{
    if (!pidTemperature_.definirGains(kp, ki, kd))
    {
        return false;
    }

    reinitialiser();

    return true;
}

double RegulationTemperature::obtenirSortiePid() const
{
    return sortiePid_;
}
