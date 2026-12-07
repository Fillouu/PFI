
#include "balance/GestionAlarmeBalance.h"

namespace
{
    constexpr auto DELAI_ALARME =
        std::chrono::seconds(3);
}

GestionAlarmeBalance::GestionAlarmeBalance(
    ClientMqtt& mqtt)
    : mqtt_(mqtt)
{
}

void GestionAlarmeBalance::recevoirMessage(
    const std::string& topic,
    const std::string& message)
{
    if (topic == TOPIC && message == "ACK")
    {
        ackRecu_.store(true);
    }
}

void GestionAlarmeBalance::actualiser(
    bool communicationValide)
{
    const auto maintenant =
        std::chrono::steady_clock::now();

    // Traitement de la reconnaissance.
    if (ackRecu_.exchange(false))
    {
        if (alarmeActive_)
        {
            alarmeActive_ = false;

            defautReconnu_ = defautEnCours_;

            publicationEnAttente_ = false;
            effacementEnAttente_ = true;
        }
    }

    // Detection de la perte de communication.
    if (!communicationValide)
    {
        if (!defautEnCours_)
        {
            defautEnCours_ = true;
            defautReconnu_ = false;

            debutDefaut_ = maintenant;
        }

        // Generer une alarme apres trois secondes.
        if (!alarmeActive_ &&
            !defautReconnu_ &&
            maintenant - debutDefaut_ >= DELAI_ALARME)
        {
            alarmeActive_ = true;

            publicationEnAttente_ = true;
            effacementEnAttente_ = false;
        }
    }
    else
    {
        // Le retour de la communication ne remplace pas
        // la reconnaissance de l'alarme par l'operateur.
        defautEnCours_ = false;
        defautReconnu_ = false;
    }

    if (!mqtt_.estConnecte())
        return;

    // Effacer le message retenu apres un ACK.
    if (effacementEnAttente_)
    {
        if (mqtt_.publier(TOPIC, "", true))
        {
            effacementEnAttente_ = false;
        }
    }

    // Publier l'alarme avec retain.
    if (publicationEnAttente_ && alarmeActive_)
    {
        if (mqtt_.publier(TOPIC, "ON", true))
        {
            publicationEnAttente_ = false;
        }
    }
}

void GestionAlarmeBalance::reinitialiserPublication()
{
    if (alarmeActive_)
    {
        publicationEnAttente_ = true;
    }
}

bool GestionAlarmeBalance::alarmeActive() const
{
    return alarmeActive_;
}
