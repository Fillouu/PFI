#pragma once

#include <string>

struct MesuresBalance
{
    double poids = 0.0;
    double tare = 0.0;

    std::string unite = "kg";

    bool net = false;
    bool mouvement = false;
    bool surcapacite = false;
    bool valide = false;
};
