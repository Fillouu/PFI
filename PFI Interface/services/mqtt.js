const mqtt = require('mqtt');
const topics = require('./topics');
const stockage = require('./etats');

let client = null;

const etats = stockage.etats;
const correspondances = new Map();

let derniereMesureBalance = 0;

function nombre(message) {

    if (typeof message !== 'string') {
        return null;
    }

    if (!/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)$/.test(message)) {
        return null;
    }

    const valeur = Number(message);

    return Number.isFinite(valeur)
        ? valeur
        : null;
}

function pourcentage(message) {

    const valeur = nombre(message);

    return valeur !== null &&
           valeur >= 0 &&
           valeur <= 100
        ? valeur
        : null;
}

function booleen(message) {

    if (message === 'on') return true;
    if (message === 'off') return false;

    return null;
}

function mode(message) {

    if (message === 'auto') return 'AUTO';
    if (message === 'manuel') return 'MANUEL';

    return null;
}

function reception(module) {

    etats.receptions[module] = Date.now();

    // Une réception ne prouve pas à elle seule
    // que le périphérique est toujours disponible.
}

function associer(topic, traitement) {
    correspondances.set(topic, traitement);
}

// ============================================
// PANNEAU RAM
// ============================================

Object.entries(topics.panneau.etats)
    .forEach(([champ, topic]) => {

        associer(topic, message => {

            let valeur;

            if (champ === 'MODE') {

                valeur = mode(message);

            } else if (
                ['POMPE', 'entreeChaude', 'entreeFroide']
                    .includes(champ)
            ) {

                valeur = booleen(message);

            } else {

                valeur = pourcentage(message);
            }

            etats.ram[champ] = valeur;

            if (valeur !== null) {
                reception('ram');
            }
        });
    });

// ============================================
// VALVES DE PURGE
// ============================================

Object.entries(topics.purge)
    .forEach(([champ, topic]) => {

        associer(topic, message => {

            const valeur = pourcentage(message);

            etats.ram[champ] = valeur;

            if (valeur !== null) {
                reception('purge');
            }
        });
    });

// ============================================
// MELANGEUR
// ============================================

Object.entries(topics.melangeur.etats)
    .forEach(([champ, topic]) => {

        associer(topic, message => {

            if (champ === 'statut') {

                const valide = [
                    'PROCESSING',
                    'FINISHED'
                ].includes(message);

                etats.melangeur.statut =
                    valide ? message : null;

                etats.melangeur.actif =
                    message === 'PROCESSING'
                        ? true
                        : message === 'FINISHED'
                            ? false
                            : null;

                if (valide) {
                    reception('melangeur');
                }

            } else {

                const valeur = booleen(message);

                etats.melangeur[champ] = valeur;

                if (valeur !== null) {
                    reception('melangeur');
                }
            }
        });
    });

// ============================================
// BALANCE
// ============================================

function invaliderBalance() {

    etats.balance.poids = null;
    etats.balance.tare = null;
    etats.balance.valide = false;
    etats.communications.balance = false;
}

associer(
    topics.balance.mesure,
    (message, packet) => {

        derniereMesureBalance = 0;

        // Une mesure retenue pourrait être ancienne.
        if (packet.retain) {

            invaliderBalance();
            return;
        }

        const champs = message.split(';');

        if (champs.length !== 4) {

            invaliderBalance();
            return;
        }

        const [unite, poids, tare, validite] = champs;

        const poidsNum = nombre(poids);
        const tareNum = nombre(tare);

        if (
            !['kg', 'lb'].includes(unite) ||
            poidsNum === null ||
            tareNum === null ||
            validite !== '1'
        ) {

            invaliderBalance();
            return;
        }

        const facteur =
            unite === 'kg' ? 1000 : 453.59237;

        // Normalisation en grammes pour le site.

        etats.balance.poids =
            poidsNum * facteur;

        etats.balance.tare =
            tareNum * facteur;

        etats.balance.unite = unite;
        etats.balance.valide = true;

        derniereMesureBalance = Date.now();

        reception('balance');

        etats.communications.balance = true;
    }
);

// ============================================
// POWER METER
// ============================================

Object.entries(topics.powermeter)
    .forEach(([champ, topic]) => {

        associer(topic, message => {

            let valeur = nombre(message);

            if (valeur === null) {

                etats.powermeter[champ] = null;

                if (champ === 'van') {
                    etats.powermeter.tension = null;
                }

                if (champ === 'ia') {
                    etats.powermeter.courant = null;
                }

                return;
            }

            // Le C++ publie FP multiplié par 100.

            if (champ === 'facteurPuissance') {
                valeur /= 100;
            }

            // Le C++ publie l'énergie en Wh.

            if (champ === 'energie') {
                valeur /= 1000;
            }

            // La puissance est déjà publiée en W.

            etats.powermeter[champ] = valeur;

            // Compatibilité avec notre tableau de bord.
            // VAN et IA correspondent à la phase A.

            if (champ === 'van') {
                etats.powermeter.tension = valeur;
            }

            if (champ === 'ia') {
                etats.powermeter.courant = valeur;
            }

            reception('powermeter');
        });
    });

// ============================================
// ASPIRATION
// ============================================

