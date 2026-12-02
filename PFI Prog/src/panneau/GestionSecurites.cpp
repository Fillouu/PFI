// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#include "panneau/GestionSecurites.h"
#include "panneau/DemandesPanneau.h"
#include "commun/TopicsMqtt.h"
#include <iostream>
#include <cmath>

void actualiserSecurites(const PanelReading& lecture, InterfacePanneau& panneau,
    ControlePanneau& controle, RegulationBassins& regulation,
    ClientMqtt& mqtt, PublicationPanneau& publierEtat, GestionAlarme (&alarmes)[4],
    int seuilAlarmeGB, int seuilAlarmePB, bool& debordement, bool& niveauInvalide,
    bool& alarmeNiveauVerrouillee, bool& alarmeGB, bool& alarmePB,
    double& derniereCommandePidGB, double& derniereCommandePidPB,
    double& valveManuelleGB, double& valveManuellePB, bool& commandesManuellesActives,
    bool& sortiesAutoActives, bool& pompeAppliquee, bool& pompeManuelle,
    bool& pompeAutoriseeAuto)
{
    debordement =
        lecture.debordementGrosBassin ||
        lecture.debordementPetitBassin;

    niveauInvalide =
        !std::isfinite(lecture.niveauGrosBassin) ||
        !std::isfinite(lecture.niveauPetitBassin) ||
        lecture.niveauGrosBassin < -2.0 ||
        lecture.niveauPetitBassin < -2.0 ||
        lecture.niveauGrosBassin >= 100.0 ||
        lecture.niveauPetitBassin >= 100.0;




    // DEBUT DU CODE MODIFIE AVEC L'AIDE D'UNE IA
    // Un seuil de niveau est un avertissement, pas un arret de securite.
    const bool nouveauDefautGB = lecture.debordementGrosBassin;
    const bool nouveauDefautPB = lecture.debordementPetitBassin;
    // FIN DU CODE MODIFIE AVEC L'AIDE D'UNE IA
    const bool mesureDefectueuse =
        !std::isfinite(lecture.niveauGrosBassin) ||
        !std::isfinite(lecture.niveauPetitBassin) ||
        lecture.niveauGrosBassin < -2.0 ||
        lecture.niveauPetitBassin < -2.0;

    if ((nouveauDefautGB || nouveauDefautPB || niveauInvalide || mesureDefectueuse) &&
        !alarmeNiveauVerrouillee)
    {
        alarmeNiveauVerrouillee = true;
        alarmeGB = nouveauDefautGB;
        alarmePB = nouveauDefautPB;
        regulation.reinitialiser();
        derniereCommandePidGB = 0.0;
        derniereCommandePidPB = 0.0;
        valveManuelleGB = 0.0;
        valveManuellePB = 0.0;
        commandesManuellesActives = false;
        sortiesAutoActives = false;
        pompeAppliquee = false;
        pompeManuelle = false;
        pompeAutoriseeAuto = false;
        demandeValveManuelleGB.store(-1);
        demandeValveManuellePB.store(-1);
        demandePompeManuelle.store(-1);
        if (!panneau.mettreEnSecuriteSimulateur())
        {
            std::cerr << "ERREUR CRITIQUE : fermeture non confirmee : "
                      << panneau.obtenirErreur() << std::endl;
            controle.declencherArretUrgence();
        }
        std::cerr << "DEFAUT SECURITE : actionneurs fermes. "
                  << "Corriger le defaut puis saisir rearme.\n";
    }

    // Le rearmement depend des defauts critiques, non du seuil d'avertissement.
    if (demandeRearmement.exchange(false))
    {
        const bool retourSur = !niveauInvalide && !mesureDefectueuse &&
            !lecture.debordementGrosBassin && !lecture.debordementPetitBassin;

        if (alarmeNiveauVerrouillee && retourSur &&
            !controle.estArretUrgenceActif())
        {
            alarmeNiveauVerrouillee = false;
            alarmeGB = false;
            alarmePB = false;
            regulation.reinitialiser();
            // Reprise en MANUEL, sans ouverture automatique.
            controle.changerMode("manuel");
            pompeManuelle = false;
            pompeAutoriseeAuto = false;
            publierEtat(TopicsMqtt::MODE, controle.obtenirMode());
            std::cout << "Alarme rearmee : MANUEL, pompe OFF, valves fermees.\n";
        }

        else if (controle.estArretUrgenceActif())
            std::cerr << "Arret logiciel ou defaut verrouille : verifier le panneau puis redemarrer.\n";

        else if (!retourSur)
            std::cerr << "Rearmement refuse : debordement ou mesure de niveau non sure.\n";

        else
            std::cout << "Aucun defaut de niveau a rearmer.\n";
    }

    // DEBUT DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    const bool conditionsAlarme[] = {lecture.debordementGrosBassin,
        lecture.debordementPetitBassin, lecture.niveauGrosBassin > seuilAlarmeGB,
        lecture.niveauPetitBassin > seuilAlarmePB};
    for (int i = 0; i < 4; ++i) {
        const bool ack = ackAlarmes[i].exchange(false);
        if (ack && !mqtt.publier(topicsAlarmes[i], "", true)) {
            ackAlarmes[i].store(true);
            continue;
        }
        if (alarmes[i].actualiser(conditionsAlarme[i], ack,
                i < 2 ? 0 : tempsAlarmes[i-2].load(),
                i < 2 ? 10 : tempsAlarmes[i].load()))
            if (!mqtt.publier(topicsAlarmes[i], "ON", true))
                alarmes[i].publicationEchouee();
    }
    // FIN DU CODE AJOUTE AVEC L'AIDE D'UNE IA
    // Indiquer les avertissements emis sans verrouiller la regulation.
    alarmeGB = lecture.debordementGrosBassin || alarmes[2].estEmise();
    alarmePB = lecture.debordementPetitBassin || alarmes[3].estEmise();

}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA