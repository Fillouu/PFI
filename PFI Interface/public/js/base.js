const socket = io();

function element(id) {

    return document.getElementById(id);
}

function texte(id, valeur) {

    const cible = element(id);

    if (cible) {

        cible.textContent = valeur ?? '--';
    }
}

function nombre(valeur, decimales = 1) {

    return Number.isFinite(valeur)

        ? valeur.toFixed(decimales)

        : '--';
}

function mesure(valeur, unite, decimales = 1) {

    return Number.isFinite(valeur)

        ? nombre(valeur, decimales) + ' ' + unite

        : '--';
}

function barre(id, valeur, propriete = 'width') {

    const cible = element(id);

    if (!cible) return;

    const valide = Number.isFinite(valeur);

    cible.style[propriete] = valide

        ? Math.max(
            0,
            Math.min(100, valeur)
        ) + '%'

        : '0%';

    cible.style.visibility =

        valide ? 'visible' : 'hidden';
}

function moteur(id, actif) {

    const cible = element(id);

    if (!cible) return;

    cible.textContent =

        actif === true ? 'ON' :

        actif === false ? 'OFF' : '--';

    cible.style.color =

        actif === true
            ? '#22c55e'
            : '#94a3b8';
}

function statut(id, message, couleur) {

    const cible = element(id);

    if (!cible) return;

    cible.textContent = message;

    cible.className =
        'status-pill ' + couleur;
}

// ============================================
// CONNEXION SOCKET.IO
// ============================================

socket.on('connect', () => {

    statut(

        'socket-status',

        'Socket.IO : connecté',

        'success'
    );
});

socket.on('disconnect', () => {

    statut(

        'socket-status',

        'Socket.IO : déconnecté',

        'danger'
    );

    statut(

        'mqtt-status',

        'MQTT : inconnu',

        'warning'
    );

    [
        'niveau-gb',
        'niveau-pb',
        'temperature-pb',
        'valve-gb',
        'valve-pb',
        'ram-mode',
        'pump-status',
        'recette-active',
        'recette-progression',
        'moteur-a',
        'moteur-b',
        'moteur-c',
        'fifo-count',
        'poids-balance',
        'tare-balance',
        'consigne-balance',
        'tension',
        'courant',
        'puissance',
        'energie',
        'etape-gpn',
        'reservoir-A',
        'reservoir-B',
        'reservoir-C',
        'communications-count',
        'production',
        'alarmes-count'

    ].forEach(id => texte(id, '--'));

    barre('water-gb', null, 'height');
    barre('water-pb', null, 'height');
    barre('recette-barre', null);

    ['A', 'B', 'C'].forEach(lettre => {

        barre('barre-' + lettre, null);
    });

    document.querySelectorAll('.indicator')
        .forEach(i => {

            i.className = 'indicator';

            i.title = 'Communication inconnue';
        });

    element('pump')?.classList.remove('running');

    if (element('liste-alarmes')) {

        element('liste-alarmes').textContent =

            'État des alarmes indisponible.';
    }
});

// ============================================
// RECEPTION DES ETATS MQTT
// ============================================

