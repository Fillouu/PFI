// DEBUT DU CODE CREE AVEC L'AIDE D'UNE IA

#include "powermeter/LecteurPowerMeter.h"

#include <array>
#include <cassert>
#include <iostream>

int main()
{
    // TEST 1 : Tension VAN.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::VAN) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x14,
            0x00, 0x02, 0x84, 0x78
        }));

    // TEST 2 : Tension VBN.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::VBN) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x16,
            0x00, 0x02, 0x25, 0xB8
        }));

    // TEST 3 : Tension VAB.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::VAB) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x1A,
            0x00, 0x02, 0xE5, 0xBB
        }));

    // TEST 4 : Courant IA.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::IA) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x20,
            0x00, 0x02, 0xC5, 0xB6
        }));

    // TEST 5 : Courant IB.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::IB) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x22,
            0x00, 0x02, 0x64, 0x76
        }));

    // TEST 6 : Puissance active totale.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::KW) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x02,
            0x00, 0x02, 0x65, 0xBC
        }));

    // TEST 7 : Facteur de puissance.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::FP) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x38,
            0x00, 0x02, 0x45, 0xB1
        }));

    // TEST 8 : Energie totale.
    assert((LecteurPowerMeter::construireRequete(TypeMesure::KWH) ==
        std::array<unsigned char, 8>{
            0x02, 0x03, 0x03, 0x00,
            0x00, 0x02, 0xC4, 0x7C
        }));


        float valeur = 0.0f;

    // TEST 9 : Decodage d'une tension de 120 V.
    std::array<unsigned char, 9> reponse{
        0x02, 0x03, 0x04,
        0x42, 0xF0, 0x00, 0x00,
        0xDD, 0x78
    };

    assert(LecteurPowerMeter::decoderReponse(
        reponse.data(), reponse.size(), valeur));

    assert(valeur == 120.0f);

    // TEST 10 : CRC incorrect.
    reponse[8] ^= 0x01;

    assert(!LecteurPowerMeter::decoderReponse(
        reponse.data(), reponse.size(), valeur));

    // TEST 11 : Trame incomplete.
    assert(!LecteurPowerMeter::decoderReponse(
        reponse.data(), 8, valeur));

    // TEST 12 : Adresse incorrecte.
    reponse[8] ^= 0x01;
    reponse[0] = 0x01;

    assert(!LecteurPowerMeter::decoderReponse(
        reponse.data(), reponse.size(), valeur));

    // TEST 13 : Valeur negative (-0.5).
    reponse = {
        0x02, 0x03, 0x04,
        0xBF, 0x00, 0x00, 0x00,
        0xEC, 0xE7
    };

    assert(LecteurPowerMeter::decoderReponse(
        reponse.data(), reponse.size(), valeur));

    assert(valeur == -0.5f);

    // TEST 14 : Valeur infinie avec CRC valide.
    reponse = {
        0x02, 0x03, 0x04,
        0x7F, 0x80, 0x00, 0x00,
        0xD1, 0x0F
    };

    assert(!LecteurPowerMeter::decoderReponse(
        reponse.data(), reponse.size(), valeur));

    // TEST 15 : Reponse d'exception Modbus.
    std::array<unsigned char, 5> exception{
        0x02, 0x83, 0x02, 0x30, 0xF1
    };

    assert(!LecteurPowerMeter::decoderReponse(
        exception.data(), exception.size(), valeur));



        // TEST 16 : Lecture avec un port serie ferme.
    LecteurPowerMeter lecteur;

    assert(!lecteur.estOuvert());

    float mesure = 123.0f;

    assert(!lecteur.lireMesure(
        TypeMesure::VAN, mesure));

    assert(mesure == 123.0f);

        // TEST 17 : Acquisition complete avec port ferme.
    MesuresPowerMeter mesures;

    mesures.van = 120.0f;
    mesures.valide = true;

    assert(!lecteur.lireMesures(mesures));

    assert(!mesures.valide);
    assert(mesures.van == 120.0f);
    
    std::cout << "17 tests Modbus reussis" << std::endl;

    return 0;
}

// FIN DU CODE CREE AVEC L'AIDE D'UNE IA