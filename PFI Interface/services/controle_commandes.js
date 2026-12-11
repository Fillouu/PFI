const mqtt = require('./mqtt');

const securite = require('./securite');

const journal = require('./journal');

const {
    encoderCommande
} = require('./commandes');

async function traiterCommande(
    utilisateur,
    donnees
) {

    let action = 'Commande invalide';

    let details = '';

    try {

        if (
            !donnees ||
            typeof donnees.module !== 'string' ||
            typeof donnees.action !== 'string' ||
            donnees.module.length > 50 ||
            donnees.action.length > 50
        ) {

            throw new Error(
                'Commande invalide.'
            );
        }

        const {
            module,
            valeur
        } = donnees;

        action = `${module}.${donnees.action}`;

        const commande = encoderCommande(

            module,

            donnees.action,

            valeur
        );

        details = JSON.stringify({

            topic: commande.topic,

            message: commande.message
        });

        if (!securite.autorise(
            utilisateur,
            commande.permission
        )) {

            throw new Error(
                'Permissions insuffisantes.'
            );
        }

        if (
            process.env.COMMANDES_REELLES !== 'true'
        ) {

            throw new Error(
                'Commandes physiques verrouillées.'
            );
        }

        if (
            !mqtt.etats.mqtt.connecte ||
            !mqtt.etats.mqtt.abonne
        ) {

            throw new Error(
                'Broker MQTT indisponible.'
            );
        }

        // Ne pas confondre un ancien message MQTT
        // avec une confirmation de disponibilité.
        //
        // Cette validation devra être raccordée
        // aux diagnostics réels des contrôleurs.

        throw new Error(
            'Validation matérielle requise.'
        );

    } catch (erreur) {

        await journal.enregistrer(

            utilisateur,

            'COMMANDES',

            action,

            `${details} ${erreur.message}`,

            false
        );

        return {

            succes: false,

            message: erreur.message
        };
    }
}

module.exports = {
    traiterCommande
};