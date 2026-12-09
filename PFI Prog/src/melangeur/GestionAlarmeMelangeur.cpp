
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/GestionAlarmeMelangeur.h"

namespace
{
    constexpr auto DELAI_CONNEXION =
        std::chrono::milliseconds(3000);

    constexpr auto DELAI_IMMEDIAT =
        std::chrono::milliseconds(0);
}

// ============================================================
// INITIALISATION
// ============================================================

GestionAlarmeMelangeur::GestionAlarmeMelangeur(
    ClientMqtt& mqtt)
    : mqtt_(mqtt)
{
}

// ============================================================
// ACTUALISATION DES ALARMES
// ============================================================

void GestionAlarmeMelangeur::actualiser(
    bool communicationSerieValide,
    bool defautDosage,
    bool defautSynchronisation)
{
    const auto maintenant =
        Horloge::now();

    actualiserAlarme(
        0,
        !communicationSerieValide,
        DELAI_CONNEXION,
        maintenant
    );

    actualiserAlarme(
        1,
        defautDosage,
        DELAI_IMMEDIAT,
        maintenant
    );

    actualiserAlarme(
        2,
        defautSynchronisation,
        DELAI_IMMEDIAT,
        maintenant
    );

    publierAlarmes();
}

// ============================================================
// TRAITEMENT INDIVIDUEL D'UNE ALARME
// ============================================================

void GestionAlarmeMelangeur::actualiserAlarme(
    std::size_t index,
    bool defaut,
    std::chrono::milliseconds delai,
    Horloge::time_point maintenant)
{
    EtatAlarme& alarme = alarmes_[index];

    if (defaut)
    {
        if (!alarme.defaut)
        {
            alarme.defaut = true;

            alarme.reconnue = false;

            alarme.debutDefaut = maintenant;
        }

        // Ne pas generer continuellement
        // la meme alarme apres reconnaissance.

        if (!alarme.active &&
            !alarme.reconnue &&
            maintenant - alarme.debutDefaut
                >= delai)
        {
            alarme.active = true;

            alarme.publicationEnAttente = true;

            alarme.effacementEnAttente = false;
        }
    }
    else
    {
        // Le defaut physique a disparu.
        // Une alarme non reconnue demeure active.

        alarme.defaut = false;

        alarme.reconnue = false;
    }
}

// ============================================================
// RECONNAISSANCE DES ALARMES
// ============================================================

void GestionAlarmeMelangeur::recevoirMessage(
    const std::string& topic,
    const std::string& message)
{
    if (message != "ACK")
        return;

    for (std::size_t i = 0; i < alarmes_.size(); ++i)
    {
        if (topic != TOPICS[i])
            continue;

        EtatAlarme& alarme = alarmes_[i];

        if (alarme.active)
        {
            alarme.active = false;

            alarme.reconnue = alarme.defaut;

            alarme.publicationEnAttente = false;

            alarme.effacementEnAttente = true;
        }

        return;
    }
}

// ============================================================
// PUBLICATION MQTT
// ============================================================

void GestionAlarmeMelangeur::publierAlarmes()
{
    if (!mqtt_.estConnecte())
        return;

    for (std::size_t i = 0; i < alarmes_.size(); ++i)
    {
        EtatAlarme& alarme = alarmes_[i];

        // Effacer le message retained apres ACK.

        if (alarme.effacementEnAttente)
        {
            if (mqtt_.publier(
                    TOPICS[i],
                    "",
                    true))
            {
                alarme.effacementEnAttente = false;
            }
        }

        // Publier l'apparition d'une alarme.

        if (alarme.active &&
            alarme.publicationEnAttente)
        {
            if (mqtt_.publier(
                    TOPICS[i],
                    "ON",
                    true))
            {
                alarme.publicationEnAttente = false;
            }
        }
    }
}

// ============================================================
// RECONNEXION MQTT
// ============================================================

void GestionAlarmeMelangeur::reinitialiserPublication()
{
    for (auto& alarme : alarmes_)
    {
        if (alarme.active)
        {
            alarme.publicationEnAttente = true;
        }
    }
}

// ============================================================
// ETATS DES ALARMES
// ============================================================

bool GestionAlarmeMelangeur::alarmeActive(
    AlarmeMelangeur alarme) const
{
    const auto index =
        static_cast<std::size_t>(alarme);

    if (index >= alarmes_.size())
        return false;

    return alarmes_[index].active;
}

bool GestionAlarmeMelangeur::defautActif(
    AlarmeMelangeur alarme) const
{
    const auto index =
        static_cast<std::size_t>(alarme);

    if (index >= alarmes_.size())
        return false;

    return alarmes_[index].defaut;
}

bool GestionAlarmeMelangeur::alarmesActives() const
{
    for (const auto& alarme : alarmes_)
    {
        if (alarme.active)
            return true;
    }

    return false;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
