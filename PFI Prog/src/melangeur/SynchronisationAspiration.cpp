
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/SynchronisationAspiration.h"

// ============================================================
// RECEPTION DES ETATS MQTT DE L'ASPIRATEUR
// ============================================================

bool SynchronisationAspiration::recevoirEtat(
    const std::string& message)
{
    if (message == "PROCESSING")
    {
        etat_ = EtatAspiration::EN_COURS;

        cycleAttendu_ = true;

        return true;
    }

    if (message == "FINISHED")
    {
        // Ne pas accepter une ancienne fin de cycle
        // pendant l'attente du demarrage suivant.
        if (etat_ ==
                EtatAspiration::ATTENTE_DEMARRAGE ||
            (etat_ == EtatAspiration::INCONNU &&
             cycleAttendu_))
        {
            return false;
        }

        etat_ = EtatAspiration::DISPONIBLE;

        cycleAttendu_ = false;

        return true;
    }

    // Message invalide : bloquer le dosage.
    invalider();

    return false;
}

// ============================================================
// FIN D'UNE RECETTE
// ============================================================

bool SynchronisationAspiration::signalerRecetteTerminee()
{
    if (!autoriserDosage())
        return false;

    // Bloquer immediatement les nouvelles recettes,
    // avant de publier FINISHED sur MQTT.
    etat_ =
        EtatAspiration::ATTENTE_DEMARRAGE;

    cycleAttendu_ = true;

    return true;
}

// ============================================================
// AUTORISATION DU DOSAGE
// ============================================================

bool SynchronisationAspiration::autoriserDosage() const
{
    return
        etat_ == EtatAspiration::DISPONIBLE &&
        !cycleAttendu_;
}

bool SynchronisationAspiration::aspirationActive() const
{
    return
        etat_ == EtatAspiration::EN_COURS ||
        etat_ == EtatAspiration::ATTENTE_DEMARRAGE ||
        cycleAttendu_;
}

// ============================================================
// PERTE DE COMMUNICATION
// ============================================================

void SynchronisationAspiration::invalider()
{
    // Conserver l'information qu'un cycle
    // etait attendu avant la deconnexion.

    etat_ = EtatAspiration::INCONNU;
}

// ============================================================
// INFORMATIONS POUR LE TABLEAU DE BORD
// ============================================================

EtatAspiration
SynchronisationAspiration::obtenirEtat() const
{
    return etat_;
}

std::string
SynchronisationAspiration::obtenirDescription() const
{
    switch (etat_)
    {
        case EtatAspiration::INCONNU:
            return "INCONNU";

        case EtatAspiration::DISPONIBLE:
            return "DISPONIBLE";

        case EtatAspiration::ATTENTE_DEMARRAGE:
            return "ATTENTE DEMARRAGE";

        case EtatAspiration::EN_COURS:
            return "ASPIRATION EN COURS";
    }

    return "INCONNU";
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
