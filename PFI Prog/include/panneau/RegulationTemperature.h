#pragma once
#include "panneau/Pid.h"
struct CommandesTemperature
{
    double valveEC = 0.0;
    double valveEF = 0.0;
    bool arriveeEC = false;
    bool arriveeEF = false;
};
class RegulationTemperature
{
public:
    RegulationTemperature();
    CommandesTemperature calculer(double consigne, double temperature, double dt, bool autorise);
    void reinitialiser();
    bool reglerGains(double kp, double ki, double kd);
    double obtenirSortiePid() const;
    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    const Pid& obtenirPidTemperature() const { return pidTemperature_; }
    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
private:
    Pid pidTemperature_;
    double sortiePid_ = 0.0;
};
