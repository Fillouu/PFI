const historiques = {

    balance: [],

    puissance: []
};

// ============================================
// LECTURE DES DONNEES
// ============================================

function lireEtat(objet, chemin) {

    return chemin.split('.').reduce(

        (valeur, cle) => valeur?.[cle],

        objet
    );
}

function afficherValeur(cible, valeur) {

    cible.style.color = '';

    if (valeur === null || valeur === undefined) {

        cible.textContent = '--';

        return;
    }

    if (typeof valeur === 'boolean') {

        const labels = (

            cible.dataset.boolean || 'ON|OFF'

        ).split('|');

        cible.textContent =

            valeur ? labels[0] : labels[1];

        cible.style.color =

            valeur ? '#22c55e' : '#94a3b8';

        return;
    }

    if (typeof valeur === 'number') {

        const unite = cible.dataset.unit || '';

        const decimales = Number(

            cible.dataset.decimals || 1
        );

        cible.textContent =

            valeur.toFixed(decimales) +

            (unite ? ' ' + unite : '');

        return;
    }

    cible.textContent = valeur;
}

// ============================================
// COMMANDES INDUSTRIELLES VERROUILLEES
// ============================================

function verrouillerCommandes() {

    document.querySelectorAll(

        '[data-command-form] input, ' +

        '[data-command-form] button, ' +

        '[data-command-form] select, ' +

        'button[data-module]'

    ).forEach(cible => {

        cible.disabled = true;
    });
}

verrouillerCommandes();

document.querySelectorAll(

    '[data-command-form] input[type="number"]'

).forEach(input => {

    input.value = '';

    input.removeAttribute('value');
});

document.querySelectorAll(

    '[data-command-form]'

).forEach(formulaire => {

    formulaire.addEventListener(

        'submit',

        evenement => evenement.preventDefault()
    );
});

// ============================================
// HISTORIQUES LOCAUX
// ============================================

function ajouterMesure(historique, valeur) {

    if (!Number.isFinite(valeur)) return;

    historique.push(valeur);

    if (historique.length > 60) {

        historique.shift();
    }
}

function dessinerGraphique(id, historique, unite) {

    const canvas = element(id);

    if (!canvas) return;

    const largeur = canvas.clientWidth;
    const hauteur = canvas.clientHeight;

    if (largeur < 100 || hauteur < 80) return;

    const ratio = window.devicePixelRatio || 1;

    canvas.width = largeur * ratio;
    canvas.height = hauteur * ratio;

    const ctx = canvas.getContext('2d');

    ctx.scale(ratio, ratio);

    ctx.clearRect(0, 0, largeur, hauteur);

    ctx.font = '12px system-ui';

    if (historique.length === 0) {

        ctx.fillStyle = '#94a3b8';

        ctx.textAlign = 'center';

        ctx.fillText(

            'En attente des mesures MQTT',

            largeur / 2,

            hauteur / 2
        );

        return;
    }

    const gauche = 75;
    const droite = 15;
    const haut = 15;
    const bas = 25;

    const zoneL = largeur - gauche - droite;

    const zoneH = hauteur - haut - bas;

    const minimum = Math.min(0, ...historique);

    const maximum = Math.max(

        minimum + 1,

        ...historique
    ) * 1.1;

    ctx.textAlign = 'left';

    for (let i = 0; i <= 5; i++) {

        const y = haut + zoneH * i / 5;

        const valeur =

            maximum -

            (maximum - minimum) * i / 5;

        ctx.strokeStyle = '#334155';

        ctx.lineWidth = 1;

        ctx.beginPath();

        ctx.moveTo(gauche, y);

        ctx.lineTo(largeur - droite, y);

        ctx.stroke();

        ctx.fillStyle = '#94a3b8';

        ctx.fillText(

            valeur.toFixed(1) + ' ' + unite,

            3,

            y + 4
        );
    }

    ctx.strokeStyle = '#38bdf8';

    ctx.lineWidth = 2;

    ctx.beginPath();

    historique.forEach((valeur, index) => {

        const x = gauche +

            zoneL * index /

            Math.max(1, historique.length - 1);

        const y = haut + zoneH -

            (valeur - minimum) /

            (maximum - minimum) * zoneH;

        if (index === 0) {

            ctx.moveTo(x, y);

        } else {

            ctx.lineTo(x, y);
        }
    });

    ctx.stroke();

    ctx.fillStyle = '#94a3b8';

    ctx.fillText(

        `${historique.length} échantillon(s)`,

        gauche,

        hauteur - 5
    );
}

// ============================================
// ACTUALISATION DES MODULES
// ============================================

