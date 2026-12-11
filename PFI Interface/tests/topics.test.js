const test = require('node:test');
const assert = require('node:assert/strict');

const {
    encoderCommande
} = require('../services/commandes');

// ============================================
// PANNEAU RAM
// ============================================

test('Mode automatique RAM', () => {
    const c = encoderCommande('ram', 'MODE', 'AUTO');

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/MODE');
    assert.equal(c.message, 'auto');
});

test('Mode manuel RAM', () => {
    const c = encoderCommande('ram', 'MODE', 'MANUEL');

    assert.equal(c.message, 'manuel');
});

test('Consigne grand bassin', () => {
    const c = encoderCommande('ram', 'consigneGB', 65);

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/CONSNIVGB');
    assert.equal(c.message, '65');
});

test('Consigne petit bassin', () => {
    const c = encoderCommande('ram', 'consignePB', 50);

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/CONSNIVPB');
    assert.equal(c.message, '50');
});

test('Consigne hors limites refusée', () => {
    assert.throws(() => {
        encoderCommande('ram', 'consigneGB', 101);
    });
});

test('Consigne décimale refusée', () => {
    assert.throws(() => {
        encoderCommande('ram', 'consigneGB', 25.5);
    });
});

test('Température valide', () => {
    const c = encoderCommande(
        'ram', 'consigneTemperature', 25
    );

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/CONSTMPPB');
    assert.equal(c.message, '25');
});

test('Température hors limites refusée', () => {
    assert.throws(() => {
        encoderCommande(
            'ram', 'consigneTemperature', 60
        );
    });
});

test('Démarrage pompe', () => {
    const c = encoderCommande('ram', 'POMPE', true);

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/POMPE');
    assert.equal(c.message, 'on');
});

test('Arrêt pompe', () => {
    const c = encoderCommande('ram', 'POMPE', false);

    assert.equal(c.message, 'off');
});

test('Commande valve GB', () => {
    const c = encoderCommande('ram', 'VALVEGB', 50);

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/VALVEGB');
    assert.equal(c.message, '50');
});

test('Commande valve PB', () => {
    const c = encoderCommande('ram', 'VALVEPB', 25);

    assert.equal(c.topic, 'RAM/PANNEAU/CMD/VALVEPB');
    assert.equal(c.message, '25');
});

// ============================================
// MELANGEUR
// ============================================

test('Commande moteur mélangeur', () => {
    const c = encoderCommande(
        'melangeur', 'moteurA', false
    );

    assert.equal(c.topic, 'RAM/MELANGEUR/CMD/MOTA');
    assert.equal(c.message, 'off');
});

test('Encodage recette', () => {
    const c = encoderCommande(
        'melangeur',
        'ajouterRecette',
        [100, 150, 200]
    );

    assert.equal(c.topic, 'RAM/MELANGEUR/CMD/RECETTE');
    assert.equal(c.message, '100-150-200');
});

test('Recette vide refusée', () => {
    assert.throws(() => {
        encoderCommande(
            'melangeur',
            'ajouterRecette',
            [0, 0, 0]
        );
    });
});

test('Démarrage recette', () => {
    const c = encoderCommande(
        'melangeur', 'demarrer', null
    );

    assert.equal(
        c.topic,
        'RAM/MELANGEUR/CMD/RECETTEGO'
    );

    assert.equal(c.message, 'go');
});

test('Suspension recette', () => {
    const c = encoderCommande(
        'melangeur', 'arret', null
    );

    assert.equal(c.message, 'stop');
});

test('Abandon recette', () => {
    const c = encoderCommande(
        'melangeur', 'flush', null
    );

    assert.equal(c.message, 'flush');
});

// ============================================
// ALARMES
// ============================================

test('Reconnaissance alarme RAM', () => {
    const c = encoderCommande(
        'alarmes',
        'reconnaitre',
        'ALR_GB_NIV_MAX'
    );

    assert.equal(
        c.topic,
        'RAM/ALARMES/ETATS/ALR_GB_NIV_MAX'
    );

    assert.equal(c.message, 'ACK');

    assert.equal(
        c.permission,
        'alarmes_reconnaissance'
    );
});

test('Seuil alarme GB', () => {
    const c = encoderCommande(
        'alarmes', 'seuilGB', 80
    );

    assert.equal(
        c.topic,
        'RAM/ALARMES/CMD/NIVLHGB'
    );

    assert.equal(c.message, '80');
});

// ============================================
// SECURITE
// ============================================

test('Module inconnu refusé', () => {
    assert.throws(() => {
        encoderCommande(
            'inconnu', 'demarrer', true
        );
    });
});

test('Topic arbitraire refusé', () => {
    assert.throws(() => {
        encoderCommande('ram', 'RAM/#', true);
    });
});

test('Réglage PID MQTT non disponible', () => {
    assert.throws(() => {
        encoderCommande(
            'ram',
            'gainsGB',
            { kp: 2, ki: 0.2, kd: 1 }
        );
    });
});