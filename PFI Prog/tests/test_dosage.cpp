
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include <iostream>
#include <string>
#include <chrono>
#include <cmath>

#include "melangeur/GestionDosage.h"

namespace
{
    using Horloge = MesuresDosage::Horloge;

    using namespace std::chrono_literals;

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

    bool proche(double a, double b)
    {
        return std::abs(a - b) < 0.001;
    }

    ConfigurationDosage configuration()
    {
        ConfigurationDosage config;

        config.poidsMaxGrammes = 10000.0;

        config.delaiMesureMax = 1000ms;

        config.delaiStabilisation = 1000ms;

        config.dureeDosageMax = 30000ms;

        config.toleranceGrammes = 50.0;

        return config;
    }

    MesuresDosage mesure(
        double poids,
        Horloge::time_point temps,
        const std::string& unite = "kg",
        double tare = 0.0,
        bool valide = true)
    {
        MesuresDosage resultat;

        resultat.actualiser(
            poids,
            tare,
            unite,
            valide,
            temps
        );

        return resultat;
    }

    EtatMelangeur moteurs(
        bool a = false,
        bool b = false,
        bool c = false,
        bool valide = true)
    {
        EtatMelangeur etat;

        etat.moteurs = {a, b, c};

        etat.valide = valide;

        return etat;
    }

    Recette recette(
        int a,
        int b,
        int c)
    {
        Recette resultat;

        resultat.grammes = {a, b, c};

        return resultat;
    }

    // ========================================================
    // CONVERSION DES UNITES
    // ========================================================

    void testerConversions()
    {
        const auto t = Horloge::now();

        verifier(
            proche(
                mesure(0.5, t).poidsGrammes(),
                500.0),
            "Conversion kilogrammes en grammes"
        );

        verifier(
            proche(
                mesure(1.0, t, "lb").poidsGrammes(),
                453.59237),
            "Conversion livres en grammes"
        );

        verifier(
            proche(
                mesure(1.0, t, "kg", 0.2)
                    .tareGrammes(),
                200.0),
            "Conversion de la tare"
        );

        verifier(
            !mesure(1.0, t, "g").valide,
            "Rejet unite inconnue"
        );

        verifier(
            !mesure(1.0, t, "kg", 0.0, false)
                .valide,
            "Rejet mesure invalide"
        );

        verifier(
            mesure(1.0, t)
                .estFraiche(t + 500ms, 1000ms),
            "Mesure recente acceptee"
        );

        verifier(
            !mesure(1.0, t)
                .estFraiche(t + 1500ms, 1000ms),
            "Mesure expiree refusee"
        );
    }

    // ========================================================
    // SEQUENCE COMPLETE A, B, C
    // ========================================================

