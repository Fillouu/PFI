// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>
#include <string>

#include "commun/ClientMqtt.h"
#include "powermeter/MesuresPowerMeter.h"

class CommunicationPowerMeter
{
public:
    explicit CommunicationPowerMeter(ClientMqtt& mqtt);

    bool publierMesures(const MesuresPowerMeter& mesures);

    void reinitialiser();

private:
    ClientMqtt& mqtt;

    std::array<std::string, 8> dernieresValeurs{};

    std::array<bool, 8> valeursPubliees{};
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA