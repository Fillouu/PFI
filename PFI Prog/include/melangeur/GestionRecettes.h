
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>
#include <queue>
#include <cstddef>

#include "melangeur/Recette.h"

class GestionRecettes
{
public:
    bool ajouter(
        const std::string& message
    );

    bool demarrer();

    bool suspendre();

    bool reprendre();

    bool abandonner();

    bool terminer();

    bool recetteActive() const;

    EtatRecette obtenirEtat() const;

    const Recette& obtenirRecette() const;

    std::size_t nombreRecettes() const;

    std::string obtenirErreur() const;

    static bool decoderRecette(
        const std::string& message,
        Recette& recette
    );

private:
    static constexpr std::size_t
        MAX_RECETTES = 100;

    std::queue<Recette> recettes_;

    Recette recetteActuelle_;

    EtatRecette etat_ =
        EtatRecette::ATTENTE;

    bool recetteActive_ = false;

    std::string erreur_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
