
#include "balance/LecteurBalance.h"

#include <iostream>
#include <cmath>
#include <array>
#include <cstdlib>

namespace
{
    int nombreTests = 0;
    int nombreErreurs = 0;

    void verifier(bool condition, const char* message)
    {
        ++nombreTests;

        if (condition)
        {
            std::cout << "[OK] " << message << '\n';
        }
        else
        {
            ++nombreErreurs;
            std::cerr << "[ECHEC] " << message << '\n';
        }
    }

    bool presqueEgal(double a, double b)
    {
        return std::abs(a - b) < 0.000001;
    }
}

int main()
{
    MesuresBalance mesures;

    // TEST 1 : trame reelle, poids de -0.10 kg.
    const unsigned char trameNegative[] =
    {
        0x02, 0x3C, 0x32, 0x20,
        0x20, 0x20, 0x20, 0x30, 0x31, 0x30,
        0x20, 0x20, 0x20, 0x30, 0x30, 0x30,
        0x0D, 0x02
    };

    verifier(
        LecteurBalance::decoderTrame(
            trameNegative, sizeof trameNegative, mesures)
        && mesures.valide
        && presqueEgal(mesures.poids, -0.10)
        && mesures.unite == "kg"
        && !mesures.mouvement,
        "Poids negatif de -0.10 kg"
    );

    // TEST 2 : trame reelle, poids de 2.00 kg.
    const unsigned char tramePositive[] =
    {
        0x02, 0x3C, 0x38, 0x20,
        0x20, 0x20, 0x20, 0x32, 0x30, 0x30,
        0x20, 0x20, 0x20, 0x30, 0x30, 0x30,
        0x0D, 0x7B
    };

    verifier(
        LecteurBalance::decoderTrame(
            tramePositive, sizeof tramePositive, mesures)
        && mesures.valide
        && presqueEgal(mesures.poids, 2.00)
        && mesures.mouvement,
        "Poids positif de 2.00 kg en mouvement"
    );

    // TEST 3 : trame reelle, poids de -0.15 kg.
    const unsigned char trameNegative15[] =
    {
        0x02, 0x3C, 0x32, 0x20,
        0x20, 0x20, 0x20, 0x30, 0x31, 0x35,
        0x20, 0x20, 0x20, 0x30, 0x30, 0x30,
        0x0D, 0x7D
    };

    verifier(
        LecteurBalance::decoderTrame(
            trameNegative15, sizeof trameNegative15, mesures)
        && mesures.valide
        && presqueEgal(mesures.poids, -0.15),
        "Poids negatif de -0.15 kg"
    );

    // TEST 4 : trame reelle, balance a zero.
    const unsigned char trameZero[] =
    {
        0x02, 0x3C, 0x30, 0x20,
        0x20, 0x20, 0x20, 0x30, 0x30, 0x30,
        0x20, 0x20, 0x20, 0x30, 0x30, 0x30,
        0x0D, 0x05
    };

    verifier(
        LecteurBalance::decoderTrame(
            trameZero, sizeof trameZero, mesures)
        && mesures.valide
        && presqueEgal(mesures.poids, 0.0)
        && presqueEgal(mesures.tare, 0.0)
        && !mesures.mouvement,
        "Balance a zero"
    );

    // TEST 5 : trame reelle, poids de 3.70 kg.
    const unsigned char trameMouvement[] =
    {
        0x02, 0x3C, 0x38, 0x20,
        0x20, 0x20, 0x20, 0x33, 0x37, 0x30,
        0x20, 0x20, 0x20, 0x30, 0x30, 0x30,
        0x0D, 0x73
    };

    verifier(
        LecteurBalance::decoderTrame(
            trameMouvement, sizeof trameMouvement, mesures)
        && mesures.valide
        && presqueEgal(mesures.poids, 3.70)
        && mesures.mouvement,
        "Poids de 3.70 kg en mouvement"
    );

    // TEST 6 : checksum identique au STX.
    verifier(
        LecteurBalance::calculerChecksum(
            trameNegative, 17) == 0x02,
        "Checksum egal au caractere STX"
    );

    // TEST 7 : checksum corrompu.
    std::array<unsigned char, 18> trameModifiee{};

    for (std::size_t i = 0; i < 18; ++i)
        trameModifiee[i] = tramePositive[i];

    trameModifiee[17] ^= 0x01;

    verifier(
        !LecteurBalance::decoderTrame(
            trameModifiee.data(), trameModifiee.size(), mesures)
        && !mesures.valide,
        "Rejet du checksum corrompu"
    );

    // TEST 8 : trame incomplete.
    verifier(
        !LecteurBalance::decoderTrame(
            tramePositive, 17, mesures),
        "Rejet d'une trame incomplete"
    );

    // TEST 9 : trame synthetique avec tare de 0.50 kg.
    for (std::size_t i = 0; i < 18; ++i)
        trameModifiee[i] = tramePositive[i];

    trameModifiee[2] = 0x31;
    trameModifiee[14] = '5';

    trameModifiee[17] =
        LecteurBalance::calculerChecksum(
            trameModifiee.data(), 17);

    verifier(
        LecteurBalance::decoderTrame(
            trameModifiee.data(), trameModifiee.size(), mesures)
        && mesures.valide
        && mesures.net
        && presqueEgal(mesures.poids, 2.00)
        && presqueEgal(mesures.tare, 0.50),
        "Poids net et tare de 0.50 kg"
    );

    // TEST 10 : trame synthetique en livres.
    trameModifiee[2] = 0x20;

    trameModifiee[17] =
        LecteurBalance::calculerChecksum(
            trameModifiee.data(), 17);

    verifier(
        LecteurBalance::decoderTrame(
            trameModifiee.data(), trameModifiee.size(), mesures)
        && mesures.valide
        && mesures.unite == "lb",
        "Decodage de l'unite lb"
    );

    // TEST 11 : trame synthetique en surcapacite.
    trameModifiee[2] = 0x34;

    trameModifiee[17] =
        LecteurBalance::calculerChecksum(
            trameModifiee.data(), 17);

    verifier(
        LecteurBalance::decoderTrame(
            trameModifiee.data(), trameModifiee.size(), mesures)
        && mesures.surcapacite
        && !mesures.valide,
        "Detection de surcapacite"
    );

    // TEST 12 : caractere ASCII invalide.
    for (std::size_t i = 0; i < 18; ++i)
        trameModifiee[i] = tramePositive[i];

    trameModifiee[8] = 'X';

    trameModifiee[17] =
        LecteurBalance::calculerChecksum(
            trameModifiee.data(), 17);

    verifier(
        !LecteurBalance::decoderTrame(
            trameModifiee.data(), trameModifiee.size(), mesures),
        "Rejet d'un poids non numerique"
    );

    std::cout << "\n================================\n";
    std::cout << "Tests reussis : "
              << nombreTests - nombreErreurs
              << "/" << nombreTests << '\n';

    return nombreErreurs == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
