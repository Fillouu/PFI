
#include "balance/CommunicationBalance.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <locale>

namespace
{
    constexpr std::array<const char*, 3> TOPICS = {
        "RAM/BALANCE/ETATS/POIDS",
        "RAM/BALANCE/ETATS/TARE",
        "RAM/BALANCE/ETATS/UNITE"
    };

    std::string convertirValeur(double valeur)
    {
        std::ostringstream flux;

        flux.imbue(std::locale::classic());

        flux << std::fixed
             << std::setprecision(3)
             << valeur;

        return flux.str();
    }
}

CommunicationBalance::CommunicationBalance(
    ClientMqtt& client)
    : mqtt(client)
{
}

void CommunicationBalance::reinitialiser()
{
    valeursPubliees.fill(false);
}

bool CommunicationBalance::publierMesures(
    const MesuresBalance& mesures)
{
    // Verifier la connexion MQTT.
    if (!mqtt.estConnecte())
    {
        reinitialiser();

        return false;
    }

    // Ne pas publier une mesure invalide.
    if (!mesures.valide || mesures.surcapacite)
    {
        reinitialiser();

        return false;
    }

    // Verification des valeurs numeriques.
    if (!std::isfinite(mesures.poids) ||
        !std::isfinite(mesures.tare))
    {
        return false;
    }

    // Verification de l'unite.
    if (mesures.unite != "kg" &&
        mesures.unite != "lb")
    {
        return false;
    }

    const std::array<std::string, 3> valeurs = {
        convertirValeur(mesures.poids),
        convertirValeur(mesures.tare),
        mesures.unite
    };

    bool succes = true;

    for (std::size_t i = 0; i < valeurs.size(); ++i)
    {
        // Publier uniquement les valeurs modifiees.
        if (!valeursPubliees[i] ||
            valeurs[i] != dernieresValeurs[i])
        {
            if (mqtt.publier(TOPICS[i], valeurs[i]))
            {
                dernieresValeurs[i] = valeurs[i];

                valeursPubliees[i] = true;
            }
            else
            {
                succes = false;
            }
        }
    }

    return succes;
}
