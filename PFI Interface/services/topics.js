const RAM = 'RAM/PANNEAU';
const MEL = 'RAM/MELANGEUR';
const BAL = 'RAM/BALANCE';
const PWR = 'RAM/POWERMETER';
const ASP = 'RAM/ASPIRATEUR';
const PURGE = 'RAM/VALVES';
const ALR = 'RAM/ALARMES';

module.exports = {

    panneau: {
        etats: {
            NIVGB: `${RAM}/ETATS/NIVGB`,
            NIVPB: `${RAM}/ETATS/NIVPB`,
            TMPPB: `${RAM}/ETATS/TMPPB`,

            VALVEGB: `${RAM}/ETATS/VALVEGB`,
            VALVEPB: `${RAM}/ETATS/VALVEPB`,

            valveChaude: `${RAM}/ETATS/VALVEEC`,
            valveFroide: `${RAM}/ETATS/VALVEEF`,

            entreeChaude: `${RAM}/ETATS/VALVEEEC`,
            entreeFroide: `${RAM}/ETATS/VALVEEEF`,

            POMPE: `${RAM}/ETATS/POMPE`,
            MODE: `${RAM}/ETATS/MODE`,

            consigneGB: `${RAM}/ETATS/CONSNIVGB`,
            consignePB: `${RAM}/ETATS/CONSNIVPB`,

            consigneTemperature:
                `${RAM}/ETATS/CONSTMPPB`
        },

        commandes: {
            MODE: `${RAM}/CMD/MODE`,
            POMPE: `${RAM}/CMD/POMPE`,

            VALVEGB: `${RAM}/CMD/VALVEGB`,
            VALVEPB: `${RAM}/CMD/VALVEPB`,

            valveChaude: `${RAM}/CMD/VALVEEC`,
            valveFroide: `${RAM}/CMD/VALVEEF`,

            entreeChaude: `${RAM}/CMD/VALVEEEC`,
            entreeFroide: `${RAM}/CMD/VALVEEEF`,

            consigneGB: `${RAM}/CMD/CONSNIVGB`,
            consignePB: `${RAM}/CMD/CONSNIVPB`,

            consigneTemperature:
                `${RAM}/CMD/CONSTMPPB`
        }
    },

    melangeur: {
        etats: {
            moteurA: `${MEL}/ETATS/MOTA`,
            moteurB: `${MEL}/ETATS/MOTB`,
            moteurC: `${MEL}/ETATS/MOTC`,

            statut: `${MEL}/ETATS/RECETTESTATUT`
        },

        commandes: {
            mode: `${MEL}/CMD/MODE`,
            moteurA: `${MEL}/CMD/MOTA`,
            moteurB: `${MEL}/CMD/MOTB`,
            moteurC: `${MEL}/CMD/MOTC`,

            ajouterRecette: `${MEL}/CMD/RECETTE`,

            demarrer: `${MEL}/CMD/RECETTEGO`,
            arret: `${MEL}/CMD/RECETTEGO`,
            flush: `${MEL}/CMD/RECETTEGO`
        }
    },

    balance: {
        poids: `${BAL}/ETATS/POIDS`,
        tare: `${BAL}/ETATS/TARE`,
        unite: `${BAL}/ETATS/UNITE`,
        mesure: `${BAL}/ETATS/MESURE`
    },

    powermeter: {
        van: `${PWR}/ETATS/VAN`,
        vbn: `${PWR}/ETATS/VBN`,
        vab: `${PWR}/ETATS/VAB`,
        ia: `${PWR}/ETATS/IA`,
        ib: `${PWR}/ETATS/IB`,
        puissance: `${PWR}/ETATS/KW`,
        facteurPuissance: `${PWR}/ETATS/FP`,
        energie: `${PWR}/ETATS/KWH`
    },

    purge: {
        purgeGB: `${PURGE}/ETATS/OUVERTURE_GB`,
        purgePB: `${PURGE}/ETATS/OUVERTURE_PB`
    },

    aspiration: {
        sequence: `${ASP}/ETATS/SEQUENCE`
    },

    alarmes: {
        abonnement: `${ALR}/ETATS/+`,

        commandes: {
            seuilGB: `${ALR}/CMD/NIVLHGB`,
            seuilPB: `${ALR}/CMD/NIVLHPB`,
            generationGB: `${ALR}/CMD/TGNIVGB`,
            generationPB: `${ALR}/CMD/TGNIVPB`,
            repetitionGB: `${ALR}/CMD/TRNIVGB`,
            repetitionPB: `${ALR}/CMD/TRNIVPB`
        },

        etats: {
            seuilGB: `${ALR}/ETATS/NIVLHGB`,
            seuilPB: `${ALR}/ETATS/NIVLHPB`,
            generationGB: `${ALR}/ETATS/TGNIVGB`,
            generationPB: `${ALR}/ETATS/TGNIVPB`,
            repetitionGB: `${ALR}/ETATS/TRNIVGB`,
            repetitionPB: `${ALR}/ETATS/TRNIVPB`
        }
    }
};