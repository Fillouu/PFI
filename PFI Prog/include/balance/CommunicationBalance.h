#pragma once

#include <array>
#include <string>

#include "commun/ClientMqtt.h"
#include "balance/MesuresBalance.h"

class CommunicationBalance
{
public:
    explicit CommunicationBalance(ClientMqtt& mqtt);

    bool publierMesures(const MesuresBalance& mesures);

    void reinitialiser();

private:
    ClientMqtt& mqtt;

    std::array<std::string, 3> dernieresValeurs{};

    std::array<bool, 3> valeursPubliees{};
};
