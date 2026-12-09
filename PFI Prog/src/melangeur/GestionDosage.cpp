
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/GestionDosage.h"

#include <cmath>
#include <algorithm>

// ============================================================
// INITIALISATION
// ============================================================

GestionDosage::GestionDosage(
    const ConfigurationDosage& configuration)
    : configuration_(configuration)
{
}

// ============================================================
// VALIDATION DES MESURES
// ============================================================

bool GestionDosage::mesuresValides(
    const MesuresDosage& mesures,
    Horloge::time_point maintenant) const
{
    if (!std::isfinite(configuration_.poidsMaxGrammes) ||
        configuration_.poidsMaxGrammes <= 0.0)
    {
        return false;
    }

    if (!mesures.estFraiche(
            maintenant,
            configuration_.delaiMesureMax))
    {
        return false;
    }

    const double poids =
        mesures.poidsGrammes();

    return
        (mesures.unite == "kg" ||
         mesures.unite == "lb") &&
        std::isfinite(poids) &&
        std::isfinite(mesures.tareGrammes()) &&
        poids >= 0.0 &&
        poids <= configuration_.poidsMaxGrammes;
}

bool GestionDosage::moteursArretes(
    const EtatMelangeur& moteurs) const
{
    return
        moteurs.valide &&
        !moteurs.moteurs[0] &&
        !moteurs.moteurs[1] &&
        !moteurs.moteurs[2];
}

// ============================================================
// DEMARRAGE D'UNE RECETTE
// ============================================================

bool GestionDosage::demarrer(
    const Recette& recette,
    const MesuresDosage& mesures,
    const EtatMelangeur& moteurs,
    Horloge::time_point maintenant)
{
    if (etat_ != EtatDosage::ATTENTE &&
        etat_ != EtatDosage::TERMINE)
    {
        erreur_ = "Dosage deja actif ou en defaut";

        return false;
    }

    if (!mesuresValides(mesures, maintenant))
    {
        erreur_ = "Mesures balance invalides";

        return false;
    }

    if (!moteursArretes(moteurs))
    {
        erreur_ = "Arret des moteurs non confirme";

        return false;
    }

    if (recette.poidsTotal() <= 0)
    {
        erreur_ = "Recette vide";

        return false;
    }

    for (const int grammes : recette.grammes)
    {
        if (grammes < 0)
        {
            erreur_ = "Quantite negative";

            return false;
        }
    }

    if (!std::isfinite(configuration_.toleranceGrammes) ||
        configuration_.toleranceGrammes < 0.0 ||
        configuration_.delaiMesureMax.count() <= 0 ||
        configuration_.delaiStabilisation.count() <= 0 ||
        configuration_.dureeDosageMax.count() <= 0)
    {
        erreur_ = "Configuration dosage invalide";

        return false;
    }

    if (mesures.poidsGrammes() +
            recette.poidsTotal() >
        configuration_.poidsMaxGrammes)
    {
        erreur_ = "Poids maximal depasse";

        return false;
    }

    recette_ = recette;

    ingredient_ = 0;

    tareInitiale_ =
        mesures.tareGrammes();

    uniteInitiale_ =
        mesures.unite;

    quantiteDistribuee_ = 0.0;

    erreur_.clear();

    return preparerIngredient(
        mesures,
        maintenant
    );
}

// ============================================================
// PREPARATION DE L'INGREDIENT SUIVANT
// ============================================================

bool GestionDosage::preparerIngredient(
    const MesuresDosage& mesures,
    Horloge::time_point maintenant)
{
    // Ignorer les ingredients de 0 gramme.
    while (ingredient_ < 3 &&
           recette_.grammes[ingredient_] == 0)
    {
        ++ingredient_;
    }

    if (ingredient_ >= 3)
    {
        etat_ = EtatDosage::TERMINE;

        return true;
    }

    poidsInitial_ =
        mesures.poidsGrammes();

    poidsCible_ =
        poidsInitial_ +
        recette_.grammes[ingredient_];

    if (poidsCible_ >
        configuration_.poidsMaxGrammes)
    {
        traiterDefaut(
            "Poids cible superieur a la limite"
        );

        return false;
    }

    quantiteDistribuee_ = 0.0;

    debutDosage_ = maintenant;

    stabilisationCommencee_ = false;

    etat_ = EtatDosage::DOSAGE;

    return true;
}

