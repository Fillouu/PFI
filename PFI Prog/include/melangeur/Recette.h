
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>
#include <cstdint>

struct Recette
{
    std::array<int, 3> grammes{
        0, 0, 0
    };

    std::int64_t poidsTotal() const
    {
        return
            static_cast<std::int64_t>(grammes[0]) +
            grammes[1] +
            grammes[2];
    }
};

enum class EtatRecette
{
    ATTENTE,
    EN_COURS,
    PAUSE,
    TERMINEE
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
