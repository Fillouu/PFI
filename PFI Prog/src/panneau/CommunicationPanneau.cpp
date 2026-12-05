// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/CommunicationPanneau.h"
#include "panneau/DemandesPanneau.h"
#include "commun/TopicsMqtt.h"
#include <iostream>
#include <cmath>

void traiterCommandeMqtt(
    const std::string& topic,
    const std::string& message)
{
    for (int i = 0; i < 4; ++i)
    {
        if (topic == topicsAlarmes[i] && message == "ACK") { ackAlarmes[i].store(true); return; }
        if (topic == topicsTemps[i]) {
            if (!message.empty() && message.size() <= 6 && message.find_first_not_of("0123456789") == std::string::npos)
                tempsAlarmes[i].store(std::stoi(message));
            return;
        }
    }

    if (topic == TopicsMqtt::CMD_MODE)
    {
        if (message == "manuel")
        {
            demandeMode.store(0);
            std::cout << "\nCommande recue : manuel"
                      << std::endl;
        }
        else if (message == "auto")
        {
            demandeMode.store(1);
            std::cout << "\nCommande recue : auto"
                      << std::endl;
        }
        else
        {
            std::cerr << "\nMode MQTT invalide : "
                      << message << std::endl;
        }

        return;
    }

    int valeur = 0;

    // Consigne de temperature du petit bassin.
    if (topic == TopicsMqtt::CMD_TMP_PB)
    {
        if (convertirConsigne(message, valeur) &&
            valeur >= 5 && valeur <= 50)
        {
            demandeConsigneTemperature.store(valeur);
        }
        else
        {
            std::cerr
                << "Consigne temperature MQTT invalide.\n";
        }

        return;
    }

    // Commandes des valves proportionnelles EC/EF.
    if (topic == TopicsMqtt::CMD_VALVE_EC ||
        topic == TopicsMqtt::CMD_VALVE_EF)
    {
        if (convertirConsigne(message, valeur))
        {
            if (topic == TopicsMqtt::CMD_VALVE_EC)
                demandeValveManuelleEC.store(valeur);
            else
                demandeValveManuelleEF.store(valeur);
        }
        else
        {
            std::cerr
                << "Commande valve EC/EF invalide.\n";
        }

        return;
    }

    // Commandes des arrivees d'eau EC/EF.
    if (topic == TopicsMqtt::CMD_VALVE_EEC ||
        topic == TopicsMqtt::CMD_VALVE_EEF)
    {
        int commande = -1;

        if (message == "on")
            commande = 1;
        else if (message == "off")
            commande = 0;

        if (commande == -1)
        {
            std::cerr
                << "Commande arrivee EC/EF invalide.\n";

            return;
        }

        if (topic == TopicsMqtt::CMD_VALVE_EEC)
            demandeArriveeEC.store(commande);
        else
            demandeArriveeEF.store(commande);

        return;
    }

    if (topic == "RAM/ALARMES/CMD/NIVLHGB" ||
        topic == "RAM/ALARMES/CMD/NIVLHPB")
    {
        if (convertirConsigne(message, valeur))
        {
            if (topic == "RAM/ALARMES/CMD/NIVLHGB")
                demandeSeuilAlarmeGB.store(valeur);
            else
                demandeSeuilAlarmePB.store(valeur);
        }
        return;
    }

    if (topic == TopicsMqtt::CMD_NIV_GB)
    {
        if (convertirConsigne(message, valeur))
        {
            demandeConsigneGB.store(valeur);
        }
        else
        {
            std::cerr << "\nConsigne GB invalide"
                      << std::endl;
        }
    }
    else if (topic == TopicsMqtt::CMD_NIV_PB)
    {
        if (convertirConsigne(message, valeur))
        {
            demandeConsignePB.store(valeur);
        }
        else
        {
            std::cerr << "\nConsigne PB invalide"
                      << std::endl;
        }
    }

    if (topic == TopicsMqtt::CMD_VALVE_GB)
    {
        if (convertirConsigne(message, valeur))
        {
            demandeValveManuelleGB.store(valeur);
            std::cout << "\nCommande valve GB : "
                      << valeur << " %" << std::endl;
        }
        else
        {
            std::cerr << "\nCommande manuelle GB invalide"
                      << std::endl;
        }
    }
    else if (topic == TopicsMqtt::CMD_VALVE_PB)
    {
        if (convertirConsigne(message, valeur))
        {
            demandeValveManuellePB.store(valeur);
            std::cout << "\nCommande valve PB : "
                      << valeur << " %" << std::endl;
        }
        else
        {
            std::cerr << "\nCommande manuelle PB invalide"
                      << std::endl;
        }
    }
    else if (topic == TopicsMqtt::CMD_POMPE)
    {
        if (message == "on" || message == "1")
        {
            demandePompeManuelle.store(1);
        }
        else if (message == "off" || message == "0")
        {
            demandePompeManuelle.store(0);
        }
        else
        {
            std::cerr << "\nCommande pompe invalide"
                      << std::endl;
        }
    }
}


bool PublicationPanneau::operator()(const std::string& topic, const std::string& valeur)
{
    const auto it = derniersEtats.find(topic);
    if (it != derniersEtats.end() && it->second == valeur) return true;
    if (!mqtt.publier(topic, valeur, true)) return false;
    derniersEtats[topic] = valeur;
    return true;
}

