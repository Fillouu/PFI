
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include <iostream>
#include <string>
#include <array>

#include "melangeur/LecteurMelangeur.h"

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

            std::cout << "[OK] "
                      << description
                      << '\n';
        }
        else
        {
            ++echoues;

            std::cerr << "[ECHEC] "
                      << description
                      << '\n';
        }
    }

    void testerEtatValide(
        const std::string& trame,
        bool moteurA,
        bool moteurB,
        bool moteurC)
    {
        EtatMelangeur etat;

        const bool resultat =
            LecteurMelangeur::decoderEtat(
                trame,
                etat
            );

        const std::array<bool, 3> attendu{
            moteurA,
            moteurB,
            moteurC
        };

        verifier(
            resultat &&
            etat.valide &&
            etat.moteurs == attendu,
            "Etat valide : " + trame
        );
    }

    void testerEtatInvalide(
        const std::string& trame,
        const std::string& description)
    {
        EtatMelangeur etat;

        // Verifier qu'un ancien etat valide
        // n'est pas conserve apres une erreur.
        etat.valide = true;
        etat.moteurs = {true, true, true};

        const bool resultat =
            LecteurMelangeur::decoderEtat(
                trame,
                etat
            );

        verifier(
            !resultat && !etat.valide,
            description
        );
    }
}

int main()
{
    std::cout
        << "================================\n"
        << " TESTS UNITAIRES - MELANGEUR\n"
        << "================================\n\n";

    // Toutes les combinaisons possibles.
    testerEtatValide(
        "<MEAAA>", false, false, false);

    testerEtatValide(
        "<MEMAA>", true, false, false);

    testerEtatValide(
        "<MEAMA>", false, true, false);

    testerEtatValide(
        "<MEAAM>", false, false, true);

    testerEtatValide(
        "<MEMMA>", true, true, false);

    testerEtatValide(
        "<MEMAM>", true, false, true);

    testerEtatValide(
        "<MEAMM>", false, true, true);

    testerEtatValide(
        "<MEMMM>", true, true, true);

    // Trames incorrectes.
    testerEtatInvalide(
        "", "Trame vide");

    testerEtatInvalide(
        "<MEAA>", "Trame incomplete");

    testerEtatInvalide(
        "<MEAAAA>", "Trame trop longue");

    testerEtatInvalide(
        "<MEAXA>", "Caractere moteur invalide");

    testerEtatInvalide(
        "<MXAAA>", "Commande inconnue");

    testerEtatInvalide(
        "MEAAA>", "Delimiteur initial absent");

    testerEtatInvalide(
        "<MEAAA", "Delimiteur final absent");

    testerEtatInvalide(
        "<MMA>", "Echo moteur et non etat");

    testerEtatInvalide(
        "<MAMA>", "Trame parasite observee");

    testerEtatInvalide(
        "<MEaaa>", "Caracteres minuscules");

    std::cout
        << "\n================================\n"
        << " Reussis : " << reussis << '\n'
        << " Echoues : " << echoues << '\n'
        << "================================\n";

    return echoues == 0 ? 0 : 1;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