socket.on('etats', data => {

    verrouillerCommandes();

    // Valeurs génériques

    document.querySelectorAll('[data-state]')
        .forEach(cible => {

            afficherValeur(

                cible,

                lireEtat(
                    data,
                    cible.dataset.state
                )
            );
        });

    // Jauges Power Meter

    document.querySelectorAll('[data-gauge]')
        .forEach(jauge => {

            const valeur = lireEtat(

                data,

                jauge.dataset.gauge
            );

            const max = Number(
                jauge.dataset.max
            );

            const pourcentage =

                Number.isFinite(valeur) &&
                max > 0

                    ? Math.max(
                        0,
                        Math.min(
                            100,
                            valeur / max * 100
                        )
                    )

                    : 0;

            jauge.setAttribute(

                'stroke-dasharray',

                `${pourcentage} 100`
            );

            jauge.style.visibility =

                Number.isFinite(valeur)

                    ? 'visible'

                    : 'hidden';
        });

    // Réservoirs

    document.querySelectorAll('[data-hopper]')
        .forEach(reservoir => {

            const valeur = lireEtat(

                data,

                reservoir.dataset.hopper
            );

            const hauteur =

                Number.isFinite(valeur)

                    ? Math.max(
                        0,
                        Math.min(100, valeur)
                    ) * 1.4

                    : 0;

            reservoir.setAttribute(
                'y',
                150 - hauteur
            );

            reservoir.setAttribute(
                'height',
                hauteur
            );
        });

    // Moteurs

    document.querySelectorAll('[data-motor]')
        .forEach(moteur => {

            moteur.classList.toggle(

                'running',

                lireEtat(
                    data,
                    moteur.dataset.motor
                ) === true
            );
        });

    // Grafcet

    document.querySelectorAll('[data-grafcet]')
        .forEach(etape => {

            etape.classList.toggle(

                'active',

                etape.dataset.grafcet ===

                    data.aspiration.etape
            );
        });

    // Mélangeur

    for (let i = 0; i < 3; i++) {

        const quantite =
            data.melangeur.quantites[i];

        const dose =
            data.melangeur.doses[i];

        const progression =

            Number.isFinite(quantite) &&
            Number.isFinite(dose) &&
            quantite > 0

                ? dose / quantite * 100

                : null;

        barre(
            'dose-barre-' + i,
            progression
        );
    }

    const tableau = element('fifo-table');

    if (tableau) {

        tableau.replaceChildren();

        const ligne = tableau.insertRow();

        const cellule = ligne.insertCell();

        cellule.colSpan = 5;

        cellule.textContent =

            'État FIFO non publié par le contrôleur.';
    }

    // Balance

    texte('poids-brut', '--');

    const progressionBalance =

        Number.isFinite(data.balance.poids) &&
        Number.isFinite(data.balance.consigne) &&
        data.balance.consigne > 0

            ? data.balance.poids /

              data.balance.consigne * 100

            : null;

    barre(
        'balance-progression',
        progressionBalance
    );

    texte(

        'balance-progression',

        mesure(progressionBalance, '%', 0)
    );

    // Historique balance

    if (data.balance.valide) {

        ajouterMesure(

            historiques.balance,

            data.balance.poids
        );

    } else {

        historiques.balance.length = 0;
    }

    // Historique puissance
    // Conserver uniquement les changements observés.

    if (
        data.mqtt?.connecte &&
        Number.isFinite(data.powermeter.puissance)
    ) {

        const historique = historiques.puissance;

        if (
            historique[historique.length - 1] !==
            data.powermeter.puissance
        ) {

            ajouterMesure(

                historique,

                data.powermeter.puissance
            );
        }

    } else {

        historiques.puissance.length = 0;
    }

    dessinerGraphique(

        'graphique-balance',

        historiques.balance,

        'g'
    );

    dessinerGraphique(

        'graphique-puissance',

        historiques.puissance,

        'W'
    );
});

// ============================================
// PERTE DE CONNEXION
// ============================================

socket.on('disconnect', () => {

    verrouillerCommandes();

    document.querySelectorAll('[data-state]')
        .forEach(cible => {

            cible.textContent = '--';

            cible.style.color = '';
        });

    document.querySelectorAll(

        '[data-motor], [data-grafcet]'

    ).forEach(cible => {

        cible.classList.remove('running', 'active');
    });

    document.querySelectorAll('[data-gauge]')
        .forEach(cible => {

            cible.style.visibility = 'hidden';
        });

    document.querySelectorAll('[data-hopper]')
        .forEach(cible => {

            cible.setAttribute('height', 0);
        });

    ['0', '1', '2'].forEach(i => {

        barre('dose-barre-' + i, null);
    });

    barre('balance-progression', null);

    texte('balance-progression', '--');

    element('fifo-table')?.replaceChildren();

    historiques.balance.length = 0;

    historiques.puissance.length = 0;

    dessinerGraphique(

        'graphique-balance',

        historiques.balance,

        'g'
    );

    dessinerGraphique(

        'graphique-puissance',

        historiques.puissance,

        'W'
    );
});

// ============================================
// REDIMENSIONNEMENT
// ============================================

window.addEventListener('resize', () => {

    dessinerGraphique(

        'graphique-balance',

        historiques.balance,

        'g'
    );

    dessinerGraphique(

        'graphique-puissance',

        historiques.puissance,

        'W'
    );
});

dessinerGraphique(
    'graphique-balance',
    historiques.balance,
    'g'
);

dessinerGraphique(
    'graphique-puissance',
    historiques.puissance,
    'W'
);