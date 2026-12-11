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

    if (cible) {

        cible.style[propriete] =

            Number.isFinite(valeur)

                ? Math.max(
                    0,
                    Math.min(100, valeur)
                ) + '%'

                : '0%';
    }
}

function moteur(id, actif) {

    const cible = element(id);

    if (!cible) return;

    cible.textContent = actif === true

        ? 'ON'

        : actif === false
            ? 'OFF'
            : '--';

    cible.style.color = actif === true

        ? '#22c55e'

        : '#94a3b8';
}

// ============================================
// SOCKET.IO
// ============================================

socket.on('connect', () => {

    const cible = element('socket-status');

    if (cible) {

        cible.textContent = 'Socket.IO : connecté';

        cible.className = 'status-pill success';
    }
});

socket.on('disconnect', () => {

    const cible = element('socket-status');

    if (cible) {

        cible.textContent = 'Socket.IO : déconnecté';

        cible.className = 'status-pill danger';
    }

    const mqtt = element('mqtt-status');

    if (mqtt) {

        mqtt.textContent = 'MQTT : inconnu';

        mqtt.className = 'status-pill warning';
    }

    document.querySelectorAll('.indicator')
        .forEach(i => {

            i.className = 'indicator offline';
        });
});

// ============================================
// ACTUALISATION DES ETATS
// ============================================

socket.on('etats', data => {

    const ram = data.ram;
    const mel = data.melangeur;
    const bal = data.balance;
    const pm = data.powermeter;
    const asp = data.aspiration;

    // MQTT

    const mqtt = element('mqtt-status');

    if (mqtt) {

        const actif =
            data.mqtt?.connecte &&
            data.mqtt?.abonne;

        mqtt.textContent = data.simulation

            ? 'MQTT : désactivé'

            : actif
                ? 'MQTT : connecté'
                : 'MQTT : attente';

        mqtt.className = actif

            ? 'status-pill success'

            : 'status-pill warning';
    }

    // Panneau RAM

    texte('niveau-gb', mesure(ram.NIVGB, '%'));
    texte('niveau-pb', mesure(ram.NIVPB, '%'));

    barre('water-gb', ram.NIVGB, 'height');
    barre('water-pb', ram.NIVPB, 'height');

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

    // Mélangeur

    texte(
        'recette-active',

        mel.recette === null

            ? '--'

            : '#' + mel.recette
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

        mel.actif === true

            ? 'En cours'

            : mel.actif === false
                ? 'Terminée / arrêtée'
                : '--'
    );

    // Balance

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

    // Power Meter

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

    // Aspiration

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

    // Communications

    let connectes = 0;

    Object.entries(data.communications)
        .forEach(([nom, actif]) => {

            if (actif === true) {
                connectes++;
            }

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
                data.simulation

                    ? 'Communication simulée'

                    : reception

                        ? 'Dernière réception : ' +
                          new Date(reception)
                              .toLocaleString('fr-CA')

                        : 'Aucune réception connue';
        });

    texte(
        'communications-count',

        data.simulation

            ? connectes + ' / 6'

            : data.communications.balance === true

                ? 'Balance OK'

                : 'À confirmer'
    );

    // Alarmes

    texte(
        'alarmes-count',

        data.simulation

            ? data.alarmes.filter(
                a => !a.reconnue
              ).length

            : data.mqtt?.abonne

                ? data.alarmes.length

                : '--'
    );

    const liste = element('liste-alarmes');

    if (liste) {

        liste.replaceChildren();

        data.alarmes.forEach(alarme => {

            const ligne =
                document.createElement('div');

            ligne.className = 'device-row';

            const description =
                document.createElement('span');

            description.textContent =
                alarme.description;

            const statut =
                document.createElement('span');

            statut.className =
                'text-warning-custom';

            statut.textContent =
                alarme.reconnue

                    ? 'Reconnue'

                    : 'Signalée';

            ligne.append(
                description,
                statut
            );

            liste.appendChild(ligne);
        });

        if (data.alarmes.length === 0) {

            liste.textContent = data.simulation

                ? 'Aucune alarme simulée'

                : 'Aucune alarme reçue';
        }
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

const boutonMenu = element('menu-toggle');

if (boutonMenu) {

    boutonMenu.addEventListener('click', () => {

        element('sidebar')
            .classList.toggle('open');
    });
}