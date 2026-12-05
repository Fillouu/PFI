// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <atomic>
#include <chrono>
#include <string>

#include "commun/ClientMqtt.h"

class GestionAlarmePowerMeter
{
public:
    explicit GestionAlarmePowerMeter(ClientMqtt& mqtt);

    void actualiser(bool communicationValide);

    void recevoirMessage(
        const std::string& topic,
        const std::string& message
    );

    bool estActive() const;

    void reinitialiserPublication();

private:
    ClientMqtt& mqtt;

    bool alarmeActive = false;
    bool alarmePubliee = false;
    bool defautPresent = false;
    bool defautEnCours = false;
    bool effacementEnAttente = false;

    std::atomic<bool> reconnaissanceRecue{false};

    std::chrono::steady_clock::time_point debutDefaut{};
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA