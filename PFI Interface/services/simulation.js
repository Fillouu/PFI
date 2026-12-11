const etats = {
    ram: {
        NIVGB: 62,
        NIVPB: 51,
        TMPPB: 24.5,
        VALVEGB: 45,
        VALVEPB: 32,
        POMPE: true,
        MODE: 'AUTO',
        consigneGB: 65,
        consignePB: 55,
        consigneTemperature: 25,
        purgeGB: 15,
        purgePB: 10
    },

    melangeur: {
        recette: '004',
        progression: 64,
        moteurA: false,
        moteurB: true,
        moteurC: false,
        fifo: 2,
        actif: true
    },

    balance: {
        poids: 320,
        tare: 45,
        consigne: 500
    },

    aspiration: {
        niveauA: 85,
        niveauB: 45,
        niveauC: 70,
        actif: false,
        etape: 'X7',
        permis: false
    },

    powermeter: {
        tension: 120.4,
        courant: 2.35,
        puissance: 268,
        energie: 1.42,
        facteurPuissance: 0.95
    },

    communications: {
        ram: true,
        melangeur: true,
        balance: true,
        powermeter: true,
        purge: true,
        aspiration: true
    },

    alarmes: [
        {
            code: 'DEMO_GB',
            description: 'Alarme de niveau simulée',
            reconnue: false
        }
    ]
};

function approcher(valeur, cible, vitesse) {
    return valeur + (cible - valeur) * vitesse;
}

function actualiser() {
    etats.ram.NIVGB = approcher(
        etats.ram.NIVGB,
        etats.ram.consigneGB,
        0.04
    );

    etats.ram.NIVPB = approcher(
        etats.ram.NIVPB,
        etats.ram.consignePB,
        0.04
    );

    etats.ram.TMPPB = approcher(
        etats.ram.TMPPB,
        etats.ram.consigneTemperature,
        0.03
    );

    etats.powermeter.tension =
        120 + Math.random() * 0.8;

    etats.powermeter.courant =
        2.3 + Math.random() * 0.1;

    etats.powermeter.puissance =
        etats.powermeter.tension *
        etats.powermeter.courant *
        etats.powermeter.facteurPuissance;

    etats.powermeter.energie +=
        etats.powermeter.puissance / 3600000;
}

module.exports = {
    etats,
    actualiser
};
