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
        purgePB: 10,

        valveChaude: 0,
        valveFroide: 0,
        entreeChaude: false,
        entreeFroide: false,

        gainsGB: { kp: 2, ki: 0.2, kd: 1 },
        gainsPB: { kp: 2, ki: 0.02, kd: 0 }
    },

    melangeur: {
        mode: 'AUTO',
        recette: '004',
        progression: 64,

        moteurA: false,
        moteurB: true,
        moteurC: false,

        fifo: 2,
        actif: true,

        quantites: [200, 150, 150],
        doses: [200, 120, 0],

        file: [
            { id: '005', quantites: [100, 150, 150] },
            { id: '006', quantites: [200, 200, 200] }
        ]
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
        permis: false,
        securite: false
    },

    powermeter: {
        tension: 120.4,
        courant: 2.35,

        vbn: 120.1,
        vab: 208.3,
        ib: 2.18,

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

let prochainId = 7;

function limiter(valeur, min, max) {
    return Math.max(min, Math.min(max, valeur));
}

function approcher(valeur, cible, vitesse) {
    return valeur + (cible - valeur) * vitesse;
}

function verifierNombre(valeur, min, max) {
    if (
        typeof valeur !== 'number' ||
        !Number.isFinite(valeur) ||
        valeur < min ||
        valeur > max
    ) {
        throw new Error('Valeur hors limites.');
    }

    return valeur;
}

function verifierBooleen(valeur) {
    if (typeof valeur !== 'boolean') {
        throw new Error('Valeur booléenne invalide.');
    }

    return valeur;
}

function verifierMode(valeur) {
    if (!['AUTO', 'MANUEL'].includes(valeur)) {
        throw new Error('Mode invalide.');
    }

    return valeur;
}

function arreterMoteurs() {
    etats.melangeur.moteurA = false;
    etats.melangeur.moteurB = false;
    etats.melangeur.moteurC = false;
}

function actualiserRAM() {
    const ram = etats.ram;

    if (ram.MODE === 'AUTO' && ram.POMPE) {

        ram.NIVGB = approcher(
            ram.NIVGB,
            ram.consigneGB,
            0.04
        );

        ram.NIVPB = approcher(
            ram.NIVPB,
            ram.consignePB,
            0.04
        );

        ram.VALVEGB = limiter(
            ram.purgeGB + (ram.consigneGB - ram.NIVGB) * 2,
            0, 100
        );

        ram.VALVEPB = limiter(
            ram.purgePB + (ram.consignePB - ram.NIVPB) * 2,
            0, 100
        );

    } else {

        ram.NIVGB = limiter(
            ram.NIVGB +
            (ram.POMPE ? ram.VALVEGB * 0.015 : 0) -
            ram.purgeGB * 0.01,
            0, 100
        );

        ram.NIVPB = limiter(
            ram.NIVPB +
            (ram.POMPE ? ram.VALVEPB * 0.015 : 0) -
            ram.purgePB * 0.01,
            0, 100
        );
    }

    if (ram.MODE === 'AUTO') {

        const erreur =
            ram.consigneTemperature - ram.TMPPB;

        ram.valveChaude = limiter(erreur * 10, 0, 100);
        ram.valveFroide = limiter(-erreur * 10, 0, 100);
    }

    const chauffage = ram.entreeChaude
        ? ram.valveChaude * 0.001
        : 0;

    const refroidissement = ram.entreeFroide
        ? ram.valveFroide * 0.001
        : 0;

    ram.TMPPB = limiter(
        ram.TMPPB + chauffage - refroidissement,
        0, 60
    );
}

function actualiserMelangeur() {
    const mel = etats.melangeur;
    const balance = etats.balance;

    if (mel.mode === 'MANUEL') {

        const moteurs = [
            mel.moteurA,
            mel.moteurB,
            mel.moteurC
        ];

        balance.poids +=
            moteurs.filter(Boolean).length * 2;

        return;
    }

    if (!mel.actif) return;

    arreterMoteurs();

    const index = mel.doses.findIndex(
        (dose, i) => dose < mel.quantites[i]
    );

    if (index !== -1) {

        const moteur = ['moteurA', 'moteurB', 'moteurC'];

        mel[moteur[index]] = true;

        mel.doses[index] = Math.min(
            mel.quantites[index],
            mel.doses[index] + 5
        );
    }

    const total = mel.quantites.reduce(
        (a, b) => a + b, 0
    );

    const dose = mel.doses.reduce(
        (a, b) => a + b, 0
    );

    balance.poids = dose;
    balance.consigne = total;

    mel.progression = total > 0
        ? dose / total * 100
        : 0;

    if (mel.progression >= 100) {
        mel.actif = false;
        arreterMoteurs();
    }
}

function actualiserPowerMeter() {
    const pm = etats.powermeter;

    pm.tension = 120 + Math.random() * 0.8;

    pm.courant = etats.ram.POMPE
        ? 2.3 + Math.random() * 0.1
        : 0.15 + Math.random() * 0.05;

    pm.puissance =
        pm.tension * pm.courant * pm.facteurPuissance;

    pm.energie += pm.puissance / 3600000;

    pm.vbn = 120 + Math.random() * 0.8;

    pm.vab = 208 + Math.random() * 0.8;

    pm.ib = etats.ram.POMPE

        ? 2.1 + Math.random() * 0.1

        : 0.1 + Math.random() * 0.05;
}

function actualiser() {
    actualiserRAM();
    actualiserMelangeur();
    actualiserPowerMeter();
}

function commander(module, action, valeur) {

    if (module === 'ram') {

        const ram = etats.ram;

        switch (action) {

            case 'MODE':
                ram.MODE = verifierMode(valeur);
                break;

            case 'POMME':
                throw new Error('Commande inconnue.');

            case 'POMPE':
                ram.POMPE = verifierBooleen(valeur);
                break;

            case 'consigneGB':
            case 'consignePB':

                if (ram.MODE !== 'AUTO') {
                    throw new Error('Mode AUTO requis.');
                }

                ram[action] = verifierNombre(valeur, 0, 100);
                break;

            case 'consigneTemperature':

                if (ram.MODE !== 'AUTO') {
                    throw new Error('Mode AUTO requis.');
                }

                ram[action] = verifierNombre(valeur, 0, 60);
                break;

            case 'VALVEGB':
            case 'VALVEPB':
            case 'valveChaude':
            case 'valveFroide':

                if (ram.MODE !== 'MANUEL') {
                    throw new Error('Mode MANUEL requis.');
                }

                ram[action] = verifierNombre(valeur, 0, 100);
                break;

            case 'entreeChaude':
            case 'entreeFroide':
                ram[action] = verifierBooleen(valeur);
                break;

            case 'gainsGB':
            case 'gainsPB':

                if (ram.MODE !== 'AUTO') {
                    throw new Error('Mode AUTO requis.');
                }

                ram[action] = {
                    kp: verifierNombre(valeur.kp, 0, 100),
                    ki: verifierNombre(valeur.ki, 0, 100),
                    kd: verifierNombre(valeur.kd, 0, 100)
                };

                break;

            case 'arret':

                ram.POMPE = false;
                ram.MODE = 'MANUEL';
                ram.VALVEGB = 0;
                ram.VALVEPB = 0;
                ram.valveChaude = 0;
                ram.valveFroide = 0;
                ram.entreeChaude = false;
                ram.entreeFroide = false;

                break;

            default:
                throw new Error('Commande RAM inconnue.');
        }

    } else if (module === 'melangeur') {

        const mel = etats.melangeur;

        switch (action) {

            case 'mode':

                const mode = verifierMode(valeur);

                if (mel.actif) {
                    throw new Error(
                        'Arrêter la recette avant de changer de mode.'
                    );
                }

                arreterMoteurs();
                mel.mode = mode;

                break;

            case 'moteurA':
            case 'moteurB':
            case 'moteurC':

                if (mel.mode !== 'MANUEL') {
                    throw new Error('Mode MANUEL requis.');
                }

                mel[action] = verifierBooleen(valeur);
                break;

            case 'ajouterRecette':

                if (!Array.isArray(valeur) || valeur.length !== 3) {
                    throw new Error('Recette invalide.');
                }

                const quantites = valeur.map(
                    v => verifierNombre(v, 0, 1000)
                );

                if (quantites.every(v => v === 0)) {
                    throw new Error('Recette vide.');
                }

                mel.file.push({
                    id: String(prochainId++).padStart(3, '0'),
                    quantites
                });

                mel.fifo = mel.file.length;

                break;

            case 'demarrer':

                if (mel.mode !== 'AUTO' || mel.actif) {
                    throw new Error(
                        'Le mélangeur doit être en AUTO et à l’arrêt.'
                    );
                }

                if (mel.file.length === 0) {
                    throw new Error('File FIFO vide.');
                }

                const recette = mel.file.shift();

                mel.recette = recette.id;
                mel.quantites = recette.quantites;
                mel.doses = [0, 0, 0];
                mel.progression = 0;
                mel.fifo = mel.file.length;
                mel.actif = true;

                etats.balance.poids = 0;

                break;

            case 'arret':

                mel.actif = false;
                arreterMoteurs();

                break;

            default:
                throw new Error('Commande mélangeur inconnue.');
        }

    } else {

        throw new Error('Module non autorisé.');
    }
}

module.exports = {
    etats,
    actualiser,
    commander
};