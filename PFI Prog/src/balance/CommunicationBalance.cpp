
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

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

    constexpr const char* TOPIC_MESURE =
        "RAM/BALANCE/ETATS/MESURE";

    std::string convertirValeur(double valeur)
    {
        std::ostringstream flux;

        flux.imbue(std::locale::classic());

        flux << std::fixed
             << std::setprecision(3)
             << valeur;

        return flux.str();
    }

    bool mesureValide(
        const MesuresBalance& mesures)
    {
        return
            mesures.valide &&
            !mesures.surcapacite &&
            std::isfinite(mesures.poids) &&
            std::isfinite(mesures.tare) &&
            (mesures.unite == "kg" ||
             mesures.unite == "lb");
    }
}

// ============================================================
// INITIALISATION
// ============================================================

CommunicationBalance::CommunicationBalance(
    ClientMqtt& client)
    : mqtt(client)
{
}

void CommunicationBalance::reinitialiser()
{
    valeursPubliees.fill(false);

    mesurePubliee = false;

    derniereValidite = false;
}

// ============================================================
// PUBLICATION DES TOPICS OFFICIELS
// ============================================================

bool CommunicationBalance::publierMesures(
    const MesuresBalance& mesures)
{
    if (!mqtt.estConnecte())
    {
        reinitialiser();

        return false;
    }

    if (!mesureValide(mesures))
    {
        valeursPubliees.fill(false);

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
            if (mqtt.publier(
                    TOPICS[i],
                    valeurs[i],
                    false))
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

// ============================================================
// PUBLICATION PERIODIQUE POUR LE MELANGEUR
// ============================================================

bool CommunicationBalance::publierMesurePeriodique(
    const MesuresBalance& mesures,
    bool communicationSerieValide)
{
    if (!mqtt.estConnecte())
    {
        reinitialiser();

        return false;
    }

    const auto maintenant = Horloge::now();

    const bool valide =
        communicationSerieValide &&
        mesureValide(mesures);

    // Publier immediatement :
    // - au demarrage ;
    // - apres reconnexion ;
    // - lors d'un changement de validite.
    //
    // Sinon, attendre la prochaine periode.

    if (mesurePubliee &&
        valide == derniereValidite &&
        maintenant - dernierePublicationMesure
            < PERIODE_MESURE)
    {
        return true;
    }

    std::string message;

    if (valide)
    {
        message =
            mesures.unite + ";" +
            convertirValeur(mesures.poids) + ";" +
            convertirValeur(mesures.tare) + ";1";
    }
    else
    {
        // Valeurs fictives accompagnees du
        // drapeau invalide. Ne pas les utiliser
        // comme des mesures reelles.

        message = "kg;0.000;0.000;0";
    }

    // Ne jamais conserver cette mesure
    // sur le broker MQTT.
    if (!mqtt.publier(
            TOPIC_MESURE,
            message,
            false))
    {
        return false;
    }

    mesurePubliee = true;

    derniereValidite = valide;

    dernierePublicationMesure = maintenant;

    return true;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
