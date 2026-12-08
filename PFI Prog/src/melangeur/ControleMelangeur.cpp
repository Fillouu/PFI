
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/ControleMelangeur.h"

// ============================================================
// CONNEXION
// ============================================================

bool ControleMelangeur::connecter(
    const std::string& port)
{
    deconnecter();

    mode_ = ModeMelangeur::MANUEL;

    if (!lecteur_.connecter(port))
    {
        erreur_ = lecteur_.obtenirErreur();
        return false;
    }

    // Aucun moteur ne doit demarrer au lancement.
    if (!arreterTousMoteurs())
        return false;

    erreur_.clear();

    return true;
}

void ControleMelangeur::deconnecter()
{
    if (lecteur_.estConnecte())
    {
        arreterTousMoteurs();
        lecteur_.deconnecter();
    }

    etat_ = EtatMelangeur{};

    communicationValide_ = false;
}

bool ControleMelangeur::estConnecte() const
{
    return lecteur_.estConnecte();
}

bool ControleMelangeur::communicationValide() const
{
    return communicationValide_;
}

// ============================================================
// GESTION DES ERREURS
// ============================================================

bool ControleMelangeur::traiterErreur(
    const std::string& message)
{
    erreur_ = message;

    if (lecteur_.estConnecte())
    {
        // Tentative d'arret de tous les moteurs.
        if (!lecteur_.arreterTousMoteurs())
        {
            erreur_ +=
                " | Arret non confirme : " +
                lecteur_.obtenirErreur();
        }

        lecteur_.deconnecter();
    }

    communicationValide_ = false;

    etat_ = EtatMelangeur{};

    return false;
}

// ============================================================
// ACTUALISATION DES ETATS
// ============================================================

bool ControleMelangeur::actualiser()
{
    if (!lecteur_.estConnecte())
    {
        communicationValide_ = false;

        etat_ = EtatMelangeur{};

        erreur_ = "Port serie non connecte";

        return false;
    }

    EtatMelangeur nouvelEtat;

    if (!lecteur_.lireEtat(nouvelEtat))
    {
        return traiterErreur(
            lecteur_.obtenirErreur()
        );
    }

    etat_ = nouvelEtat;

    communicationValide_ = true;

    // Un seul moteur est autorise a la fois.
    unsigned int moteursActifs = 0;

    for (const bool marche : etat_.moteurs)
    {
        if (marche)
            ++moteursActifs;
    }

    if (moteursActifs > 1)
    {
        return traiterErreur(
            "Plusieurs moteurs actifs simultanement"
        );
    }

    erreur_.clear();

    return true;
}

// ============================================================
// GESTION DES MODES
// ============================================================

bool ControleMelangeur::definirMode(
    ModeMelangeur mode)
{
    if (mode != ModeMelangeur::MANUEL &&
        mode != ModeMelangeur::AUTOMATIQUE)
    {
        erreur_ = "Mode invalide";
        return false;
    }

    if (!communicationValide_)
    {
        erreur_ = "Communication serie invalide";
        return false;
    }

    if (mode == mode_)
        return true;

    // Arreter les moteurs avant le changement de mode.
    if (!arreterTousMoteurs())
        return false;

    mode_ = mode;

    erreur_.clear();

    return true;
}

ModeMelangeur ControleMelangeur::obtenirMode() const
{
    return mode_;
}

// ============================================================
// COMMANDE MANUELLE
// ============================================================

bool ControleMelangeur::commanderManuel(
    Moteur moteur,
    bool marche)
{
    if (mode_ != ModeMelangeur::MANUEL)
    {
        erreur_ =
            "Commande manuelle interdite en automatique";

        return false;
    }

    return commander(moteur, marche);
}

// ============================================================
// COMMANDE AUTOMATIQUE
// ============================================================

bool ControleMelangeur::commanderAutomatique(
    Moteur moteur,
    bool marche)
{
    if (mode_ != ModeMelangeur::AUTOMATIQUE)
    {
        erreur_ =
            "Commande automatique interdite en manuel";

        return false;
    }

    return commander(moteur, marche);
}

// ============================================================
// COMMANDE COMMUNE DES MOTEURS
// ============================================================

bool ControleMelangeur::commander(
    Moteur moteur,
    bool marche)
{
    const int index =
        static_cast<int>(moteur);

    if (index < 0 || index >= 3)
    {
        erreur_ = "Moteur invalide";
        return false;
    }

    if (!actualiser())
        return false;

    // Ne pas redemarrer un moteur deja actif.
    if (etat_.moteurs[index] == marche)
        return true;

    if (marche)
    {
        // Interverrouillage : aucun autre moteur
        // ne doit etre en marche.
        for (int i = 0; i < 3; ++i)
        {
            if (i != index &&
                etat_.moteurs[i])
            {
                erreur_ =
                    "Un autre moteur est deja actif";

                return false;
            }
        }
    }

    if (!lecteur_.commanderMoteur(
            moteur,
            marche))
    {
        return traiterErreur(
            lecteur_.obtenirErreur()
        );
    }

    // Verifier l'etat apres la commande.
    if (!actualiser())
        return false;

    if (etat_.moteurs[index] != marche)
    {
        return traiterErreur(
            "Etat moteur different de la commande"
        );
    }

    erreur_.clear();

    return true;
}

// ============================================================
// ARRET GENERAL
// ============================================================

bool ControleMelangeur::arreterTousMoteurs()
{
    if (!lecteur_.estConnecte())
    {
        erreur_ = "Port serie non connecte";

        communicationValide_ = false;

        etat_ = EtatMelangeur{};

        return false;
    }

    if (!lecteur_.arreterTousMoteurs())
    {
        erreur_ =
            "Arret general non confirme : " +
            lecteur_.obtenirErreur();

        lecteur_.deconnecter();

        communicationValide_ = false;

        etat_ = EtatMelangeur{};

        return false;
    }

    return actualiser();
}

// ============================================================
// ACCES AUX INFORMATIONS
// ============================================================

const EtatMelangeur&
ControleMelangeur::obtenirEtat() const
{
    return etat_;
}

std::string ControleMelangeur::obtenirErreur() const
{
    return erreur_;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
