// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/LecteurPowerMeter.h"
#include "Elkor.h"

#include <stdexcept>

std::uint16_t LecteurPowerMeter::obtenirAdresseRegistre(
    TypeMesure type)
{
    switch (type)
    {
        case TypeMesure::VAN:
            return ADD_REG_VOLTAGE_A_N;

        case TypeMesure::VBN:
            return ADD_REG_VOLTAGE_B_N;

        case TypeMesure::VAB:
            return ADD_REG_VOLTAGE_A_B;

        case TypeMesure::IA:
            return ADD_REG_COURANT_A;

        case TypeMesure::IB:
            return ADD_REG_COURANT_B;

        case TypeMesure::KW:
            return ADD_REG_TOTAL_REAL_POWER;

        case TypeMesure::FP:
            return ADD_POWER_FACTOR_A;

        case TypeMesure::KWH:
            return ADD_REG_TOTAL_ENERGY_CONSUMPTION;
    }

    throw std::invalid_argument("Type de mesure invalide");
}

std::array<unsigned char, 8>
LecteurPowerMeter::construireRequete(TypeMesure type)
{
    const std::uint16_t adresse =
        obtenirAdresseRegistre(type);

    std::array<unsigned char, 8> trame{};

    trame[0] = ELKOR_ADDR;
    trame[1] = 0x03;

    trame[2] = (adresse >> 8) & 0xFF;
    trame[3] = adresse & 0xFF;

    trame[4] = 0x00;
    trame[5] = 0x02;

    const unsigned int crc =
        calculerCRC(trame.data(), 6);

    trame[6] = (crc >> 8) & 0xFF;
    trame[7] = crc & 0xFF;

    return trame;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA