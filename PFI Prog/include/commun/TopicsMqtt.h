// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

namespace TopicsMqtt
{
    // Etats du panneau RAM
    constexpr const char* NIV_GB =
        "RAM/PANNEAU/ETATS/NIVGB";

    constexpr const char* NIV_PB =
        "RAM/PANNEAU/ETATS/NIVPB";

    constexpr const char* TMP_PB =
        "RAM/PANNEAU/ETATS/TMPPB";



    // Etats des consignes de niveau
    constexpr const char* CONS_NIV_GB =
        "RAM/PANNEAU/ETATS/CONSNIVGB";

    constexpr const char* CONS_NIV_PB =
        "RAM/PANNEAU/ETATS/CONSNIVPB";

    constexpr const char* CONS_TMP_PB =
        "RAM/PANNEAU/ETATS/CONSTMPPB";



    // Etat des valves
    constexpr const char* VALVE_GB =
        "RAM/PANNEAU/ETATS/VALVEGB";

    constexpr const char* VALVE_PB =
        "RAM/PANNEAU/ETATS/VALVEPB";

    constexpr const char* VALVE_EC =
        "RAM/PANNEAU/ETATS/VALVEEC";

    constexpr const char* VALVE_EF =
        "RAM/PANNEAU/ETATS/VALVEEF";

    constexpr const char* VALVE_EEC =
        "RAM/PANNEAU/ETATS/VALVEEEC";

    constexpr const char* VALVE_EEF =
        "RAM/PANNEAU/ETATS/VALVEEEF";




    // Etat de la pompe et du mode
    constexpr const char* POMPE =
        "RAM/PANNEAU/ETATS/POMPE";

    constexpr const char* MODE =
        "RAM/PANNEAU/ETATS/MODE";

    // Commandes du superviseur
    constexpr const char* CMD_MODE =
        "RAM/PANNEAU/CMD/MODE";

    constexpr const char* CMD_NIV_GB =
        "RAM/PANNEAU/CMD/CONSNIVGB";

    constexpr const char* CMD_NIV_PB =
        "RAM/PANNEAU/CMD/CONSNIVPB";

    constexpr const char* CMD_TMP_PB =
        "RAM/PANNEAU/CMD/CONSTMPPB";

    constexpr const char* CMD_VALVE_GB =
        "RAM/PANNEAU/CMD/VALVEGB";

    constexpr const char* CMD_VALVE_PB =
        "RAM/PANNEAU/CMD/VALVEPB";

    constexpr const char* CMD_VALVE_EC =
        "RAM/PANNEAU/CMD/VALVEEC";

    constexpr const char* CMD_VALVE_EF =
        "RAM/PANNEAU/CMD/VALVEEF";

    constexpr const char* CMD_VALVE_EEC =
        "RAM/PANNEAU/CMD/VALVEEEC";

    constexpr const char* CMD_VALVE_EEF =
        "RAM/PANNEAU/CMD/VALVEEEF";

    constexpr const char* CMD_POMPE =
        "RAM/PANNEAU/CMD/POMPE";

    constexpr const char* PURGE_GB =
        "RAM/VALVES/ETATS/OUVERTURE_GB";

    constexpr const char* PURGE_PB =
        "RAM/VALVES/ETATS/OUVERTURE_PB";


    // Etats des parametres d'alarme
    constexpr const char* SEUIL_ALARME_GB =
        "RAM/ALARMES/ETATS/NIVLHGB";

    constexpr const char* SEUIL_ALARME_PB =
        "RAM/ALARMES/ETATS/NIVLHPB";

    constexpr const char* GENERATION_ALARME_GB =
        "RAM/ALARMES/ETATS/TGNIVGB";

    constexpr const char* GENERATION_ALARME_PB =
        "RAM/ALARMES/ETATS/TGNIVPB";

    constexpr const char* REPETITION_ALARME_GB =
        "RAM/ALARMES/ETATS/TRNIVGB";

    constexpr const char* REPETITION_ALARME_PB =
        "RAM/ALARMES/ETATS/TRNIVPB";

    constexpr const char* ALARMES =
        "RAM/PANNEAU/ETATS/ALARMES";
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA