
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>

enum class EtatAspiration
{
    INCONNU,
    DISPONIBLE,
    ATTENTE_DEMARRAGE,
    EN_COURS
};

class SynchronisationAspiration
{
public:
    bool recevoirEtat(
        const std::string& message
    );

    bool signalerRecetteTerminee();

    bool autoriserDosage() const;

    bool aspirationActive() const;

    void invalider();

    EtatAspiration obtenirEtat() const;

    std::string obtenirDescription() const;

private:
    EtatAspiration etat_ =
        EtatAspiration::INCONNU;

    bool cycleAttendu_ = false;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
