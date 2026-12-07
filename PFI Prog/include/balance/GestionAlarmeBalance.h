#pragma once

#include <atomic>
#include <chrono>
#include <string>

#include "commun/ClientMqtt.h"

class GestionAlarmeBalance
{
public:
    explicit GestionAlarmeBalance(ClientMqtt& mqtt);

    void actualiser(bool communicationValide);

    void recevoirMessage(
        const std::string& topic,
        const std::string& message
    );

    void reinitialiserPublication();

    bool alarmeActive() const;

    static constexpr const char* TOPIC =
        "RAM/ALARMES/ETATS/ALR_CNX_BAL";

private:
    ClientMqtt& mqtt_;

    std::atomic<bool> ackRecu_{false};

    bool defautEnCours_ = false;
    bool alarmeActive_ = false;
    bool defautReconnu_ = false;

    bool publicationEnAttente_ = false;
    bool effacementEnAttente_ = false;

    std::chrono::steady_clock::time_point debutDefaut_;
};
