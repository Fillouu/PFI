const topics = require('./topics');

function entier(valeur, min, max) {

    if (
        !Number.isInteger(valeur) ||
        valeur < min ||
        valeur > max
    ) {

        throw new Error(
            `Entier entre ${min} et ${max} requis.`
        );
    }

    return String(valeur);
}

function booleen(valeur) {

    if (typeof valeur !== 'boolean') {

        throw new Error('Valeur invalide.');
    }

    return valeur ? 'on' : 'off';
}

function mode(valeur) {

    if (valeur === 'AUTO') return 'auto';

    if (valeur === 'MANUEL') return 'manuel';

    throw new Error('Mode invalide.');
}

// ============================================
// PANNEAU RAM
// ============================================

function encoderRAM(action, valeur) {

    if (!Object.hasOwn(
        topics.panneau.commandes,
        action
    )) {

        throw new Error(
            'Commande RAM non disponible.'
        );
    }

    const topic =
        topics.panneau.commandes[action];

    let message;

    switch (action) {

        case 'MODE':

            message = mode(valeur);
            break;

        case 'POMPE':
        case 'entreeChaude':
        case 'entreeFroide':

            message = booleen(valeur);
            break;

        case 'consigneTemperature':

            message = entier(valeur, 5, 50);
            break;

        default:

            message = entier(valeur, 0, 100);
    }

    return {

        topic,

        message,

        permission: 'commandes'
    };
}

// ============================================
// MELANGEUR
// ============================================

function encoderMelangeur(action, valeur) {

    if (!Object.hasOwn(
        topics.melangeur.commandes,
        action
    )) {

        throw new Error(
            'Commande mélangeur inconnue.'
        );
    }

    const topic =
        topics.melangeur.commandes[action];

    let message;

    switch (action) {

        case 'mode':

            message = mode(valeur);
            break;

        case 'moteurA':
        case 'moteurB':
        case 'moteurC':

            message = booleen(valeur);
            break;

        case 'ajouterRecette':

            if (
                !Array.isArray(valeur) ||
                valeur.length !== 3 ||
                valeur.every(v => v === 0)
            ) {

                throw new Error(
                    'Recette invalide.'
                );
            }

            message = valeur

                .map(v => entier(v, 0, 1000))

                .join('-');

            break;

        case 'demarrer':

            message = 'go';
            break;

        case 'arret':

            message = 'stop';
            break;

        case 'flush':

            message = 'flush';
            break;

        default:

            throw new Error(
                'Commande inconnue.'
            );
    }

    return {

        topic,

        message,

        permission: 'commandes'
    };
}

// ============================================
// ALARMES
// ============================================

const alarmesReconnaissables = [

    'ALR_GB_OVF',

    'ALR_PB_OVF',

    'ALR_GB_NIV_MAX',

    'ALR_PB_NIV_MAX'
];

function encoderAlarme(action, valeur) {

    if (action === 'reconnaitre') {

        if (!alarmesReconnaissables.includes(
            valeur
        )) {

            throw new Error(
                'Reconnaissance non disponible.'
            );
        }

        return {

            topic:
                `RAM/ALARMES/ETATS/${valeur}`,

            message: 'ACK',

            permission:
                'alarmes_reconnaissance'
        };
    }

    if (!Object.hasOwn(
        topics.alarmes.commandes,
        action
    )) {

        throw new Error(
            'Paramètre d’alarme inconnu.'
        );
    }

    const seuil = [

        'seuilGB',

        'seuilPB'

    ].includes(action);

    return {

        topic:
            topics.alarmes.commandes[action],

        message: seuil

            ? entier(valeur, 1, 100)

            : entier(valeur, 1, 3600),

        permission:
            'alarmes_configuration'
    };
}

// ============================================
// ENCODAGE GENERAL
// ============================================

function encoderCommande(
    module,
    action,
    valeur
) {

    switch (module) {

        case 'ram':

            return encoderRAM(
                action,
                valeur
            );

        case 'melangeur':

            return encoderMelangeur(
                action,
                valeur
            );

        case 'alarmes':

            return encoderAlarme(
                action,
                valeur
            );

        default:

            throw new Error(
                'Module non autorisé.'
            );
    }
}

module.exports = {

    encoderCommande,

    alarmesReconnaissables
};