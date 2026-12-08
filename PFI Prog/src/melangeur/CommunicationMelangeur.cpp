
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/CommunicationMelangeur.h"

#include <utility>

namespace
{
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

        "RAM/ASPIRATEUR/ETATS/SEQUENCE",

        "RAM/ALARMES/ETATS/ALR_CNX_BAL"
    };

    constexpr const char* TOPICS_MOTEURS[] =
    {
        "RAM/MELANGEUR/ETATS/MOTA",
        "RAM/MELANGEUR/ETATS/MOTB",
        "RAM/MELANGEUR/ETATS/MOTC"
    };

    constexpr const char* TOPIC_RECETTE =
        "RAM/MELANGEUR/ETATS/RECETTESTATUT";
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

    // Proteger le programme contre une
    // accumulation excessive de messages.
    if (messages_.size() >= MAX_MESSAGES ||
        message.size() > 256)
    {
        debordement_ = true;

        return;
    }

    messages_.push(
        MessageMelangeur{topic, message}
    );
}

// ============================================================
// LECTURE DES MESSAGES PAR LA BOUCLE PRINCIPALE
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

bool CommunicationMelangeur::debordementMessages()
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

    // Ne jamais publier des etats inventes
    // lorsque la communication serie est invalide.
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
// REINITIALISATION APRES RECONNEXION
// ============================================================

void CommunicationMelangeur::reinitialiserPublications()
{
    derniersEtats_.fill("");

    dernierStatut_.clear();
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
