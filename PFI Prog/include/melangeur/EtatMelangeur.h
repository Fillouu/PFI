// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>

enum class Moteur
{
    A = 0,
    B = 1,
    C = 2
};

enum class ModeMelangeur
{
    MANUEL,
    AUTOMATIQUE
};

struct EtatMelangeur
{
    std::array<bool, 3> moteurs{
        false, false, false
    };

    bool valide = false;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA