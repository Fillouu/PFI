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

    std::cout << "8 tests Modbus reussis" << std::endl;

    return 0;
}

// FIN DU CODE CREE AVEC L'AIDE D'UNE IA