associer(
    topics.aspiration.sequence,
    message => {

        etats.aspiration.sequence = [
            'PROCESSING',
            'FINISHED'
        ].includes(message)
            ? message
            : null;

        if (etats.aspiration.sequence !== null) {
            reception('aspiration');
        }

        // PROCESSING indique un cycle.
        // Ce n'est pas une confirmation physique
        // de marche du moteur de l'aspirateur.
    }
);

// ============================================
// PARAMETRES DES ALARMES
// ============================================

Object.entries(topics.alarmes.etats)
    .forEach(([champ, topic]) => {

        associer(topic, message => {

            etats.parametresAlarmes[champ] =
                nombre(message);
        });
    });

// ============================================
// ALARMES
// ============================================

const descriptions = {
    ALR_GB_OVF: 'Débordement du grand bassin',
    ALR_PB_OVF: 'Débordement du petit bassin',

    ALR_GB_NIV_MAX:
        'Niveau maximal du grand bassin',

    ALR_PB_NIV_MAX:
        'Niveau maximal du petit bassin',

    ALR_CNX_BAL:
        'Défaut de communication balance',

    ALR_CNX_MEL:
        'Défaut de communication mélangeur',

    ALR_DOSAGE_MEL:
        'Défaut de dosage',

    ALR_SYNC_MEL:
        'Défaut de synchronisation'
};

function traiterAlarme(topic, message) {

    const code = topic.split('/').pop();

    // Ignore les paramètres numériques et
    // les autres messages qui ne sont pas des alarmes.

    if (!/^ALR_[A-Z0-9_]+$/.test(code)) {
        return;
    }

    const index = etats.alarmes.findIndex(
        alarme => alarme.code === code
    );

    if (message === 'ON') {

        if (index === -1) {

            etats.alarmes.push({
                code,
                topic,

                description:
                    descriptions[code] || code,

                reconnue: false,

                date: new Date().toISOString()
            });
        }

    } else if (message === '') {

        if (index !== -1) {

            etats.alarmes.splice(index, 1);
        }
    }

    // ACK ne prouve pas que le défaut est corrigé.
}

// ============================================
// RECEPTION GENERALE
// ============================================

function traiterMessage(topic, message, packet) {

    const contenu = message.toString('utf8');

    const traitement =
        correspondances.get(topic);

    if (traitement) {

        traitement(contenu, packet);

    } else if (
        topic.startsWith('RAM/ALARMES/ETATS/')
    ) {

        traiterAlarme(topic, contenu);
    }
}

// ============================================
// CONNEXION MQTT
// ============================================

function demarrer() {

    if (client) return;

    if (!process.env.MQTT_URL) {
        throw new Error('MQTT_URL manquant.');
    }

    client = mqtt.connect(process.env.MQTT_URL, {

        clean: true,

        reconnectPeriod: 2000,

        connectTimeout: 5000,

        keepalive: 30,

        queueQoSZero: false,

        username:
            process.env.MQTT_USER || undefined,

        password:
            process.env.MQTT_PASSWORD || undefined
    });

    client.on('connect', () => {

        stockage.reinitialiser();

        derniereMesureBalance = 0;

        etats.mqtt.connecte = true;

        console.log('[MQTT] Broker connecté.');

        const abonnements = [
            ...correspondances.keys(),

            topics.alarmes.abonnement
        ];

        client.subscribe(
            abonnements,

            { qos: 0 },

            (erreur, resultats) => {

                etats.mqtt.abonne =
                    !erreur &&
                    Array.isArray(resultats) &&
                    resultats.length === abonnements.length &&
                    resultats.every(r => r.qos <= 2);

                if (!etats.mqtt.abonne) {

                    console.error(
                        '[MQTT] Échec des abonnements.'
                    );

                    return;
                }

                console.log(
                    '[MQTT] Abonnements actifs :',
                    abonnements.length
                );
            }
        );
    });

    client.on('message', traiterMessage);

    client.on('close', () => {

        stockage.reinitialiser();

        derniereMesureBalance = 0;

        console.log('[MQTT] Déconnecté.');
    });

    client.on('error', erreur => {

        console.error(
            '[MQTT]',
            erreur.message
        );
    });

    client.on('reconnect', () => {

        console.log(
            '[MQTT] Tentative de reconnexion.'
        );
    });
}

function actualiser() {

    // La balance publie normalement toutes les 250 ms.
    // Délai provisoire du superviseur : 1500 ms.

    if (
        derniereMesureBalance === 0 ||
        Date.now() - derniereMesureBalance > 1500
    ) {

        invaliderBalance();
    }
}

function publierCommande(topic, message) {

    return new Promise((resolve, reject) => {

        if (process.env.COMMANDES_REELLES !== 'true') {

            return reject(new Error(
                'Commandes physiques verrouillées.'
            ));
        }

        if (
            !client ||
            !client.connected ||
            !etats.mqtt.abonne
        ) {

            return reject(new Error(
                'Communication MQTT indisponible.'
            ));
        }

        if (
            typeof topic !== 'string' ||
            typeof message !== 'string'
        ) {

            return reject(new Error(
                'Message MQTT invalide.'
            ));
        }

        client.publish(

            topic,

            message,

            {
                qos: 0,
                retain: false
            },

            erreur => {

                if (erreur) {

                    reject(erreur);

                } else {

                    resolve();
                }
            }
        );
    });
}

module.exports = {
    etats,
    demarrer,
    actualiser,
    publierCommande
};