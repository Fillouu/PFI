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
    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    for (int i = 0; i < 4; ++i)
    {
        if (topic == topicsAlarmes[i] && message == "ACK") { ackAlarmes[i].store(true); return; }
        if (topic == topicsTemps[i]) {
            if (!message.empty() && message.size() <= 6 && message.find_first_not_of("0123456789") == std::string::npos)
                tempsAlarmes[i].store(std::stoi(message));
            return;
        }
    }
    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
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

void publierMesures(PublicationPanneau& publierEtat, const PanelReading& lecture,
                   const ControlePanneau& controle, bool pompeAppliquee)
{
    if (!publierEtat(TopicsMqtt::VALVE_GB,
        std::to_string(limiter( static_cast<int>(std::lround(lecture.ouvertureValve[1])), 0, 100))) || !publierEtat(TopicsMqtt::VALVE_PB,
        std::to_string(limiter(static_cast<int>(std::lround(lecture.ouvertureValve[2])), 0, 100))) || !publierEtat(TopicsMqtt::POMPE, pompeAppliquee ? "on" : "off"))
    {
        std::cerr << "Publication des actionneurs impossible.\n";
    }


    // Publication des consignes de niveau
    if (!publierEtat(TopicsMqtt::CONS_NIV_GB,
            std::to_string(controle.obtenirConsigneGB())))
    {
        std::cerr << "Erreur publication consigne GB" << std::endl;
    }

    if (!publierEtat(TopicsMqtt::CONS_NIV_PB,
            std::to_string(controle.obtenirConsignePB())))
    {
        std::cerr << "Erreur publication consigne PB" << std::endl;
    }

    // Publication des niveaux mesures
    int niveauGB = static_cast<int>(
        std::lround(lecture.niveauGrosBassin)
    );

    int niveauPB = static_cast<int>(
        std::lround(lecture.niveauPetitBassin)
    );

    // Limiter les valeurs MQTT entre 0 et 100 %
    niveauGB = limiter(niveauGB, 0, 100);
    niveauPB = limiter(niveauPB, 0, 100);

    if (!publierEtat(TopicsMqtt::NIV_GB,std::to_string(niveauGB)))
    {
        std::cerr << "Erreur publication niveau GB" << std::endl;
    }

    if (!publierEtat(TopicsMqtt::NIV_PB,std::to_string(niveauPB)))
    {
        std::cerr << "Erreur publication niveau PB" << std::endl;
    }

    // Publication de la temperature du petit bassin
    int temperaturePB = static_cast<int>(std::lround(lecture.temperaturePetitBassin));

    if (!publierEtat(TopicsMqtt::TMP_PB,std::to_string(temperaturePB)))
    {
        std::cerr << "Erreur publication temperature PB" << std::endl;
    }

}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA