// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>
#include <cstdint>

#include "powermeter/MesuresPowerMeter.h"

class LecteurPowerMeter
{
public:
    static std::uint16_t obtenirAdresseRegistre(
        TypeMesure type
    );

    static std::array<unsigned char, 8> construireRequete(
        TypeMesure type
    );
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA