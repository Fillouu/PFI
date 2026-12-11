const topics = require('./topics');

function entier(valeur, min, max) {

    if (
        !Number.isInteger(valeur) ||
        valeur < min ||
        valeur > max
    ) {

        throw new Error(
            `Un entier entre ${min} et ${max} est requis.`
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

function encoderRAM(action, valeur) {

    if (
        !Object.hasOwn(
            topics.panneau.commandes,
            action
        )
    ) {

        throw new Error(
            'Commande MQTT RAM non disponible.'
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
        message
    };
}

function encoderMelangeur(action, valeur) {

    if (
        !Object.hasOwn(
            topics.melangeur.commandes,
            action
        )
    ) {

        throw new Error(
            'Commande MQTT mélangeur inconnue.'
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
                valeur.length !== 3
            ) {

                throw new Error('Recette invalide.');
            }

            if (valeur.every(v => v === 0)) {

                throw new Error('Recette vide.');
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

            throw new Error('Commande inconnue.');
    }

    return {
        topic,
        message
    };
}

function encoderCommande(module, action, valeur) {

    if (module === 'ram') {

        return encoderRAM(action, valeur);
    }

    if (module === 'melangeur') {

        return encoderMelangeur(action, valeur);
    }

    throw new Error(
        'Module non disponible pour les commandes MQTT.'
    );
}

module.exports = {
    encoderCommande
};