namespace
{
    template <typename T>
    T limiter(T valeur, T minimum, T maximum)
    {
        if (valeur < minimum)
            return minimum;

        if (valeur > maximum)
            return maximum;

        return valeur;
    }

}


void publierMesures(
    PublicationPanneau& publierEtat,
    const PanelReading& lecture,
    const ControlePanneau& controle,
    bool pompeAppliquee,
    int arriveeEC,
    int arriveeEF)
{
    // Publication des quatre valves proportionnelles.
    const char* topicsValves[] =
    {
        TopicsMqtt::VALVE_EC,
        TopicsMqtt::VALVE_GB,
        TopicsMqtt::VALVE_PB,
        TopicsMqtt::VALVE_EF
    };

    for (int i = 0; i < 4; ++i)
    {
        const double ouverture =
            lecture.ouvertureValve[i];

        if (std::isfinite(ouverture) &&
            ouverture >= 0.0 &&
            ouverture <= 100.0)
        {
            const int valeur =
                static_cast<int>(std::lround(ouverture));

            if (!publierEtat(
                    topicsValves[i],
                    std::to_string(valeur)))
            {
                std::cerr
                    << "Erreur publication valve.\n";
            }
        }
        else if (i == 0 || i == 3)
        {
            if (!publierEtat(topicsValves[i], ""))
            {
                std::cerr
                    << "Erreur effacement etat valve EC/EF.\n";
            }
        }
    }

    // Dernieres commandes acceptees des arrivees.
    if (arriveeEC == 0 || arriveeEC == 1)
    {
        if (!publierEtat(
                TopicsMqtt::VALVE_EEC,
                arriveeEC == 1 ? "on" : "off"))
        {
            std::cerr
                << "Erreur publication arrivee EC.\n";
        }
    }
    else
    {
        if (!publierEtat(TopicsMqtt::VALVE_EEC, ""))
        {
            std::cerr
                << "Erreur effacement etat arrivee EC.\n";
        }
    }

    if (arriveeEF == 0 || arriveeEF == 1)
    {
        if (!publierEtat(
                TopicsMqtt::VALVE_EEF,
                arriveeEF == 1 ? "on" : "off"))
        {
            std::cerr
                << "Erreur publication arrivee EF.\n";
        }
    }
    else
    {
        if (!publierEtat(TopicsMqtt::VALVE_EEF, ""))
        {
            std::cerr
                << "Erreur effacement etat arrivee EF.\n";
        }
    }

    // Publication de la pompe.
    if (!publierEtat(
            TopicsMqtt::POMPE,
            pompeAppliquee ? "on" : "off"))
    {
        std::cerr
            << "Erreur publication pompe.\n";
    }

    // Publication du mode.
    if (!publierEtat(
            TopicsMqtt::MODE,
            controle.obtenirMode()))
    {
        std::cerr
            << "Erreur publication mode.\n";
    }

    // Publication des consignes de niveau.
    if (!publierEtat(
            TopicsMqtt::CONS_NIV_GB,
            std::to_string(
                controle.obtenirConsigneGB())))
    {
        std::cerr
            << "Erreur publication consigne GB.\n";
    }

    if (!publierEtat(
            TopicsMqtt::CONS_NIV_PB,
            std::to_string(
                controle.obtenirConsignePB())))
    {
        std::cerr
            << "Erreur publication consigne PB.\n";
    }

    // Publication de la consigne de temperature PB.
    if (!publierEtat(
            TopicsMqtt::CONS_TMP_PB,
            std::to_string(
                controle.obtenirConsigneTemperature())))
    {
        std::cerr
            << "Erreur publication consigne temperature PB.\n";
    }

    // Publication du niveau GB.
    if (std::isfinite(lecture.niveauGrosBassin) &&
        lecture.niveauGrosBassin >= 0.0 &&
        lecture.niveauGrosBassin <= 100.0)
    {
        const int niveauGB = static_cast<int>(
            std::lround(lecture.niveauGrosBassin)
        );

        if (!publierEtat(
                TopicsMqtt::NIV_GB,
                std::to_string(niveauGB)))
        {
            std::cerr
                << "Erreur publication niveau GB.\n";
        }
    }

    // Publication du niveau PB.
    if (std::isfinite(lecture.niveauPetitBassin) &&
        lecture.niveauPetitBassin >= 0.0 &&
        lecture.niveauPetitBassin <= 100.0)
    {
        const int niveauPB = static_cast<int>(
            std::lround(lecture.niveauPetitBassin)
        );

        if (!publierEtat(
                TopicsMqtt::NIV_PB,
                std::to_string(niveauPB)))
        {
            std::cerr
                << "Erreur publication niveau PB.\n";
        }
    }

    // Publication de la temperature mesuree.
    if (std::isfinite(lecture.temperaturePetitBassin) &&
        lecture.temperaturePetitBassin >= 0.0 &&
        lecture.temperaturePetitBassin <= 100.0)
    {
        const int temperaturePB = static_cast<int>(
            std::lround(
                lecture.temperaturePetitBassin)
        );

        if (!publierEtat(
                TopicsMqtt::TMP_PB,
                std::to_string(temperaturePB)))
        {
            std::cerr
                << "Erreur publication temperature PB.\n";
        }
    }
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA