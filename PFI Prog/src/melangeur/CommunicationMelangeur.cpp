
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/CommunicationMelangeur.h"

#include <utility>
#include <sstream>
#include <locale>
#include <cmath>

namespace
{
    constexpr const char* TOPIC_MESURE =
        "RAM/BALANCE/ETATS/MESURE";

    constexpr const char* ABONNEMENTS[] =
    {
        "RAM/MELANGEUR/CMD/MODE",
        "RAM/MELANGEUR/CMD/MOTA",
        "RAM/MELANGEUR/CMD/MOTB",
        "RAM/MELANGEUR/CMD/MOTC",
        "RAM/MELANGEUR/CMD/RECETTE",
        "RAM/MELANGEUR/CMD/RECETTEGO",

        "RAM/BALANCE/ETATS/POIDS",
        "RAM/BALANCE/ETATS/TARE",
        "RAM/BALANCE/ETATS/UNITE",
        TOPIC_MESURE,

        "RAM/ASPIRATEUR/ETATS/SEQUENCE",

        "RAM/ALARMES/ETATS/ALR_CNX_BAL",

        "RAM/ALARMES/ETATS/ALR_CNX_MEL",
        "RAM/ALARMES/ETATS/ALR_DOSAGE_MEL",
        "RAM/ALARMES/ETATS/ALR_SYNC_MEL"
    };

    constexpr const char* TOPICS_MOTEURS[] =
    {
        "RAM/MELANGEUR/ETATS/MOTA",
        "RAM/MELANGEUR/ETATS/MOTB",
        "RAM/MELANGEUR/ETATS/MOTC"
    };

    constexpr const char* TOPIC_RECETTE =
        "RAM/MELANGEUR/ETATS/RECETTESTATUT";

    bool convertirNombre(
        const std::string& texte,
        double& valeur)
    {
        if (texte.empty())
            return false;

        std::istringstream flux(texte);

        flux.imbue(std::locale::classic());

        flux >> std::noskipws >> valeur;

        return
            !flux.fail() &&
            flux.eof() &&
            std::isfinite(valeur);
    }
}

// ============================================================
// VARIABLES PARTAGEES ENTRE LES THREADS
// ============================================================

std::queue<MessageMelangeur>
    CommunicationMelangeur::messages_;

std::mutex
    CommunicationMelangeur::mutexMessages_;

bool CommunicationMelangeur::debordement_ =
    false;

// ============================================================
// INITIALISATION
// ============================================================

CommunicationMelangeur::CommunicationMelangeur(
    ClientMqtt& mqtt)
    : mqtt_(mqtt)
{
}

bool CommunicationMelangeur::initialiser()
{
    viderMessages();

    reinitialiserPublications();

    mqtt_.definirGestionnaire(reception);

    return abonner();
}

bool CommunicationMelangeur::abonner()
{
    if (!mqtt_.estConnecte())
        return false;

    bool succes = true;

    for (const char* topic : ABONNEMENTS)
    {
        if (!mqtt_.abonner(topic))
            succes = false;
    }

    return succes;
}

// ============================================================
// RECEPTION MQTT
// ============================================================

void CommunicationMelangeur::reception(
    const std::string& topic,
    const std::string& message)
{
    const auto instantReception =
        MesuresDosage::Horloge::now();

    bool topicAutorise = false;

    for (const char* abonnement : ABONNEMENTS)
    {
        if (topic == abonnement)
        {
            topicAutorise = true;
            break;
        }
    }

    if (!topicAutorise)
        return;

    std::lock_guard<std::mutex>
        verrou(mutexMessages_);

    if (messages_.size() >= MAX_MESSAGES ||
        message.size() > 256)
    {
        debordement_ = true;

        return;
    }

    messages_.push(
        MessageMelangeur{
            topic,
            message,
            instantReception
        }
    );
}

// ============================================================
// LECTURE DES MESSAGES
// ============================================================

bool CommunicationMelangeur::obtenirMessage(
    MessageMelangeur& message)
{
    std::lock_guard<std::mutex>
        verrou(mutexMessages_);

    if (debordement_ || messages_.empty())
        return false;

    message = std::move(messages_.front());

    messages_.pop();

    return true;
}

bool CommunicationMelangeur::debordementMessages() const
{
    std::lock_guard<std::mutex>
        verrou(mutexMessages_);

    return debordement_;
}

void CommunicationMelangeur::viderMessages()
{
    std::lock_guard<std::mutex>
        verrou(mutexMessages_);

    while (!messages_.empty())
        messages_.pop();

    debordement_ = false;
}

// ============================================================
// DECODAGE DES MESURES DE LA BALANCE
// ============================================================

bool CommunicationMelangeur::decoderMesure(
    const MessageMelangeur& message,
    MesuresDosage& mesures)
{
    if (message.topic != TOPIC_MESURE)
        return false;

    // Une nouvelle mesure incorrecte ne doit pas
    // laisser une ancienne mesure utilisable.
    mesures.invalider();

    std::array<std::string, 4> champs;

    std::size_t debut = 0;

    for (std::size_t i = 0; i < 3; ++i)
    {
        const std::size_t position =
            message.contenu.find(';', debut);

        if (position == std::string::npos)
            return false;

        champs[i] =
            message.contenu.substr(
                debut,
                position - debut
            );

        debut = position + 1;
    }

    champs[3] =
        message.contenu.substr(debut);

    // Refuser tout champ supplementaire.
    if (champs[3].find(';') !=
        std::string::npos)
    {
        return false;
    }

    if (champs[0] != "kg" &&
        champs[0] != "lb")
    {
        return false;
    }

    double poids = 0.0;
    double tare = 0.0;

    if (!convertirNombre(champs[1], poids) ||
        !convertirNombre(champs[2], tare))
    {
        return false;
    }

    if (champs[3] != "0" &&
        champs[3] != "1")
    {
        return false;
    }

    // Message correctement decode,
    // mais mesure declaree invalide.
    if (champs[3] == "0")
    {
        return true;
    }

    return mesures.actualiser(
        poids,
        tare,
        champs[0],
        true,
        message.reception
    );
}

// ============================================================
// PUBLICATION DES ETATS DES MOTEURS
// ============================================================

bool CommunicationMelangeur::publierEtat(
    const EtatMelangeur& etat)
{
    if (!mqtt_.estConnecte())
    {
        reinitialiserPublications();

        return false;
    }

    if (!etat.valide)
    {
        derniersEtats_.fill("");

        return false;
    }

    bool succes = true;

    for (std::size_t i = 0; i < 3; ++i)
    {
        const std::string valeur =
            etat.moteurs[i] ? "on" : "off";

        if (valeur == derniersEtats_[i])
            continue;

        if (mqtt_.publier(
                TOPICS_MOTEURS[i],
                valeur,
                false))
        {
            derniersEtats_[i] = valeur;
        }
        else
        {
            succes = false;
        }
    }

    return succes;
}

// ============================================================
// PUBLICATION DU STATUT DE LA RECETTE
// ============================================================

bool CommunicationMelangeur::publierStatutRecette(
    const std::string& statut)
{
    if (statut != "PROCESSING" &&
        statut != "FINISHED")
    {
        return false;
    }

    if (!mqtt_.estConnecte())
    {
        dernierStatut_.clear();

        return false;
    }

    if (statut == dernierStatut_)
        return true;

    if (!mqtt_.publier(
            TOPIC_RECETTE,
            statut,
            false))
    {
        return false;
    }

    dernierStatut_ = statut;

    return true;
}

// ============================================================
// REINITIALISATION DES PUBLICATIONS
// ============================================================

void CommunicationMelangeur::reinitialiserPublications()
{
    derniersEtats_.fill("");

    dernierStatut_.clear();
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