socket.on('etats', data => {

    const ram = data.ram;
    const mel = data.melangeur;
    const bal = data.balance;
    const pm = data.powermeter;
    const asp = data.aspiration;

    // MQTT

    if (data.mqtt?.connecte && data.mqtt?.abonne) {

        statut(

            'mqtt-status',

            'MQTT : connecté',

            'success'
        );

    } else if (data.mqtt?.connecte) {

        statut(

            'mqtt-status',

            'MQTT : abonnement en attente',

            'warning'
        );

    } else {

        statut(

            'mqtt-status',

            'MQTT : déconnecté',

            'danger'
        );
    }

    // PANNEAU RAM

    texte(
        'niveau-gb',
        mesure(ram.NIVGB, '%')
    );

    texte(
        'niveau-pb',
        mesure(ram.NIVPB, '%')
    );

    barre(
        'water-gb',
        ram.NIVGB,
        'height'
    );

    barre(
        'water-pb',
        ram.NIVPB,
        'height'
    );

    texte(
        'temperature-pb',
        mesure(ram.TMPPB, '°C')
    );

    texte(
        'valve-gb',
        mesure(ram.VALVEGB, '%')
    );

    texte(
        'valve-pb',
        mesure(ram.VALVEPB, '%')
    );

    texte('ram-mode', ram.MODE);

    moteur('pump-status', ram.POMPE);

    element('pump')?.classList.toggle(

        'running',

        ram.POMPE === true
    );

    // MELANGEUR

    texte(
        'recette-active',

        mel.recette
            ? '#' + mel.recette
            : '--'
    );

    texte(
        'recette-progression',
        mesure(mel.progression, '%', 0)
    );

    barre(
        'recette-barre',
        mel.progression
    );

    moteur('moteur-a', mel.moteurA);
    moteur('moteur-b', mel.moteurB);
    moteur('moteur-c', mel.moteurC);

    texte('fifo-count', mel.fifo);

    texte(

        'production',

        mel.statut === 'PROCESSING'
            ? 'En cours'
            : mel.statut === 'FINISHED'
                ? 'Terminée'
                : '--'
    );

    // BALANCE

    texte(
        'poids-balance',
        mesure(bal.poids, 'g')
    );

    texte(
        'tare-balance',
        mesure(bal.tare, 'g')
    );

    texte(
        'consigne-balance',
        mesure(bal.consigne, 'g')
    );

    // POWER METER

    texte(
        'tension',
        mesure(pm.tension, 'V')
    );

    texte(
        'courant',
        mesure(pm.courant, 'A', 2)
    );

    texte(
        'puissance',
        mesure(pm.puissance, 'W')
    );

    texte(
        'energie',
        mesure(pm.energie, 'kWh', 3)
    );

    // ASPIRATION

    ['A', 'B', 'C'].forEach(lettre => {

        const niveau =
            asp['niveau' + lettre];

        texte(
            'reservoir-' + lettre,
            mesure(niveau, '%', 0)
        );

        barre(
            'barre-' + lettre,
            niveau
        );
    });

    texte('etape-gpn', asp.etape);

    // COMMUNICATIONS

    Object.entries(data.communications)
        .forEach(([nom, actif]) => {

            const indicateur =
                element('com-' + nom);

            if (!indicateur) return;

            indicateur.className =

                actif === true

                    ? 'indicator online'

                    : actif === false

                        ? 'indicator offline'

                        : 'indicator';

            const reception =
                data.receptions?.[nom];

            indicateur.title =

                reception

                    ? 'Dernière réception MQTT : ' +

                      new Date(reception)
                          .toLocaleString('fr-CA')

                    : 'Aucune réception connue';
        });

    texte(

        'communications-count',

        data.communications.balance === true

            ? 'Balance OK'

            : 'À confirmer'
    );

    // ALARMES

    texte(

        'alarmes-count',

        data.mqtt?.abonne

            ? data.alarmes.length

            : '--'
    );

    const liste = element('liste-alarmes');

    if (liste) {

        liste.replaceChildren();

        if (!data.mqtt?.abonne) {

            liste.textContent =
                'En attente des alarmes MQTT.';

            return;
        }

        if (data.alarmes.length === 0) {

            liste.textContent =
                'Aucune alarme reçue.';

            return;
        }

        data.alarmes.forEach(alarme => {

            const ligne =
                document.createElement('div');

            ligne.className = 'device-row';

            const description =
                document.createElement('span');

            description.textContent =
                alarme.description;

            const etat =
                document.createElement('span');

            etat.className =
                'text-warning-custom';

            etat.textContent = 'Signalée';

            ligne.append(description, etat);

            liste.appendChild(ligne);
        });
    }
});

// ============================================
// HORLOGE
// ============================================

function actualiserHorloge() {

    texte(

        'clock',

        new Date().toLocaleString('fr-CA')
    );
}

actualiserHorloge();

setInterval(actualiserHorloge, 1000);

// ============================================
// MENU MOBILE
// ============================================

element('menu-toggle')?.addEventListener(

    'click',

    () => {

        element('sidebar')
            ?.classList.toggle('open');
    }
);