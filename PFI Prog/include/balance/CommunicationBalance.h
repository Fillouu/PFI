
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>
#include <string>
#include <chrono>

#include "commun/ClientMqtt.h"
#include "balance/MesuresBalance.h"

class CommunicationBalance
{
public:
    explicit CommunicationBalance(ClientMqtt& mqtt);

    bool publierMesures(
        const MesuresBalance& mesures
    );

    bool publierMesurePeriodique(
        const MesuresBalance& mesures,
        bool communicationSerieValide
    );

    void reinitialiser();

private:
    using Horloge = std::chrono::steady_clock;

    static constexpr std::chrono::milliseconds
        PERIODE_MESURE{250};

    ClientMqtt& mqtt;

    std::array<std::string, 3>
        dernieresValeurs{};

    std::array<bool, 3>
        valeursPubliees{};

    Horloge::time_point
        dernierePublicationMesure{};

    bool mesurePubliee = false;

    bool derniereValidite = false;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
