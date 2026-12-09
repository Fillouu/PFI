
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include <iostream>
#include <string>
#include <cmath>
#include <chrono>

#include "melangeur/CommunicationMelangeur.h"

namespace
{
    int reussis = 0;
    int echoues = 0;

    void verifier(
        bool condition,
        const std::string& description)
    {
        if (condition)
        {
            ++reussis;
            std::cout << "[OK] ";
        }
        else
        {
            ++echoues;
            std::cout << "[ECHEC] ";
        }

        std::cout << description << '\n';
    }

    MessageMelangeur message(
        const std::string& contenu)
    {
        return {
            "RAM/BALANCE/ETATS/MESURE",
            contenu,
            MesuresDosage::Horloge::now()
        };
    }
}

int main()
{
    std::cout
        << "================================\n"
        << " TESTS - MESURES DE DOSAGE\n"
        << "================================\n\n";

    MesuresDosage mesures;

    verifier(
        CommunicationMelangeur::decoderMesure(
            message("kg;0.500;0.000;1"),
            mesures) &&
        mesures.valide &&
        std::abs(
            mesures.poidsGrammes() - 500.0)
                < 0.001,
        "Mesure valide en kilogrammes"
    );

    verifier(
        CommunicationMelangeur::decoderMesure(
            message("lb;1.000;0.000;1"),
            mesures) &&
        mesures.valide &&
        std::abs(
            mesures.poidsGrammes() - 453.59237)
                < 0.001,
        "Mesure valide en livres"
    );

    verifier(
        CommunicationMelangeur::decoderMesure(
            message("kg;0.500;0.600;1"),
            mesures) &&
        mesures.valide &&
        std::abs(
            mesures.tareGrammes() - 600.0)
                < 0.001,
        "Decodage de la tare"
    );

    verifier(
        CommunicationMelangeur::decoderMesure(
            message("kg;0.000;0.000;0"),
            mesures) &&
        !mesures.valide,
        "Mesure declaree invalide"
    );

    const std::string invalides[] =
    {
        "",
        "kg;0.500;1",
        "kg;0.500;0.000;1;extra",
        "g;500;0;1",
        "kg;abc;0;1",
        "kg;0.500;abc;1",
        "kg;0.500;0;2",
        "kg;nan;0;1",
        "kg;inf;0;1",
        "kg;0.500g;0;1",
        "kg;0,500;0;1",
        "kg;;0;1"
    };

    for (const auto& contenu : invalides)
    {
        CommunicationMelangeur::decoderMesure(
            message("kg;0.500;0;1"),
            mesures
        );

        verifier(
            !CommunicationMelangeur::decoderMesure(
                message(contenu),
                mesures) &&
            !mesures.valide,
            "Rejet message invalide : [" +
                contenu + "]"
        );
    }

    auto ancienneMesure =
        message("kg;0.500;0.000;1");

    ancienneMesure.reception -=
        std::chrono::seconds(2);

    verifier(
        CommunicationMelangeur::decoderMesure(
            ancienneMesure,
            mesures) &&
        !mesures.estFraiche(
            MesuresDosage::Horloge::now(),
            std::chrono::milliseconds(1000)),
        "Mesure ancienne non consideree fraiche"
    );

    auto nouvelleMesure =
        message("kg;0.500;0.000;1");

    verifier(
        CommunicationMelangeur::decoderMesure(
            nouvelleMesure,
            mesures) &&
        mesures.derniereReception ==
            nouvelleMesure.reception,
        "Instant de reception conserve"
    );

    verifier(
        mesures.estFraiche(
            MesuresDosage::Horloge::now(),
            std::chrono::milliseconds(1000)),
        "Nouvelle mesure consideree fraiche"
    );

    std::cout
        << "\n================================\n"
        << " Reussis : " << reussis << '\n'
        << " Echoues : " << echoues << '\n'
        << "================================\n";

    return echoues == 0 ? 0 : 1;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
