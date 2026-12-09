
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>
#include <array>
#include <queue>
#include <mutex>
#include <cstddef>
#include <chrono>

#include "commun/ClientMqtt.h"
#include "melangeur/EtatMelangeur.h"
#include "melangeur/MesuresDosage.h"

struct MessageMelangeur
{
    std::string topic;
    std::string contenu;

    MesuresDosage::Horloge::time_point
        reception{};
};

class CommunicationMelangeur
{
public:
    explicit CommunicationMelangeur(
        ClientMqtt& mqtt
    );

    bool initialiser();

    bool abonner();

    bool obtenirMessage(
        MessageMelangeur& message
    );

    bool debordementMessages() const;

    void viderMessages();

    bool publierEtat(
        const EtatMelangeur& etat
    );

    bool publierStatutRecette(
        const std::string& statut
    );

    void reinitialiserPublications();

    static bool decoderMesure(
        const MessageMelangeur& message,
        MesuresDosage& mesures
    );

private:
    static void reception(
        const std::string& topic,
        const std::string& message
    );

    static constexpr std::size_t
        MAX_MESSAGES = 256;

    static std::queue<MessageMelangeur>
        messages_;

    static std::mutex mutexMessages_;

    static bool debordement_;

    ClientMqtt& mqtt_;

    std::array<std::string, 3>
        derniersEtats_{};

    std::string dernierStatut_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
