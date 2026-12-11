const socket = io();

function element(id) {
    return document.getElementById(id);
}

function texte(id, valeur) {
    const cible = element(id);

    if (cible) {
        cible.textContent = valeur;
    }
}

function nombre(valeur, decimales = 1) {
    return Number.isFinite(valeur)
        ? valeur.toFixed(decimales)
        : '--';
}

function barre(id, valeur, propriete = 'width') {
    const cible = element(id);

    if (cible && Number.isFinite(valeur)) {
        cible.style[propriete] =
            Math.max(0, Math.min(100, valeur)) + '%';
    }
}

function moteur(id, actif) {
    const cible = element(id);

    if (!cible) return;

    cible.textContent = actif ? 'ON' : 'OFF';

    cible.style.color = actif
        ? '#22c55e'
        : '#94a3b8';
}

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

    document.querySelectorAll('.indicator').forEach(i => {
        i.className = 'indicator offline';
    });
});

socket.on('etats', (data) => {

    const ram = data.ram;
    const melangeur = data.melangeur;
    const balance = data.balance;
    const puissance = data.powermeter;
    const aspiration = data.aspiration;

    // Panneau RAM

    texte('niveau-gb', nombre(ram.NIVGB) + ' %');
    texte('niveau-pb', nombre(ram.NIVPB) + ' %');

    barre('water-gb', ram.NIVGB, 'height');
    barre('water-pb', ram.NIVPB, 'height');

    texte('temperature-pb', nombre(ram.TMPPB) + ' °C');
    texte('valve-gb', nombre(ram.VALVEGB) + ' %');
    texte('valve-pb', nombre(ram.VALVEPB) + ' %');

    texte('ram-mode', ram.MODE);

    moteur('pump-status', ram.POMPE);

    const pompe = element('pump');

    if (pompe) {
        pompe.classList.toggle('running', ram.POMPE);
    }

    // Mélangeur

    texte('recette-active', '#' + melangeur.recette);

    texte(
        'recette-progression',
        nombre(melangeur.progression, 0) + ' %'
    );

    barre('recette-barre', melangeur.progression);

    moteur('moteur-a', melangeur.moteurA);
    moteur('moteur-b', melangeur.moteurB);
    moteur('moteur-c', melangeur.moteurC);

    texte('fifo-count', melangeur.fifo);

    texte(
        'production',
        melangeur.actif ? 'En cours' : 'Arrêtée'
    );

    // Balance

    texte('poids-balance', nombre(balance.poids) + ' g');
    texte('tare-balance', nombre(balance.tare) + ' g');

    texte(
        'consigne-balance',
        nombre(balance.consigne) + ' g'
    );

    // Power Meter

    texte('tension', nombre(puissance.tension) + ' V');
    texte('courant', nombre(puissance.courant, 2) + ' A');
    texte('puissance', nombre(puissance.puissance) + ' W');
    texte('energie', nombre(puissance.energie, 3) + ' kWh');

    // Aspiration

    ['A', 'B', 'C'].forEach(lettre => {

        const niveau = aspiration['niveau' + lettre];

        texte(
            'reservoir-' + lettre,
            nombre(niveau, 0) + ' %'
        );

        barre('barre-' + lettre, niveau);

    });

    texte('etape-gpn', aspiration.etape);

    // Communications

    let connectes = 0;

    Object.entries(data.communications).forEach(
        ([nom, actif]) => {

            if (actif) connectes++;

            const indicateur = element('com-' + nom);

            if (indicateur) {
                indicateur.className = actif
                    ? 'indicator online'
                    : 'indicator offline';

                indicateur.title = actif
                    ? 'Connexion simulée'
                    : 'Hors ligne';
            }

        }
    );

    texte('communications-count', connectes + ' / 6');

    // Alarmes

    texte(
        'alarmes-count',
        data.alarmes.filter(a => !a.reconnue).length
    );

    const liste = element('liste-alarmes');

    if (liste) {
        liste.replaceChildren();

        data.alarmes.forEach(alarme => {

            const ligne = document.createElement('div');

            ligne.className = 'device-row';

            const description = document.createElement('span');

            description.textContent = alarme.description;

            const statut = document.createElement('span');

            statut.className = 'text-warning-custom';

            statut.textContent = alarme.reconnue
                ? 'Reconnue'
                : 'Active';

            ligne.append(description, statut);
            liste.appendChild(ligne);

        });
    }
});

// Horloge

function actualiserHorloge() {
    texte(
        'clock',
        new Date().toLocaleString('fr-CA')
    );
}

actualiserHorloge();

setInterval(actualiserHorloge, 1000);

// Menu mobile

const boutonMenu = element('menu-toggle');

if (boutonMenu) {
    boutonMenu.addEventListener('click', () => {
        element('sidebar').classList.toggle('open');
    });
}
