
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include <iostream>
#include <string>
#include <array>

#include "melangeur/GestionRecettes.h"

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
                      << description << '\n';
        }
        else
        {
            ++echoues;

            std::cerr << "[ECHEC] "
                      << description << '\n';
        }
    }

    // ========================================================
    // DECODAGE DES RECETTES
    // ========================================================

    void testerDecodage()
    {
        Recette recette;

        verifier(
            GestionRecettes::decoderRecette(
                "500-250-750", recette) &&
            recette.grammes ==
                std::array<int, 3>{500, 250, 750},
            "Decodage recette valide"
        );

        verifier(
            recette.poidsTotal() == 1500,
            "Calcul du poids total"
        );

        verifier(
            GestionRecettes::decoderRecette(
                "500-0-250", recette) &&
            recette.grammes[1] == 0,
            "Ingredient de 0 gramme autorise"
        );

        const std::string recettesInvalides[] =
        {
            "",
            "0-0-0",
            "500-250",
            "500-250-750-100",
            "-500-250-750",
            "500--250",
            "500-250-",
            "500.5-250-750",
            "abc-250-750",
            "500-250-750g",
            "500 250 750",
            "999999999999-250-750"
        };

        for (const auto& message :
             recettesInvalides)
        {
            verifier(
                !GestionRecettes::decoderRecette(
                    message, recette),
                "Rejet recette invalide : [" +
                    message + "]"
            );
        }
    }

    // ========================================================
    // FILE FIFO
    // ========================================================

    void testerFIFO()
    {
        GestionRecettes gestion;

        verifier(
            gestion.ajouter("100-200-300"),
            "Ajout recette 1"
        );

        verifier(
            gestion.ajouter("400-500-600"),
            "Ajout recette 2"
        );

        verifier(
            gestion.ajouter("700-800-900"),
            "Ajout recette 3"
        );

        verifier(
            gestion.nombreRecettes() == 3,
            "Trois recettes en attente"
        );

        verifier(
            gestion.demarrer() &&
            gestion.obtenirRecette().grammes ==
                std::array<int, 3>{100, 200, 300},
            "FIFO : premiere recette"
        );

        verifier(
            gestion.nombreRecettes() == 2,
            "Deux recettes restantes"
        );

        verifier(
            !gestion.demarrer(),
            "Refus de demarrer une deuxieme recette"
        );

        verifier(
            gestion.terminer(),
            "Fin de la premiere recette"
        );

        verifier(
            !gestion.recetteActive() &&
            gestion.nombreRecettes() == 2,
            "Aucun demarrage automatique suivant"
        );

        verifier(
            gestion.demarrer() &&
            gestion.obtenirRecette().grammes ==
                std::array<int, 3>{400, 500, 600},
            "FIFO : deuxieme recette"
        );

        verifier(
            gestion.terminer(),
            "Fin de la deuxieme recette"
        );

        verifier(
            gestion.demarrer() &&
            gestion.obtenirRecette().grammes ==
                std::array<int, 3>{700, 800, 900},
            "FIFO : troisieme recette"
        );

        verifier(
            gestion.terminer() &&
            gestion.nombreRecettes() == 0,
            "File FIFO vide"
        );
    }

    // ========================================================
    // COMMANDES STOP ET GO
    // ========================================================

    void testerPauseReprise()
    {
        GestionRecettes gestion;

        verifier(
            gestion.ajouter("500-250-750") &&
            gestion.demarrer(),
            "Demarrage avant pause"
        );

        verifier(
            gestion.suspendre() &&
            gestion.obtenirEtat() ==
                EtatRecette::PAUSE,
            "STOP : recette en pause"
        );

        verifier(
            gestion.recetteActive(),
            "Recette conservee pendant la pause"
        );

        verifier(
            gestion.obtenirRecette().grammes ==
                std::array<int, 3>{500, 250, 750},
            "Quantites conservees pendant la pause"
        );

        verifier(
            !gestion.terminer(),
            "Refus de terminer une recette en pause"
        );

        verifier(
            gestion.reprendre() &&
            gestion.obtenirEtat() ==
                EtatRecette::EN_COURS,
            "GO : reprise de la recette"
        );

        verifier(
            !gestion.reprendre(),
            "Refus de reprendre une recette active"
        );

        verifier(
            gestion.terminer() &&
            gestion.obtenirEtat() ==
                EtatRecette::TERMINEE,
            "Recette terminee apres reprise"
        );
    }

    // ========================================================
    // COMMANDE FLUSH
    // ========================================================

    void testerFlush()
    {
        GestionRecettes gestion;

        verifier(
            gestion.ajouter("100-200-300") &&
            gestion.ajouter("400-500-600") &&
            gestion.demarrer(),
            "Preparation du test FLUSH"
        );

        verifier(
            gestion.abandonner(),
            "FLUSH : abandon recette active"
        );

        verifier(
            !gestion.recetteActive() &&
            gestion.obtenirEtat() ==
                EtatRecette::ATTENTE,
            "Retour a l'etat ATTENTE"
        );

        verifier(
            gestion.nombreRecettes() == 1,
            "Recette suivante conservee"
        );

        verifier(
            gestion.demarrer() &&
            gestion.obtenirRecette().grammes ==
                std::array<int, 3>{400, 500, 600},
            "GO : recette suivante apres FLUSH"
        );

        verifier(
            gestion.suspendre() &&
            gestion.abandonner(),
            "FLUSH : abandon recette en pause"
        );
    }

    // ========================================================
    // TRANSITIONS INVALIDES
    // ========================================================

    void testerTransitionsInvalides()
    {
        GestionRecettes gestion;

        verifier(
            !gestion.demarrer(),
            "GO refuse si file vide"
        );

        verifier(
            !gestion.suspendre(),
            "STOP refuse sans recette active"
        );

        verifier(
            !gestion.reprendre(),
            "Reprise refusee sans pause"
        );

        verifier(
            !gestion.abandonner(),
            "FLUSH refuse sans recette active"
        );

        verifier(
            !gestion.terminer(),
            "Fin refusee sans recette active"
        );

        verifier(
            !gestion.ajouter("abc") &&
            gestion.nombreRecettes() == 0,
            "Recette invalide non ajoutee"
        );
    }

    // ========================================================
    // CAPACITE MAXIMALE
    // ========================================================

    void testerCapacite()
    {
        GestionRecettes gestion;

        bool succes = true;

        for (int i = 0; i < 100; ++i)
        {
            if (!gestion.ajouter("100-200-300"))
                succes = false;
        }

        verifier(
            succes &&
            gestion.nombreRecettes() == 100,
            "Capacite maximale de 100 recettes"
        );

        verifier(
            !gestion.ajouter("400-500-600"),
            "Refus de la 101e recette"
        );

        verifier(
            gestion.nombreRecettes() == 100,
            "File intacte apres refus"
        );

        verifier(
            gestion.demarrer() &&
            gestion.ajouter("400-500-600") &&
            gestion.nombreRecettes() == 100,
            "Ajout possible apres liberation"
        );
    }
}

int main()
{
    std::cout
        << "================================\n"
        << " TESTS UNITAIRES - RECETTES\n"
        << "================================\n\n";

    testerDecodage();
    testerFIFO();
    testerPauseReprise();
    testerFlush();
    testerTransitionsInvalides();
    testerCapacite();

    std::cout
        << "\n================================\n"
        << " Reussis : " << reussis << '\n'
        << " Echoues : " << echoues << '\n'
        << "================================\n";

    return echoues == 0 ? 0 : 1;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