// ============================================================
// TRAITEMENT DES DEFAUTS
// ============================================================

DemandeDosage GestionDosage::traiterDefaut(
    const std::string& message)
{
    erreur_ = message;

    etat_ = EtatDosage::DEFAUT;

    return {
        ActionDosage::ARRETER_MOTEURS,
        Moteur::A
    };
}

// ============================================================
// MACHINE A ETATS DU DOSAGE
// ============================================================

DemandeDosage GestionDosage::actualiser(
    const MesuresDosage& mesures,
    const EtatMelangeur& moteurs,
    Horloge::time_point maintenant)
{
    if (etat_ == EtatDosage::DEFAUT ||
        etat_ == EtatDosage::PAUSE)
    {
        if (!moteursArretes(moteurs))
        {
            return {
                ActionDosage::ARRETER_MOTEURS,
                Moteur::A
            };
        }

        return {};
    }

    if (etat_ == EtatDosage::ATTENTE ||
        etat_ == EtatDosage::TERMINE)
    {
        return {};
    }

    // --------------------------------------------------------
    // VERIFICATIONS DE SECURITE
    // --------------------------------------------------------

    if (!mesuresValides(mesures, maintenant))
    {
        return traiterDefaut(
            "Mesure balance invalide ou expiree"
        );
    }

    if (!moteurs.valide)
    {
        return traiterDefaut(
            "Etat des moteurs invalide"
        );
    }

    if (mesures.unite != uniteInitiale_)
    {
        return traiterDefaut(
            "Changement unite pendant dosage"
        );
    }

    if (std::abs(
            mesures.tareGrammes() -
            tareInitiale_) > 0.001)
    {
        return traiterDefaut(
            "Changement tare pendant dosage"
        );
    }

    if (ingredient_ >= 3)
    {
        return traiterDefaut(
            "Ingredient invalide"
        );
    }

    for (std::size_t i = 0; i < 3; ++i)
    {
        if (i != ingredient_ &&
            moteurs.moteurs[i])
        {
            return traiterDefaut(
                "Moteur non autorise actif"
            );
        }
    }

    const double poids =
        mesures.poidsGrammes();

    if (poids <
        poidsInitial_ -
        configuration_.toleranceGrammes)
    {
        return traiterDefaut(
            "Diminution anormale du poids"
        );
    }

    quantiteDistribuee_ =
        std::max(
            0.0,
            poids - poidsInitial_
        );

    const Moteur moteur =
        static_cast<Moteur>(ingredient_);

    // --------------------------------------------------------
    // ETAT DOSAGE
    // --------------------------------------------------------

    if (etat_ == EtatDosage::DOSAGE)
    {
        if (maintenant - debutDosage_ >=
            configuration_.dureeDosageMax)
        {
            return traiterDefaut(
                "Temps maximal de dosage depasse"
            );
        }

        // La cible est atteinte.
        if (poids >= poidsCible_)
        {
            etat_ = EtatDosage::STABILISATION;

            debutStabilisation_ = maintenant;

            stabilisationCommencee_ = false;

            return {
                ActionDosage::ARRETER_MOTEURS,
                moteur
            };
        }

        if (!moteurs.moteurs[ingredient_])
        {
            return {
                ActionDosage::DEMARRER_MOTEUR,
                moteur
            };
        }

        return {};
    }

    // --------------------------------------------------------
    // ETAT STABILISATION
    // --------------------------------------------------------

    if (etat_ == EtatDosage::STABILISATION)
    {
        if (!moteursArretes(moteurs))
        {
            if (maintenant - debutStabilisation_ >=
                configuration_.dureeDosageMax)
            {
                return traiterDefaut(
                    "Arret moteur non confirme"
                );
            }

            return {
                ActionDosage::ARRETER_MOTEURS,
                moteur
            };
        }

        // Commencer le delai seulement lorsque
        // les moteurs sont confirmes arretes.
        if (!stabilisationCommencee_)
        {
            debutStabilisation_ = maintenant;

            stabilisationCommencee_ = true;

            return {};
        }

        if (maintenant - debutStabilisation_ <
            configuration_.delaiStabilisation)
        {
            return {};
        }

        // Exiger une mesure recue apres le delai.
        if (mesures.derniereReception <
            debutStabilisation_ +
            configuration_.delaiStabilisation)
        {
            return {};
        }

        const double erreurDosage =
            poids - poidsCible_;

        if (std::abs(erreurDosage) >
            configuration_.toleranceGrammes)
        {
            return traiterDefaut(
                "Quantite hors tolerance"
            );
        }

        // Passer a l'ingredient suivant.
        ++ingredient_;

        if (!preparerIngredient(
                mesures,
                maintenant))
        {
            return {
                ActionDosage::ARRETER_MOTEURS,
                Moteur::A
            };
        }

        // Le prochain moteur sera commande
        // lors de la prochaine actualisation.
        return {};
    }

    return traiterDefaut(
        "Etat de dosage inconnu"
    );
}

