
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "melangeur/ApplicationMelangeur.h"

#include <thread>
#include <cmath>
#include <iostream>

using namespace std::chrono_literals;

namespace
{
    constexpr const char* CMD =
        "RAM/MELANGEUR/CMD/";

    constexpr const char* TOPIC_MESURE =
        "RAM/BALANCE/ETATS/MESURE";

    constexpr const char* TOPIC_ASPIRATION =
        "RAM/ASPIRATEUR/ETATS/SEQUENCE";

    constexpr const char* TOPIC_BALANCE =
        "RAM/ALARMES/ETATS/ALR_CNX_BAL";

    std::string description(EtatDosage etat)
    {
        switch (etat)
        {
            case EtatDosage::ATTENTE: return "ATTENTE";
            case EtatDosage::DOSAGE: return "DOSAGE";
            case EtatDosage::STABILISATION: return "STABILISATION";
            case EtatDosage::PAUSE: return "PAUSE";
            case EtatDosage::TERMINE: return "TERMINE";
            case EtatDosage::DEFAUT: return "DEFAUT";
        }

        return "INCONNU";
    }
}

ApplicationMelangeur::ApplicationMelangeur(
    const std::string& port,
    const std::string& broker,
    const ConfigurationDosage& configuration)
    : port_(port),
      broker_(broker),
      configuration_(configuration),
      mqtt_("PFI_Melangeur"),
      communication_(mqtt_),
      dosage_(configuration),
      alarme_(mqtt_)
{
}

// ============================================================
// BOUCLE PRINCIPALE
// ============================================================

int ApplicationMelangeur::executer(
    const volatile std::sig_atomic_t& actif)
{
    // Installer le callback avant le thread MQTT.
    communication_.initialiser();

    while (actif)
    {
        const auto debut = Horloge::now();

        actualiserConnexions();
        verifierSecurites();

        if (actif)
            traiterMessages();

        verifierSecurites();

        if (actif)
            actualiserDosage();

        alarme_.actualiser(
            controle_.communicationValide(),
            defaut_,
            aspiration_.aspirationActive() &&
                moteurAttendu_ >= 0
        );

        communication_.publierEtat(
            controle_.obtenirEtat()
        );

        afficher();

        std::this_thread::sleep_until(debut + 100ms);
    }

    const bool arretOK = arreterMoteurs();

    communication_.publierEtat(
        controle_.obtenirEtat()
    );

    controle_.deconnecter();
    mqtt_.deconnecter();
    terminal_.restaurer();

    std::cout << (arretOK
        ? "Arret du melangeur termine."
        : "ATTENTION : arret non confirme.")
        << std::endl;

    return arretOK ? 0 : 2;
}

// ============================================================
// CONNEXIONS
// ============================================================

void ApplicationMelangeur::actualiserConnexions()
{
    const auto maintenant = Horloge::now();

    if (controle_.estConnecte())
    {
        if (!controle_.actualiser())
            signalerDefaut(controle_.obtenirErreur());
    }
    else if (maintenant >= reconnexionSerie_)
    {
        controle_.connecter(port_);
        reconnexionSerie_ = Horloge::now() + 2s;
    }

    if (!mqtt_.estConnecte())
    {
        if (mqttConnecte_)
        {
            signalerDefaut("Perte MQTT.");
            mesures_.invalider();
            aspiration_.invalider();
            mqttConnecte_ = false;
            abonne_ = false;
        }

        if (maintenant >= reconnexionMqtt_)
        {
            mqtt_.deconnecter();
            communication_.viderMessages();
            mqtt_.connecter(broker_);
            reconnexionMqtt_ = Horloge::now() + 2s;
        }

        return;
    }

    if (!mqttConnecte_)
    {
        mesures_.invalider();
        aspiration_.invalider();

        communication_.viderMessages();
        communication_.reinitialiserPublications();
        alarme_.reinitialiserPublication();

        mqttConnecte_ = true;
        abonne_ = false;
    }

    if (!abonne_)
        abonne_ = communication_.abonner();
}

// ============================================================
// SECURITES
// ============================================================

bool ApplicationMelangeur::moteursArretes() const
{
    const auto& e = controle_.obtenirEtat();

    return e.valide &&
           !e.moteurs[0] &&
           !e.moteurs[1] &&
           !e.moteurs[2];
}

bool ApplicationMelangeur::autorisation() const
{
    const double poids = mesures_.poidsGrammes();
    const double tare = mesures_.tareGrammes();

    return mqtt_.estConnecte() &&
           abonne_ &&
           controle_.communicationValide() &&
           aspiration_.autoriserDosage() &&
           mesures_.estFraiche(Horloge::now(), 1000ms) &&
           std::isfinite(poids) &&
           std::isfinite(tare) &&
           poids >= 0.0 &&
           poids + std::abs(tare) <
               configuration_.poidsMaxGrammes &&
           !alarmeBalance_ &&
           !defaut_ &&
           !vidangeRequise_ &&
           !communication_.debordementMessages();
}

bool ApplicationMelangeur::arreterMoteurs()
{
    moteurAttendu_ = -1;

    if (moteursArretes())
        return true;

    if (controle_.estConnecte() &&
        controle_.arreterTousMoteurs())
        return moteursArretes();

    message_ = "ARRET NON CONFIRME.";
    defaut_ = true;

    return false;
}

void ApplicationMelangeur::signalerDefaut(
    const std::string& erreur)
{
    defaut_ = true;
    dosage_.suspendre();

    if (recettes_.obtenirEtat() == EtatRecette::EN_COURS)
        recettes_.suspendre();

    message_ = erreur;

    arreterMoteurs();
}

void ApplicationMelangeur::verifierSecurites()
{
    if (communication_.debordementMessages())
    {
        communication_.viderMessages();
        mesures_.invalider();
        aspiration_.invalider();
        signalerDefaut("File MQTT pleine.");
        return;
    }

    const auto& e = controle_.obtenirEtat();

    if (vidangeRequise_ &&
        moteursArretes() &&
        aspiration_.autoriserDosage() &&
        mesures_.estFraiche(Horloge::now(), 1000ms) &&
        std::abs(mesures_.poidsGrammes()) <= 0.001 &&
        std::abs(mesures_.tareGrammes()) <= 0.001)
    {
        vidangeRequise_ = false;
    }

    if (!e.valide)
    {
        if (moteurAttendu_ >= 0 ||
            recettes_.obtenirEtat() == EtatRecette::EN_COURS)
            signalerDefaut("Etat moteur invalide.");

        return;
    }

    for (int i = 0; i < 3; ++i)
    {
        if (e.moteurs[i] != (moteurAttendu_ == i))
        {
            signalerDefaut("Etat moteur inattendu.");
            return;
        }
    }

    if (moteurAttendu_ >= 0 ||
        recettes_.obtenirEtat() == EtatRecette::EN_COURS)
    {
        if (!autorisation())
        {
            signalerDefaut("Autorisation perdue.");
            return;
        }
    }

    if (moteurAttendu_ >= 0 &&
        Horloge::now() - debutMoteur_ >=
            configuration_.dureeDosageMax)
    {
        signalerDefaut("Temps moteur maximal depasse.");
    }
}

// ============================================================
// MESSAGES MQTT
// ============================================================

void ApplicationMelangeur::traiterMessages()
{
    MessageMelangeur message;

    for (int i = 0; i < 32; ++i)
    {
        if (!communication_.obtenirMessage(message))
            break;

        traiterMessage(message);
        verifierSecurites();
    }
}

void ApplicationMelangeur::traiterMessage(
    const MessageMelangeur& m)
{
    alarme_.recevoirMessage(m.topic, m.contenu);

    if (m.topic == TOPIC_MESURE)
    {
        CommunicationMelangeur::decoderMesure(m, mesures_);
        return;
    }

    if (m.topic == TOPIC_BALANCE)
    {
        if (m.contenu == "ON")
        {
            alarmeBalance_ = true;
            mesures_.invalider();
        }
        else if (m.contenu == "ACK" || m.contenu.empty())
        {
            alarmeBalance_ = false;
            mesures_.invalider();
        }

        return;
    }

    if (m.topic == TOPIC_ASPIRATION)
    {
        if (Horloge::now() - m.reception > 2s)
            aspiration_.invalider();
        else
            aspiration_.recevoirEtat(m.contenu);

        return;
    }

    if (m.topic == std::string(CMD) + "RECETTE")
    {
        message_ = recettes_.ajouter(m.contenu)
            ? "Recette ajoutee : " + m.contenu
            : recettes_.obtenirErreur();

        return;
    }

    if (Horloge::now() - m.reception > 2s)
    {
        if (m.contenu == "stop" || m.contenu == "off")
            signalerDefaut("Commande d'arret retardee.");

        return;
    }

    if (m.topic == std::string(CMD) + "MODE")
        commanderMode(m.contenu);

    else if (m.topic == std::string(CMD) + "RECETTEGO")
        commanderRecette(m.contenu);

    else if (m.contenu == "on" || m.contenu == "off")
    {
        const bool marche = m.contenu == "on";

        if (m.topic == std::string(CMD) + "MOTA")
            commanderMoteur(Moteur::A, marche);

        else if (m.topic == std::string(CMD) + "MOTB")
            commanderMoteur(Moteur::B, marche);

        else if (m.topic == std::string(CMD) + "MOTC")
            commanderMoteur(Moteur::C, marche);
    }
}

// ============================================================
// MODE MANUEL ET AUTOMATIQUE
// ============================================================

void ApplicationMelangeur::commanderMode(
    const std::string& commande)
{
    if (commande != "auto" && commande != "manuel")
        return;

    const auto mode = commande == "auto"
        ? ModeMelangeur::AUTOMATIQUE
        : ModeMelangeur::MANUEL;

    if (mode == controle_.obtenirMode())
        return;

    if (!arreterMoteurs())
        return;

    dosage_.suspendre();

    if (recettes_.obtenirEtat() == EtatRecette::EN_COURS)
        recettes_.suspendre();

    if (!controle_.definirMode(mode))
        message_ = controle_.obtenirErreur();
    else
        message_ = "Mode : " + commande;
}

void ApplicationMelangeur::commanderMoteur(
    Moteur moteur,
    bool marche)
{
    if (!marche)
    {
        if (controle_.obtenirMode() ==
            ModeMelangeur::AUTOMATIQUE)
        {
            commanderRecette("stop");
            return;
        }

        if (moteurAttendu_ == static_cast<int>(moteur))
            arreterMoteurs();

        return;
    }

    if (controle_.obtenirMode() != ModeMelangeur::MANUEL ||
        !autorisation() ||
        recettes_.recetteActive() ||
        !moteursArretes() ||
        mesures_.poidsGrammes() +
            std::abs(mesures_.tareGrammes()) >=
            configuration_.poidsMaxGrammes -
                configuration_.toleranceGrammes)
    {
        message_ = "Demarrage manuel refuse.";
        return;
    }

    if (!controle_.commanderManuel(moteur, true))
    {
        signalerDefaut(controle_.obtenirErreur());
        return;
    }

    moteurAttendu_ = static_cast<int>(moteur);
    debutMoteur_ = Horloge::now();
    message_ = "Moteur en marche.";
}

// ============================================================
// COMMANDES DES RECETTES
// ============================================================

void ApplicationMelangeur::commanderRecette(
    const std::string& commande)
{
    if (commande == "stop")
    {
        dosage_.suspendre();

        if (recettes_.obtenirEtat() == EtatRecette::EN_COURS)
            recettes_.suspendre();

        message_ = "Recette suspendue.";
        arreterMoteurs();
        return;
    }

    if (commande == "flush")
    {
        if (!arreterMoteurs())
            return;

        if (recettes_.recetteActive() || defaut_)
            vidangeRequise_ = true;

        if (recettes_.recetteActive())
            recettes_.abandonner();

        dosage_.abandonner();
        defaut_ = false;

        message_ = "FLUSH : recette abandonnee.";
        return;
    }

    if (commande != "go")
        return;

    if (!autorisation() ||
        !moteursArretes() ||
        controle_.obtenirMode() != ModeMelangeur::AUTOMATIQUE)
    {
        message_ = "GO refuse.";
        return;
    }

    const auto maintenant = Horloge::now();

    if (recettes_.recetteActive())
    {
        if (recettes_.obtenirEtat() != EtatRecette::PAUSE)
            return;

        if (!dosage_.reprendre(
                mesures_, controle_.obtenirEtat(), maintenant))
        {
            signalerDefaut(dosage_.obtenirErreur());
            return;
        }

        recettes_.reprendre();
    }
    else
    {
        if (!recettes_.demarrer())
        {
            message_ = recettes_.obtenirErreur();
            return;
        }

        const double total = mesures_.poidsGrammes() +
            std::abs(mesures_.tareGrammes()) +
            recettes_.obtenirRecette().poidsTotal();

        if (total >= configuration_.poidsMaxGrammes -
                configuration_.toleranceGrammes ||
            !dosage_.demarrer(
                recettes_.obtenirRecette(),
                mesures_,
                controle_.obtenirEtat(),
                maintenant))
        {
            signalerDefaut("Recette ou poids invalide.");
            return;
        }
    }

    if (!communication_.publierStatutRecette("PROCESSING"))
        signalerDefaut("Publication MQTT echouee.");
    else
        message_ = "Recette en cours.";
}

// ============================================================
// DOSAGE AUTOMATIQUE
// ============================================================

void ApplicationMelangeur::actualiserDosage()
{
    if (recettes_.obtenirEtat() != EtatRecette::EN_COURS)
        return;

    if (!autorisation())
    {
        signalerDefaut("Dosage non autorise.");
        return;
    }

    const auto action = dosage_.actualiser(
        mesures_,
        controle_.obtenirEtat(),
        Horloge::now()
    );

    if (dosage_.obtenirEtat() == EtatDosage::DEFAUT)
    {
        signalerDefaut(dosage_.obtenirErreur());
        return;
    }

    if (action.action == ActionDosage::ARRETER_MOTEURS)
    {
        if (!arreterMoteurs())
            signalerDefaut("Arret dosage non confirme.");
    }

    else if (action.action == ActionDosage::DEMARRER_MOTEUR)
    {
        if (!autorisation() || !moteursArretes())
        {
            signalerDefaut("Demarrage interdit.");
            return;
        }

        if (!controle_.commanderAutomatique(action.moteur, true))
        {
            signalerDefaut(controle_.obtenirErreur());
            return;
        }

        moteurAttendu_ = static_cast<int>(action.moteur);
        debutMoteur_ = Horloge::now();
    }

    if (dosage_.obtenirEtat() == EtatDosage::TERMINE)
        terminerRecette();
}

void ApplicationMelangeur::terminerRecette()
{
    if (!arreterMoteurs() ||
        !aspiration_.signalerRecetteTerminee())
    {
        signalerDefaut("Fin de recette non confirmee.");
        return;
    }

    recettes_.terminer();

    if (!communication_.publierStatutRecette("FINISHED"))
    {
        signalerDefaut("Publication FINISHED echouee.");
        return;
    }

    message_ = "Recette terminee. Attente aspiration.";
}

// ============================================================
// TABLEAU DE BORD
// ============================================================

void ApplicationMelangeur::afficher()
{
    using T = TableauBordTerminal;

    const auto& e = controle_.obtenirEtat();

    const bool balanceOK =
        mesures_.estFraiche(Horloge::now(), 1000ms);

    const bool automatique =
        controle_.obtenirMode() == ModeMelangeur::AUTOMATIQUE;

    terminal_.commencer("MELANGEUR");
    terminal_.bordure();

    terminal_.ligne(
        "CONTROLE DES MOTEURS",
        "COMMUNICATION",
        T::CYAN, T::CYAN
    );

    terminal_.ligne(
        automatique ? "Mode : AUTO" : "Mode : MANUEL",
        controle_.communicationValide()
            ? "RS-232 : OK" : "RS-232 : DEFAUT"
    );

    for (int i = 0; i < 3; ++i)
    {
        const std::string moteur =
            std::string("Moteur ") +
            static_cast<char>('A' + i) + " : " +
            (!e.valide ? "INCONNU" :
                e.moteurs[i] ? "MARCHE" : "ARRET");

        const std::string droite =
            i == 0 ? (mqtt_.estConnecte()
                ? "MQTT : CONNECTE" : "MQTT : DECONNECTE") :
            i == 1 ? (balanceOK
                ? "Balance : OK" : "Balance : INVALIDE") :
            "RS-232 : 9600 / 8N1";

        terminal_.ligne(
            moteur,
            droite,
            !e.valide ? T::ROUGE :
                e.moteurs[i] ? T::VERT : T::BLANC
        );
    }

    terminal_.bordure();

    terminal_.ligne(
        "RECETTES",
        "DOSAGE",
        T::CYAN, T::CYAN
    );

    terminal_.ligne(
        "File FIFO : " +
            std::to_string(recettes_.nombreRecettes()),
        balanceOK
            ? "Poids : " +
                T::nombre(mesures_.poidsGrammes(), 1) + " g"
            : "Poids : INDISPONIBLE"
    );

    terminal_.ligne(
        "Etat : " + description(dosage_.obtenirEtat()),
        "Cible : " +
            T::nombre(dosage_.obtenirPoidsCible(), 1) + " g"
    );

    terminal_.ligne(
        "Ingredient : " +
            std::string(1, 'A' +
                static_cast<int>(dosage_.obtenirMoteur())),
        "Distribue : " +
            T::nombre(dosage_.obtenirQuantiteDistribuee(), 1) + " g"
    );

    terminal_.bordure();

    terminal_.ligne(
        "Aspiration : " + aspiration_.obtenirDescription(),
        alarme_.alarmesActives()
            ? "ALARMES : ACK ATTENDU" : "ALARMES : AUCUNE"
    );

    terminal_.ligne(
        autorisation() ? "Autorisation : OUI"
                       : "Autorisation : NON",
        defaut_ ? "DEFAUT - FLUSH REQUIS" :
            vidangeRequise_ ? "VIDANGE REQUISE" : "Systeme disponible",
        autorisation() ? T::VERT : T::JAUNE,
        defaut_ ? T::ROUGE : T::BLANC
    );

    terminal_.terminer(message_);
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
