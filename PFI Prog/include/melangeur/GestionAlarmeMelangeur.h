
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>
#include <chrono>
#include <string>
#include <cstddef>

#include "commun/ClientMqtt.h"

enum class AlarmeMelangeur
{
    CONNEXION = 0,
    DOSAGE = 1,
    SYNCHRONISATION = 2
};

class GestionAlarmeMelangeur
{
public:
    explicit GestionAlarmeMelangeur(
        ClientMqtt& mqtt
    );

    void actualiser(
        bool communicationSerieValide,
        bool defautDosage,
        bool defautSynchronisation
    );

    void recevoirMessage(
        const std::string& topic,
        const std::string& message
    );

    void reinitialiserPublication();

    bool alarmeActive(
        AlarmeMelangeur alarme
    ) const;

    bool defautActif(
        AlarmeMelangeur alarme
    ) const;

    bool alarmesActives() const;

    inline static constexpr const char* TOPICS[3] =
    {
        "RAM/ALARMES/ETATS/ALR_CNX_MEL",
        "RAM/ALARMES/ETATS/ALR_DOSAGE_MEL",
        "RAM/ALARMES/ETATS/ALR_SYNC_MEL"
    };

private:
    using Horloge =
        std::chrono::steady_clock;

    struct EtatAlarme
    {
        bool defaut = false;

        bool active = false;

        bool reconnue = false;

        bool publicationEnAttente = false;

        bool effacementEnAttente = false;

        Horloge::time_point debutDefaut{};
    };

    void actualiserAlarme(
        std::size_t index,
        bool defaut,
        std::chrono::milliseconds delai,
        Horloge::time_point maintenant
    );

    void publierAlarmes();

    ClientMqtt& mqtt_;

    std::array<EtatAlarme, 3> alarmes_{};
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