// ============================================================
// PAUSE
// ============================================================

void GestionDosage::suspendre()
{
    if (etat_ == EtatDosage::DOSAGE ||
        etat_ == EtatDosage::STABILISATION)
    {
        etat_ = EtatDosage::PAUSE;
    }
}

// ============================================================
// REPRISE APRES PAUSE
// ============================================================

bool GestionDosage::reprendre(
    const MesuresDosage& mesures,
    const EtatMelangeur& moteurs,
    Horloge::time_point maintenant)
{
    if (etat_ != EtatDosage::PAUSE)
    {
        erreur_ = "Dosage non suspendu";

        return false;
    }

    if (!mesuresValides(mesures, maintenant) ||
        !moteursArretes(moteurs))
    {
        erreur_ =
            "Conditions de reprise invalides";

        return false;
    }

    if (mesures.unite != uniteInitiale_ ||
        std::abs(
            mesures.tareGrammes() -
            tareInitiale_) > 0.001)
    {
        traiterDefaut(
            "Tare ou unite modifiee pendant pause"
        );

        return false;
    }

    const double poids =
        mesures.poidsGrammes();

    if (poids <
        poidsInitial_ -
        configuration_.toleranceGrammes)
    {
        traiterDefaut(
            "Poids modifie pendant pause"
        );

        return false;
    }

    quantiteDistribuee_ =
        std::max(
            0.0,
            poids - poidsInitial_
        );

    debutDosage_ = maintenant;

    stabilisationCommencee_ = false;

    // Conserver le poids initial et la cible
    // de l'ingredient en cours.

    if (poids >= poidsCible_)
    {
        etat_ = EtatDosage::STABILISATION;

        debutStabilisation_ = maintenant;
    }
    else
    {
        etat_ = EtatDosage::DOSAGE;
    }

    erreur_.clear();

    return true;
}

// ============================================================
// ABANDON DU DOSAGE
// ============================================================

void GestionDosage::abandonner()
{
    recette_ = Recette{};

    ingredient_ = 0;

    poidsInitial_ = 0.0;

    poidsCible_ = 0.0;

    quantiteDistribuee_ = 0.0;

    tareInitiale_ = 0.0;

    uniteInitiale_.clear();

    stabilisationCommencee_ = false;

    etat_ = EtatDosage::ATTENTE;

    erreur_.clear();
}

// ============================================================
// ACCES AUX INFORMATIONS
// ============================================================

EtatDosage GestionDosage::obtenirEtat() const
{
    return etat_;
}

Moteur GestionDosage::obtenirMoteur() const
{
    if (ingredient_ >= 3)
        return Moteur::C;

    return static_cast<Moteur>(
        ingredient_
    );
}

double GestionDosage::obtenirPoidsInitial() const
{
    return poidsInitial_;
}

double GestionDosage::obtenirPoidsCible() const
{
    return poidsCible_;
}

double GestionDosage::obtenirQuantiteDistribuee() const
{
    return quantiteDistribuee_;
}

std::string GestionDosage::obtenirErreur() const
{
    return erreur_;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
