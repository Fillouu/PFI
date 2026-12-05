// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/GestionAlarmePowerMeter.h"

namespace
{
    constexpr const char* TOPIC_ALARME =
        "RAM/ALARMES/ETATS/ALR_CNX_POW";

    constexpr auto DELAI_GENERATION =
        std::chrono::seconds(3);
}

GestionAlarmePowerMeter::GestionAlarmePowerMeter(
    ClientMqtt& client)
    : mqtt(client)
{
}

bool GestionAlarmePowerMeter::estActive() const
{
    return alarmeActive;
}

void GestionAlarmePowerMeter::reinitialiserPublication()
{
    alarmePubliee = false;
}

void GestionAlarmePowerMeter::recevoirMessage(
    const std::string& topic,
    const std::string& message)
{
    if (topic == TOPIC_ALARME && message == "ACK")
    {
        reconnaissanceRecue.store(true);
    }
}

void GestionAlarmePowerMeter::actualiser(
    bool communicationValide)
{
    const auto maintenant =
        std::chrono::steady_clock::now();

    // Traitement de la reconnaissance.
    if (reconnaissanceRecue.exchange(false))
    {
        if (alarmeActive)
        {
            alarmeActive = false;
            alarmePubliee = false;
            effacementEnAttente = true;
        }
    }

    // Detection de la perte de communication.
    if (!communicationValide)
    {
        if (!defautEnCours)
        {
            debutDefaut = maintenant;
            defautEnCours = true;
        }

        if (!defautPresent &&
            maintenant - debutDefaut >= DELAI_GENERATION)
        {
            defautPresent = true;
            alarmeActive = true;
            alarmePubliee = false;
        }
    }
    else
    {
        defautEnCours = false;
        defautPresent = false;
    }

    // Conserver les demandes si MQTT est indisponible.
    if (!mqtt.estConnecte())
    {
        alarmePubliee = false;
        return;
    }

    // Effacement du message retained apres ACK.
    if (effacementEnAttente)
    {
        if (!mqtt.publier(TOPIC_ALARME, "", true))
        {
            return;
        }

        effacementEnAttente = false;
    }

    // Publication de l'alarme.
    if (alarmeActive && !alarmePubliee)
    {
        if (mqtt.publier(TOPIC_ALARME, "ON", true))
        {
            alarmePubliee = true;
        }
    }
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA