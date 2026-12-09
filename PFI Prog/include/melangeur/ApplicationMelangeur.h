
// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <string>
#include <chrono>
#include <csignal>

#include "commun/ClientMqtt.h"
#include "commun/TableauBordTerminal.h"

#include "melangeur/ControleMelangeur.h"
#include "melangeur/CommunicationMelangeur.h"
#include "melangeur/GestionRecettes.h"
#include "melangeur/GestionDosage.h"
#include "melangeur/SynchronisationAspiration.h"
#include "melangeur/GestionAlarmeMelangeur.h"

class ApplicationMelangeur
{
public:
    ApplicationMelangeur(
        const std::string& port,
        const std::string& broker,
        const ConfigurationDosage& configuration
    );

    int executer(
        const volatile std::sig_atomic_t& actif
    );

private:
    using Horloge = std::chrono::steady_clock;

    void actualiserConnexions();
    void traiterMessages();
    void traiterMessage(const MessageMelangeur& message);

    void commanderMode(const std::string& commande);
    void commanderMoteur(Moteur moteur, bool marche);
    void commanderRecette(const std::string& commande);

    void actualiserDosage();
    void verifierSecurites();
    void terminerRecette();

    bool autorisation() const;
    bool moteursArretes() const;
    bool arreterMoteurs();
    void signalerDefaut(const std::string& erreur);

    void afficher();

    std::string port_;
    std::string broker_;
    ConfigurationDosage configuration_;

    TableauBordTerminal terminal_;
    ControleMelangeur controle_;
    ClientMqtt mqtt_;
    CommunicationMelangeur communication_;
    GestionRecettes recettes_;
    MesuresDosage mesures_;
    GestionDosage dosage_;
    SynchronisationAspiration aspiration_;
    GestionAlarmeMelangeur alarme_;

    bool mqttConnecte_ = false;
    bool abonne_ = false;
    bool defaut_ = false;
    bool alarmeBalance_ = false;
    bool vidangeRequise_ = false;

    int moteurAttendu_ = -1;

    Horloge::time_point reconnexionSerie_{};
    Horloge::time_point reconnexionMqtt_{};
    Horloge::time_point debutMoteur_{};

    std::string message_ = "Initialisation.";
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
