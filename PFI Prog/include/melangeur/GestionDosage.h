
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>
#include <chrono>
#include <cstddef>

#include "melangeur/Recette.h"
#include "melangeur/EtatMelangeur.h"
#include "melangeur/MesuresDosage.h"

enum class EtatDosage
{
    ATTENTE,
    DOSAGE,
    STABILISATION,
    PAUSE,
    TERMINE,
    DEFAUT
};

enum class ActionDosage
{
    AUCUNE,
    DEMARRER_MOTEUR,
    ARRETER_MOTEURS
};

struct DemandeDosage
{
    ActionDosage action =
        ActionDosage::AUCUNE;

    Moteur moteur = Moteur::A;
};

struct ConfigurationDosage
{
    double poidsMaxGrammes = 0.0;

    std::chrono::milliseconds
        delaiMesureMax{1000};

    std::chrono::milliseconds
        delaiStabilisation{1000};

    std::chrono::milliseconds
        dureeDosageMax{30000};

    double toleranceGrammes = 50.0;
};

class GestionDosage
{
public:
    using Horloge = MesuresDosage::Horloge;

    explicit GestionDosage(
        const ConfigurationDosage& configuration
    );

    bool demarrer(
        const Recette& recette,
        const MesuresDosage& mesures,
        const EtatMelangeur& moteurs,
        Horloge::time_point maintenant
    );

    DemandeDosage actualiser(
        const MesuresDosage& mesures,
        const EtatMelangeur& moteurs,
        Horloge::time_point maintenant
    );

    void suspendre();

    bool reprendre(
        const MesuresDosage& mesures,
        const EtatMelangeur& moteurs,
        Horloge::time_point maintenant
    );

    void abandonner();

    EtatDosage obtenirEtat() const;

    Moteur obtenirMoteur() const;

    double obtenirPoidsInitial() const;

    double obtenirPoidsCible() const;

    double obtenirQuantiteDistribuee() const;

    std::string obtenirErreur() const;

private:
    bool mesuresValides(
        const MesuresDosage& mesures,
        Horloge::time_point maintenant
    ) const;

    bool moteursArretes(
        const EtatMelangeur& moteurs
    ) const;

    bool preparerIngredient(
        const MesuresDosage& mesures,
        Horloge::time_point maintenant
    );

    DemandeDosage traiterDefaut(
        const std::string& message
    );

    ConfigurationDosage configuration_;

    Recette recette_;

    EtatDosage etat_ =
        EtatDosage::ATTENTE;

    std::size_t ingredient_ = 0;

    double poidsInitial_ = 0.0;

    double poidsCible_ = 0.0;

    double quantiteDistribuee_ = 0.0;

    double tareInitiale_ = 0.0;

    std::string uniteInitiale_;

    Horloge::time_point debutDosage_{};

    Horloge::time_point debutStabilisation_{};

    bool stabilisationCommencee_ = false;

    std::string erreur_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
