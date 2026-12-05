
// DEBUT DU CODE CREE AVEC L'AIDE D'UNE IA

#include "panneau/RegulationTemperature.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

int main()
{
    RegulationTemperature regulation;

    // Verification des gains par defaut du programme.
    assert(regulation.obtenirPidTemperature().obtenirKp() == 18.0);
    assert(regulation.obtenirPidTemperature().obtenirKi() == 0.05);
    assert(regulation.obtenirPidTemperature().obtenirKd() == 5.0);

    // Gains de reference pour les tests unitaires.
    regulation.reglerGains(5.0, 0.0, 0.0);

    // TEST 1 : Chauffage.
    CommandesTemperature commandes =
        regulation.calculer(
            25.0, 20.0, 1.0, true
        );

    assert(commandes.valveEC == 25.0);
    assert(commandes.valveEF == 0.0);
    assert(commandes.arriveeEC);
    assert(!commandes.arriveeEF);

    // TEST 2 : Refroidissement.
    regulation.reinitialiser();

    commandes = regulation.calculer(
        25.0, 30.0, 1.0, true
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 25.0);
    assert(!commandes.arriveeEC);
    assert(commandes.arriveeEF);

    // TEST 3 : Temperature atteinte.
    regulation.reinitialiser();

    commandes = regulation.calculer(
        25.0, 25.0, 1.0, true
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 0.0);
    assert(!commandes.arriveeEC);
    assert(!commandes.arriveeEF);

    // TEST 4 : Saturation chauffage.
    regulation.reinitialiser();

    commandes = regulation.calculer(
        45.0, 15.0, 1.0, true
    );

    assert(commandes.valveEC == 100.0);
    assert(commandes.valveEF == 0.0);

    // TEST 5 : Saturation refroidissement.
    regulation.reinitialiser();

    commandes = regulation.calculer(
        15.0, 45.0, 1.0, true
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 100.0);

    // TEST 6 : Regulation non autorisee.
    commandes = regulation.calculer(
        25.0, 20.0, 1.0, false
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 0.0);
    assert(!commandes.arriveeEC);
    assert(!commandes.arriveeEF);
    assert(regulation.obtenirSortiePid() == 0.0);

    // TEST 7 : Consigne invalide.
    commandes = regulation.calculer(
        60.0, 20.0, 1.0, true
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 0.0);
    assert(!commandes.arriveeEC);
    assert(!commandes.arriveeEF);

    // TEST 8 : Mesure invalide.
    commandes = regulation.calculer(
        25.0,
        std::numeric_limits<double>::quiet_NaN(),
        1.0,
        true
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 0.0);
    assert(!commandes.arriveeEC);
    assert(!commandes.arriveeEF);

    // TEST 9 : Temps invalide.
    commandes = regulation.calculer(
        25.0, 20.0, 0.0, true
    );

    assert(commandes.valveEC == 0.0);
    assert(commandes.valveEF == 0.0);
    assert(!commandes.arriveeEC);
    assert(!commandes.arriveeEF);

    // TEST 10 : Modification des gains.
    assert(regulation.reglerGains(10.0, 0.0, 0.0));

    commandes = regulation.calculer(
        25.0, 20.0, 1.0, true
    );

    assert(commandes.valveEC == 50.0);
    assert(commandes.valveEF == 0.0);

    std::cout
        << "Tests regulation temperature reussis"
        << std::endl;

    return 0;
}

// FIN DU CODE CREE AVEC L'AIDE D'UNE IA
