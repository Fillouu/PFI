
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/LecteurMelangeur.h"

namespace
{
    constexpr int BAUDS = 9600;

    constexpr int DELAI_REPONSE_MS = 200;

    constexpr std::size_t TAILLE_REPONSE = 32;
}

// ============================================================
// CONNEXION SERIE
// ============================================================

bool LecteurMelangeur::connecter(
    const std::string& port)
{
    deconnecter();

    if (!portSerie_.open(
            port.c_str(),
            BAUDS,
            'N',
            8))
    {
        erreur_ = portSerie_.lastError();

        return false;
    }

    erreur_.clear();

    return true;
}

void LecteurMelangeur::deconnecter()
{
    portSerie_.close();
}

bool LecteurMelangeur::estConnecte() const
{
    return portSerie_.isOpen();
}

std::string LecteurMelangeur::obtenirErreur() const
{
    return erreur_;
}

// ============================================================
// ECHANGE AVEC ARDUINO
// ============================================================

bool LecteurMelangeur::echanger(
    const std::string& commande,
    std::string& reponse)
{
    reponse.clear();

    if (!portSerie_.isOpen())
    {
        erreur_ = "Port serie non ouvert";

        return false;
    }

    // Supprimer les anciennes donnees.
    if (!portSerie_.flushInput())
    {
        erreur_ = portSerie_.lastError();

        return false;
    }

    // Envoyer la commande sans ajouter de CR.
    if (!portSerie_.write(
            commande.data(),
            commande.size()))
    {
        erreur_ = portSerie_.lastError();

        return false;
    }

    char tampon[TAILLE_REPONSE]{};

    // Lire jusqu'au caractere '>'.
    const int nombreOctets =
        portSerie_.readUntil(
            tampon,
            sizeof tampon,
            '>',
            DELAI_REPONSE_MS
        );

    if (nombreOctets < 0)
    {
        erreur_ = portSerie_.lastError();

        return false;
    }

    if (nombreOctets == 0)
    {
        erreur_ =
            "Arduino : aucune reponse a " +
            commande;

        return false;
    }

    reponse.assign(
        tampon,
        static_cast<std::size_t>(nombreOctets)
    );

    // readUntil ne conserve pas le terminateur.
    reponse += '>';

    if (reponse.front() != '<')
    {
        erreur_ =
            "Trame Arduino invalide : " +
            reponse;

        return false;
    }

    erreur_.clear();

    return true;
}

// ============================================================
// DECODAGE DE L'ETAT DES MOTEURS
// ============================================================

bool LecteurMelangeur::decoderEtat(
    const std::string& trame,
    EtatMelangeur& etat)
{
    etat = EtatMelangeur{};

    // Format attendu : <MExyz>
    if (trame.size() != 7)
        return false;

    if (trame[0] != '<' ||
        trame[1] != 'M' ||
        trame[2] != 'E' ||
        trame[6] != '>')
    {
        return false;
    }

    for (std::size_t i = 0; i < 3; ++i)
    {
        const char valeur = trame[3 + i];

        if (valeur != 'M' && valeur != 'A')
        {
            etat = EtatMelangeur{};

            return false;
        }

        etat.moteurs[i] = (valeur == 'M');
    }

    etat.valide = true;

    return true;
}

bool LecteurMelangeur::lireEtat(
    EtatMelangeur& etat)
{
    etat = EtatMelangeur{};

    std::string reponse;

    if (!echanger("<ME>", reponse))
        return false;

    if (!decoderEtat(reponse, etat))
    {
        erreur_ =
            "Etat Arduino invalide : " +
            reponse;

        return false;
    }

    erreur_.clear();

    return true;
}

// ============================================================
// COMMANDE INDIVIDUELLE DES MOTEURS
// ============================================================

bool LecteurMelangeur::commanderMoteur(
    Moteur moteur,
    bool marche)
{
    char identifiant;

    switch (moteur)
    {
        case Moteur::A:
            identifiant = 'A';
            break;

        case Moteur::B:
            identifiant = 'B';
            break;

        case Moteur::C:
            identifiant = 'C';
            break;

        default:
            erreur_ = "Moteur inconnu";

            return false;
    }

    std::string commande =
        marche ? "<MM" : "<MA";

    commande += identifiant;
    commande += '>';

    std::string reponse;

    if (!echanger(commande, reponse))
        return false;

    // Arduino doit retourner un echo exact.
    if (reponse != commande)
    {
        erreur_ =
            "Echo incorrect : attendu " +
            commande +
            ", recu " +
            reponse;

        return false;
    }

    erreur_.clear();

    return true;
}

// ============================================================
// ARRET DE TOUS LES MOTEURS
// ============================================================

bool LecteurMelangeur::arreterTousMoteurs()
{
    bool succes = true;

    std::string erreurs;

    // Tenter les trois arrets, meme si l'un echoue.
    for (const Moteur moteur :
         {Moteur::A, Moteur::B, Moteur::C})
    {
        if (!commanderMoteur(moteur, false))
        {
            succes = false;

            if (!erreurs.empty())
                erreurs += " | ";

            erreurs += erreur_;
        }
    }

    // Verifier l'etat retourne par Arduino.
    EtatMelangeur etat;

    if (!lireEtat(etat))
    {
        succes = false;

        if (!erreurs.empty())
            erreurs += " | ";

        erreurs += erreur_;
    }
    else if (etat.moteurs[0] ||
             etat.moteurs[1] ||
             etat.moteurs[2])
    {
        succes = false;

        if (!erreurs.empty())
            erreurs += " | ";

        erreurs += "Un moteur est encore actif";
    }

    if (!succes)
    {
        erreur_ = erreurs;

        return false;
    }

    erreur_.clear();

    return true;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