    void testerSequence()
    {
        GestionDosage dosage(configuration());

        auto t = Horloge::now();

        verifier(
            dosage.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t),
                moteurs(),
                t),
            "Demarrage recette complete"
        );

        verifier(
            proche(
                dosage.obtenirPoidsInitial(),
                200.0),
            "Poids initial de 200 g"
        );

        verifier(
            proche(
                dosage.obtenirPoidsCible(),
                700.0),
            "Cible moteur A : 700 g"
        );

        auto action = dosage.actualiser(
            mesure(0.2, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::DEMARRER_MOTEUR &&
            action.moteur == Moteur::A,
            "Demarrage moteur A"
        );

        t += 500ms;

        action = dosage.actualiser(
            mesure(0.45, t),
            moteurs(true),
            t
        );

        verifier(
            action.action ==
                ActionDosage::AUCUNE,
            "Moteur A maintenu avant cible"
        );

        verifier(
            proche(
                dosage.obtenirQuantiteDistribuee(),
                250.0),
            "Quantite distribuee par A"
        );

        t += 500ms;

        action = dosage.actualiser(
            mesure(0.7, t),
            moteurs(true),
            t
        );

        verifier(
            action.action ==
                ActionDosage::ARRETER_MOTEURS &&
            dosage.obtenirEtat() ==
                EtatDosage::STABILISATION,
            "Arret moteur A a la cible"
        );

        t += 100ms;

        dosage.actualiser(
            mesure(0.7, t),
            moteurs(),
            t
        );

        t += 500ms;

        action = dosage.actualiser(
            mesure(0.7, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::AUCUNE &&
            dosage.obtenirEtat() ==
                EtatDosage::STABILISATION,
            "Attente avant moteur B"
        );

        t += 600ms;

        dosage.actualiser(
            mesure(0.7, t),
            moteurs(),
            t
        );

        verifier(
            dosage.obtenirMoteur() == Moteur::B &&
            proche(
                dosage.obtenirPoidsCible(),
                950.0),
            "Cible moteur B : 950 g"
        );

        action = dosage.actualiser(
            mesure(0.7, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::DEMARRER_MOTEUR &&
            action.moteur == Moteur::B,
            "Demarrage moteur B"
        );

        t += 500ms;

        action = dosage.actualiser(
            mesure(0.95, t),
            moteurs(false, true),
            t
        );

        verifier(
            action.action ==
                ActionDosage::ARRETER_MOTEURS,
            "Arret moteur B a la cible"
        );

        t += 100ms;

        dosage.actualiser(
            mesure(0.95, t),
            moteurs(),
            t
        );

        t += 1100ms;

        dosage.actualiser(
            mesure(0.95, t),
            moteurs(),
            t
        );

        verifier(
            dosage.obtenirMoteur() == Moteur::C &&
            proche(
                dosage.obtenirPoidsCible(),
                1700.0),
            "Cible moteur C : 1700 g"
        );

        action = dosage.actualiser(
            mesure(0.95, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::DEMARRER_MOTEUR &&
            action.moteur == Moteur::C,
            "Demarrage moteur C"
        );

        t += 500ms;

        action = dosage.actualiser(
            mesure(1.7, t),
            moteurs(false, false, true),
            t
        );

        verifier(
            action.action ==
                ActionDosage::ARRETER_MOTEURS,
            "Arret moteur C a la cible"
        );

        t += 100ms;

        dosage.actualiser(
            mesure(1.7, t),
            moteurs(),
            t
        );

        t += 1100ms;

        dosage.actualiser(
            mesure(1.7, t),
            moteurs(),
            t
        );

        verifier(
            dosage.obtenirEtat() ==
                EtatDosage::TERMINE,
            "Recette complete terminee"
        );

        action = dosage.actualiser(
            mesure(1.7, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::AUCUNE,
            "Aucun redemarrage automatique"
        );
    }

    // ========================================================
    // PAUSE ET REPRISE
    // ========================================================

    void testerPauseReprise()
    {
        GestionDosage dosage(configuration());

        auto t = Horloge::now();

        verifier(
            dosage.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t),
                moteurs(),
                t),
            "Demarrage avant pause"
        );

        t += 500ms;

        dosage.actualiser(
            mesure(0.45, t),
            moteurs(true),
            t
        );

        dosage.suspendre();

        verifier(
            dosage.obtenirEtat() ==
                EtatDosage::PAUSE,
            "Dosage suspendu"
        );

        auto action = dosage.actualiser(
            mesure(0.45, t),
            moteurs(true),
            t
        );

        verifier(
            action.action ==
                ActionDosage::ARRETER_MOTEURS,
            "Demande arret pendant pause"
        );

        verifier(
            !dosage.reprendre(
                mesure(0.45, t),
                moteurs(true),
                t),
            "Reprise refusee si moteur actif"
        );

        t += 5000ms;

        verifier(
            dosage.reprendre(
                mesure(0.45, t),
                moteurs(),
                t),
            "Reprise apres pause"
        );

        verifier(
            proche(
                dosage.obtenirPoidsCible(),
                700.0),
            "Cible conservee apres reprise"
        );

        verifier(
            proche(
                dosage.obtenirQuantiteDistribuee(),
                250.0),
            "Quantite distribuee conservee"
        );

        action = dosage.actualiser(
            mesure(0.45, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::DEMARRER_MOTEUR &&
            action.moteur == Moteur::A,
            "Reprise du meme moteur"
        );

        dosage.abandonner();

        verifier(
            dosage.obtenirEtat() ==
                EtatDosage::ATTENTE,
            "Reinitialisation apres FLUSH"
        );
    }

    // ========================================================
    // CONDITIONS DE DEMARRAGE
    // ========================================================

    void testerDemarrageInvalide()
    {
        const auto t = Horloge::now();

        GestionDosage dosage(configuration());

        verifier(
            !dosage.demarrer(
                recette(0, 0, 0),
                mesure(0.2, t),
                moteurs(),
                t),
            "Recette vide refusee"
        );

        verifier(
            !dosage.demarrer(
                recette(-100, 200, 300),
                mesure(0.2, t),
                moteurs(),
                t),
            "Quantite negative refusee"
        );

        verifier(
            !dosage.demarrer(
                recette(500, 250, 750),
                mesure(9.0, t),
                moteurs(),
                t),
            "Poids total maximal depasse"
        );

        verifier(
            !dosage.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t, "kg", 0.0, false),
                moteurs(),
                t),
            "Demarrage refuse si balance invalide"
        );

        verifier(
            !dosage.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t),
                moteurs(true),
                t),
            "Demarrage refuse si moteur actif"
        );

        verifier(
            !dosage.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t),
                moteurs(false, false, false, false),
                t),
            "Demarrage refuse si etat inconnu"
        );

        verifier(
            !dosage.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t),
                moteurs(),
                t + 1500ms),
            "Demarrage refuse si mesure expiree"
        );

        ConfigurationDosage config;

        GestionDosage sansLimite(config);

        verifier(
            !sansLimite.demarrer(
                recette(500, 250, 750),
                mesure(0.2, t),
                moteurs(),
                t),
            "Refus si poids maximal non configure"
        );
    }

    // ========================================================
    // DEFAUTS PENDANT DOSAGE
    // ========================================================

    void testerDefauts()
    {
        const auto t = Horloge::now();

        const auto r = recette(500, 250, 750);

        const auto initiale = mesure(0.2, t);

        for (int cas = 0; cas < 8; ++cas)
        {
            GestionDosage dosage(configuration());

            if (!dosage.demarrer(
                    r, initiale, moteurs(), t))
            {
                verifier(
                    false,
                    "Preparation du test de defaut"
                );

                continue;
            }

            auto maintenant = t + 100ms;

            auto m = mesure(0.3, maintenant);

            auto e = moteurs(true);

            std::string description;

            switch (cas)
            {
                case 0:
                    m.invalider();

                    description =
                        "Defaut mesure invalide";
                    break;

                case 1:
                    maintenant = t + 2000ms;

                    m = initiale;

                    description =
                        "Defaut mesure expiree";
                    break;

                case 2:
                    m = mesure(
                        0.3, maintenant, "lb");

                    description =
                        "Defaut changement unite";
                    break;

                case 3:
                    m = mesure(
                        0.3, maintenant,
                        "kg", 0.1);

                    description =
                        "Defaut changement tare";
                    break;

                case 4:
                    e = moteurs(true, true);

                    description =
                        "Defaut moteur non autorise";
                    break;

                case 5:
                    e.valide = false;

                    description =
                        "Defaut etat moteurs invalide";
                    break;

                case 6:
                    m = mesure(0.05, maintenant);

                    description =
                        "Defaut diminution du poids";
                    break;

                case 7:
                    maintenant = t + 31000ms;

                    m = mesure(0.3, maintenant);

                    description =
                        "Defaut duree dosage maximale";
                    break;
            }

            const auto action =
                dosage.actualiser(
                    m,
                    e,
                    maintenant
                );

            verifier(
                dosage.obtenirEtat() ==
                    EtatDosage::DEFAUT &&
                action.action ==
                    ActionDosage::ARRETER_MOTEURS,
                description
            );
        }
    }

    // ========================================================
    // INGREDIENTS NULS
    // ========================================================

    void testerIngredientsNuls()
    {
        GestionDosage dosage(configuration());

        const auto t = Horloge::now();

        verifier(
            dosage.demarrer(
                recette(0, 250, 0),
                mesure(0.2, t),
                moteurs(),
                t),
            "Recette avec un seul ingredient"
        );

        const auto action = dosage.actualiser(
            mesure(0.2, t),
            moteurs(),
            t
        );

        verifier(
            action.action ==
                ActionDosage::DEMARRER_MOTEUR &&
            action.moteur == Moteur::B,
            "Ingredient A ignore si 0 g"
        );

        verifier(
            proche(
                dosage.obtenirPoidsCible(),
                450.0),
            "Cible correcte avec ingredient nul"
        );
    }

    // ========================================================
    // TOLERANCE DE DOSAGE
    // ========================================================

    void testerTolerance()
    {
        for (int cas = 0; cas < 2; ++cas)
        {
            GestionDosage dosage(configuration());

            auto t = Horloge::now();

            if (!dosage.demarrer(
                    recette(500, 0, 0),
                    mesure(0.2, t),
                    moteurs(),
                    t))
            {
                verifier(
                    false,
                    "Preparation test tolerance"
                );

                continue;
            }

            t += 500ms;

            dosage.actualiser(
                mesure(0.7, t),
                moteurs(true),
                t
            );

            t += 100ms;

            dosage.actualiser(
                mesure(0.7, t),
                moteurs(),
                t
            );

            t += 1100ms;

            const double poidsFinal =
                cas == 0 ? 0.725 : 0.8;

            dosage.actualiser(
                mesure(poidsFinal, t),
                moteurs(),
                t
            );

            if (cas == 0)
            {
                verifier(
                    dosage.obtenirEtat() ==
                        EtatDosage::TERMINE,
                    "Depassement 25 g accepte"
                );
            }
            else
            {
                verifier(
                    dosage.obtenirEtat() ==
                        EtatDosage::DEFAUT,
                    "Depassement 100 g refuse"
                );
            }
        }
    }
}

int main()
{
    std::cout
        << "================================\n"
        << " TESTS UNITAIRES - DOSAGE\n"
        << "================================\n\n";

    testerConversions();

    testerSequence();

    testerPauseReprise();

    testerDemarrageInvalide();

    testerDefauts();

    testerIngredientsNuls();

    testerTolerance();

    std::cout
        << "\n================================\n"
        << " Reussis : " << reussis << '\n'
        << " Echoues : " << echoues << '\n'
        << "================================\n";

    return echoues == 0 ? 0 : 1;
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
