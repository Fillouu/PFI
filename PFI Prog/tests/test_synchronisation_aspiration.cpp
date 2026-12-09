
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include <iostream>
#include <string>

#include "melangeur/SynchronisationAspiration.h"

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
}

int main()
{
    std::cout
        << "================================\n"
        << " TESTS - SYNCHRONISATION ASPIRATION\n"
        << "================================\n\n";

    SynchronisationAspiration aspiration;

    verifier(
        !aspiration.autoriserDosage(),
        "Dosage interdit au demarrage"
    );

    verifier(
        aspiration.obtenirEtat() ==
            EtatAspiration::INCONNU,
        "Etat initial inconnu"
    );

    verifier(
        aspiration.recevoirEtat("FINISHED"),
        "Reception etat disponible"
    );

    verifier(
        aspiration.autoriserDosage(),
        "Dosage autorise si aspiration disponible"
    );

    verifier(
        aspiration.signalerRecetteTerminee(),
        "Fin de recette signalee"
    );

    verifier(
        aspiration.obtenirEtat() ==
            EtatAspiration::ATTENTE_DEMARRAGE,
        "Attente du demarrage aspiration"
    );

    verifier(
        !aspiration.autoriserDosage(),
        "Nouvelle recette bloquee immediatement"
    );

    verifier(
        !aspiration.recevoirEtat("FINISHED"),
        "Fin prematuree refusee"
    );

    verifier(
        !aspiration.autoriserDosage(),
        "Blocage conserve apres fin prematuree"
    );

    verifier(
        aspiration.recevoirEtat("PROCESSING"),
        "Demarrage aspiration confirme"
    );

    verifier(
        aspiration.aspirationActive(),
        "Aspiration active"
    );

    verifier(
        !aspiration.autoriserDosage(),
        "Dosage interdit pendant aspiration"
    );

    verifier(
        aspiration.recevoirEtat("FINISHED"),
        "Fin aspiration confirmee"
    );

    verifier(
        aspiration.autoriserDosage(),
        "Nouvelle recette maintenant autorisee"
    );

    verifier(
        aspiration.recevoirEtat("PROCESSING"),
        "Detection aspiration externe"
    );

    verifier(
        !aspiration.signalerRecetteTerminee(),
        "Nouvelle fin de recette refusee"
    );

    aspiration.invalider();

    verifier(
        !aspiration.autoriserDosage(),
        "Dosage interdit apres perte MQTT"
    );

    verifier(
        aspiration.obtenirEtat() ==
            EtatAspiration::INCONNU,
        "Etat inconnu apres deconnexion"
    );

    verifier(
        !aspiration.recevoirEtat("FINISHED"),
        "Fin non confirmee refusee apres deconnexion"
    );

    verifier(
        aspiration.recevoirEtat("PROCESSING") &&
        aspiration.recevoirEtat("FINISHED") &&
        aspiration.autoriserDosage(),
        "Cycle complet apres reconnexion"
    );

    verifier(
        !aspiration.recevoirEtat("abc"),
        "Message invalide refuse"
    );

    verifier(
        !aspiration.autoriserDosage(),
        "Dosage bloque apres message invalide"
    );

    verifier(
        aspiration.recevoirEtat("FINISHED") &&
        aspiration.autoriserDosage(),
        "Retour a un etat valide"
    );

    std::cout
        << "\n================================\n"
        << " Reussis : " << reussis << '\n'
        << " Echoues : " << echoues << '\n'
        << "================================\n";

    return echoues == 0 ? 0 : 1;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
