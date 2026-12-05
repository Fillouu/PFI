// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/CommunicationPowerMeter.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <locale>

namespace
{
    constexpr std::array<const char*, 8> TOPICS = {
        "RAM/POWERMETER/ETATS/VAN",
        "RAM/POWERMETER/ETATS/VBN",
        "RAM/POWERMETER/ETATS/VAB",
        "RAM/POWERMETER/ETATS/IA",
        "RAM/POWERMETER/ETATS/IB",
        "RAM/POWERMETER/ETATS/KW",
        "RAM/POWERMETER/ETATS/FP",
        "RAM/POWERMETER/ETATS/KWH"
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

CommunicationPowerMeter::CommunicationPowerMeter(
    ClientMqtt& client)
    : mqtt(client)
{
}

void CommunicationPowerMeter::reinitialiser()
{
    valeursPubliees.fill(false);
}

bool CommunicationPowerMeter::publierMesures(
    const MesuresPowerMeter& mesures)
{
    if (!mqtt.estConnecte())
    {
        reinitialiser();

        return false;
    }

    if (!mesures.valide)
    {
        return false;
    }

    const std::array<double, 8> valeurs = {
        mesures.van,
        mesures.vbn,
        mesures.vab,
        mesures.ia,
        mesures.ib,
        mesures.kw * 1000.0,
        mesures.fp * 100.0,
        mesures.kwh * 1000.0
    };

    // Verification de toutes les mesures.
    for (const double valeur : valeurs)
    {
        if (!std::isfinite(valeur))
        {
            return false;
        }
    }

    bool succes = true;

    for (std::size_t i = 0; i < valeurs.size(); ++i)
    {
        const std::string message =
            convertirValeur(valeurs[i]);

        // Publier uniquement les nouvelles valeurs.
        if (!valeursPubliees[i] ||
            message != dernieresValeurs[i])
        {
            if (mqtt.publier(TOPICS[i], message))
            {
                dernieresValeurs[i] = message;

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

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA