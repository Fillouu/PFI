// ============================================
// PFI - RAM CONTROL
// Gestion commune des modules
// ============================================

let derniersEtats = null;

const historiques = {
    balance: [],
    puissance: []
};

// ============================================
// Lecture des états
// ============================================

function lireEtat(objet, chemin) {
    return chemin.split('.').reduce(
        (valeur, cle) => valeur?.[cle],
        objet
    );
}

function afficherValeur(element, valeur) {

    if (valeur === undefined || valeur === null) {
        element.textContent = '--';
        return;
    }

    if (typeof valeur === 'boolean') {

        const labels = (
            element.dataset.boolean || 'ON|OFF'
        ).split('|');

        element.textContent = valeur
            ? labels[0]
            : labels[1];

        element.style.color = valeur
            ? '#22c55e'
            : '#94a3b8';

        return;
    }

    if (typeof valeur === 'number') {

        const decimales = Number(
            element.dataset.decimals || 1
        );

        const unite = element.dataset.unit || '';

        element.textContent =
            valeur.toFixed(decimales) +
            (unite ? ' ' + unite : '');

        return;
    }

    element.textContent = valeur;
}

// ============================================
// Notifications
// ============================================

function notification(message, succes) {

    let zone = document.getElementById(
        'notification-zone'
    );

    if (!zone) {

        zone = document.createElement('div');

        zone.id = 'notification-zone';

        document.body.appendChild(zone);
    }

    const boite = document.createElement('div');

    boite.className = succes
        ? 'notification success'
        : 'notification error';

    boite.textContent = message;

    zone.appendChild(boite);

    setTimeout(() => {
        boite.remove();
    }, 4000);
}

// ============================================
// Envoi des commandes
// ============================================

function envoyerCommande(module, action, valeur) {

    if (!socket.connected) {

        notification(
            'Serveur déconnecté.',
            false
        );

        return;
    }

    socket.timeout(3000).emit(
        'commande',
        { module, action, valeur },

        (erreur, reponse) => {

            if (erreur) {

                notification(
                    'Aucune réponse du serveur.',
                    false
                );

                return;
            }

            notification(
                reponse.message,
                reponse.succes
            );
        }
    );
}

// ============================================
// Boutons de commande
// ============================================

document.querySelectorAll(
    'button[data-module][data-action]'
).forEach(bouton => {

    bouton.addEventListener('click', () => {

        try {

            const valeur = JSON.parse(
                bouton.dataset.value || 'null'
            );

            envoyerCommande(
                bouton.dataset.module,
                bouton.dataset.action,
                valeur
            );

        } catch {

            notification(
                'Commande invalide.',
                false
            );
        }
    });
});

// ============================================
// Formulaires dynamiques
// ============================================

document.querySelectorAll(
    '[data-command-form]'
).forEach(formulaire => {

    formulaire.addEventListener('submit', evenement => {

        evenement.preventDefault();

        if (!formulaire.reportValidity()) {
            return;
        }

        const donnees = new FormData(formulaire);

        let valeur;

        switch (formulaire.dataset.format) {

            case 'pid':

                valeur = {
                    kp: Number(donnees.get('kp')),
                    ki: Number(donnees.get('ki')),
                    kd: Number(donnees.get('kd'))
                };

                break;

            case 'recette':

                valeur = ['A', 'B', 'C'].map(
                    lettre => Number(donnees.get(lettre))
                );

                break;

            default:

                valeur = Number(donnees.get('valeur'));
        }

        envoyerCommande(
            formulaire.dataset.module,
            formulaire.dataset.action,
            valeur
        );
    });
});

// ============================================
// Activation des modes
// ============================================

function actualiserModes(data) {

    document.querySelectorAll(
        '[data-mode-section]'
    ).forEach(section => {

        const [module, mode] =
            section.dataset.modeSection.split('.');

        const modeActuel = module === 'ram'
            ? data.ram.MODE
            : data.melangeur.mode;

        const actif =
            modeActuel === mode && socket.connected;

        section.classList.toggle(
            'section-disabled',
            !actif
        );

        section.querySelectorAll(
            'input, button, select'
        ).forEach(element => {

            element.disabled = !actif;
        });
    });

    document.querySelectorAll(
        'button[data-action="MODE"], button[data-action="mode"]'
    ).forEach(bouton => {

        const modeActuel =
            bouton.dataset.module === 'ram'
                ? data.ram.MODE
                : data.melangeur.mode;

        const modeBouton = JSON.parse(
            bouton.dataset.value
        );

        bouton.classList.toggle(
            'active',
            modeActuel === modeBouton
        );
    });
}

// ============================================
// File FIFO
// ============================================

function actualiserFIFO(melangeur) {

    const tableau = document.getElementById(
        'fifo-table'
    );

    if (!tableau) return;

    tableau.replaceChildren();

    if (melangeur.file.length === 0) {

        const ligne = tableau.insertRow();
        const cellule = ligne.insertCell();

        cellule.colSpan = 5;
        cellule.textContent = 'Aucune recette en attente';

        return;
    }

    melangeur.file.forEach(recette => {

        const total = recette.quantites.reduce(
            (a, b) => a + b,
            0
        );

        const ligne = tableau.insertRow();

        [
            '#' + recette.id,
            ...recette.quantites.map(v => v + ' g'),
            total + ' g'
        ].forEach(valeur => {

            ligne.insertCell().textContent = valeur;
        });
    });
}

// ============================================
// Graphiques
// ============================================

function ajouterMesure(historique, valeur) {

    if (!Number.isFinite(valeur)) return;

    historique.push(valeur);

    if (historique.length > 60) {
        historique.shift();
    }
}

function dessinerGraphique(id, historique, unite) {

    const canvas = document.getElementById(id);

    if (!canvas || historique.length === 0) {
        return;
    }

    const largeur = canvas.clientWidth;
    const hauteur = canvas.clientHeight;

    if (largeur < 80 || hauteur < 60) return;

    const ratio = window.devicePixelRatio || 1;

    canvas.width = largeur * ratio;
    canvas.height = hauteur * ratio;

    const ctx = canvas.getContext('2d');

    ctx.scale(ratio, ratio);
    ctx.clearRect(0, 0, largeur, hauteur);

    const marge = {
        gauche: 65,
        droite: 15,
        haut: 15,
        bas: 30
    };

    const zoneL =
        largeur - marge.gauche - marge.droite;

    const zoneH =
        hauteur - marge.haut - marge.bas;

    if (zoneL <= 0 || zoneH <= 0) return;

    const maximum = Math.max(
        1,
        ...historique
    ) * 1.15;

    const minimum = 0;

    ctx.font = '11px system-ui';

    // Grille horizontale

    for (let i = 0; i <= 5; i++) {

        const y = marge.haut + zoneH * i / 5;

        const valeur =
            maximum - (maximum - minimum) * i / 5;

        ctx.strokeStyle = '#334155';
        ctx.lineWidth = 1;

        ctx.beginPath();

        ctx.moveTo(marge.gauche, y);

        ctx.lineTo(
            largeur - marge.droite,
            y
        );

        ctx.stroke();

        ctx.fillStyle = '#94a3b8';

        ctx.fillText(
            valeur.toFixed(1) + ' ' + unite,
            3,
            y + 4
        );
    }

    // Courbe

    ctx.strokeStyle = '#38bdf8';
    ctx.lineWidth = 2;

    ctx.beginPath();

    historique.forEach((valeur, i) => {

        const x = marge.gauche +
            zoneL * (59 - historique.length + 1 + i) / 59;

        const y = marge.haut + zoneH -
            ((valeur - minimum) /
            (maximum - minimum)) * zoneH;

        if (i === 0) {
            ctx.moveTo(x, y);
        } else {
            ctx.lineTo(x, y);
        }
    });

    ctx.stroke();

    ctx.fillStyle = '#94a3b8';

    ctx.fillText(
        'Il y a 59 s',
        marge.gauche,
        hauteur - 8
    );

    ctx.textAlign = 'right';

    ctx.fillText(
        'Maintenant',
        largeur - marge.droite,
        hauteur - 8
    );

    ctx.textAlign = 'left';
}

// ============================================
// Actualisation générale
// ============================================

socket.on('etats', data => {

    derniersEtats = data;

    // Valeurs génériques

    document.querySelectorAll(
        '[data-state]'
    ).forEach(element => {

        const valeur = lireEtat(
            data,
            element.dataset.state
        );

        afficherValeur(element, valeur);
    });

    // Jauges électriques

    document.querySelectorAll(
        '[data-gauge]'
    ).forEach(jauge => {

        const valeur = lireEtat(
            data,
            jauge.dataset.gauge
        );

        const max = Number(jauge.dataset.max);

        if (!Number.isFinite(valeur) || max <= 0) {
            return;
        }

        const pourcentage = Math.max(
            0,
            Math.min(100, valeur / max * 100)
        );

        jauge.setAttribute(
            'stroke-dasharray',
            `${pourcentage} 100`
        );
    });

    // Réservoirs du Granudoseur

    document.querySelectorAll(
        '[data-hopper]'
    ).forEach(reservoir => {

        const valeur = lireEtat(
            data,
            reservoir.dataset.hopper
        );

        if (!Number.isFinite(valeur)) return;

        const hauteur = Math.max(
            0,
            Math.min(100, valeur)
        ) * 1.4;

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

    document.querySelectorAll(
        '[data-motor]'
    ).forEach(moteur => {

        const actif = lireEtat(
            data,
            moteur.dataset.motor
        );

        moteur.classList.toggle(
            'running',
            actif === true
        );
    });

    // Étapes Grafcet

    document.querySelectorAll(
        '[data-grafcet]'
    ).forEach(etape => {

        etape.classList.toggle(
            'active',
            etape.dataset.grafcet ===
            data.aspiration.etape
        );
    });

    // Progression des ingrédients

    data.melangeur.quantites.forEach(
        (quantite, i) => {

            const dose = data.melangeur.doses[i];

            const progression =
                Number.isFinite(quantite) &&
                Number.isFinite(dose)

                    ? quantite > 0
                        ? dose / quantite * 100
                        : 100

                    : null;

            barre(
                'dose-barre-' + i,
                progression
            );
        }
    );

    actualiserFIFO(data.melangeur);

    // Balance

    texte(
        'poids-brut',
        nombre(
            data.balance.poids +
            data.balance.tare
        ) + ' g'
    );

    const progressionBalance =
        Number.isFinite(data.balance.poids) &&
        data.balance.consigne > 0
            ? Math.min(
                100,
                data.balance.poids /
                data.balance.consigne * 100
            )
            : 0;

    barre(
        'balance-progression',
        progressionBalance
    );

    texte(
        'balance-progression',
        nombre(progressionBalance, 0) + ' %'
    );

    // Historique

    ajouterMesure(
        historiques.balance,
        data.balance.poids
    );

    ajouterMesure(
        historiques.puissance,
        data.powermeter.puissance
    );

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

    // Modes

    actualiserModes(data);
});

// ============================================
// Gestion des pertes de connexion
// ============================================

socket.on('disconnect', () => {

    document.querySelectorAll(
        '[data-state]'
    ).forEach(element => {

        element.textContent = '--';
        element.style.color = '';
    });

    document.querySelectorAll(
        '[data-command-form] input, ' +
        '[data-command-form] button, ' +
        'button[data-module]'
    ).forEach(element => {

        element.disabled = true;
    });

    document.querySelectorAll(
        '[data-motor], [data-grafcet]'
    ).forEach(element => {

        element.classList.remove(
            'running',
            'active'
        );
    });

    const ids = [
        'niveau-gb', 'niveau-pb',
        'pump-status', 'temperature-pb',
        'valve-gb', 'valve-pb',
        'ram-mode', 'recette-active',
        'recette-progression',
        'moteur-a', 'moteur-b', 'moteur-c',
        'poids-balance', 'tare-balance',
        'consigne-balance', 'poids-brut',
        'tension', 'courant',
        'puissance', 'energie',
        'etape-gpn', 'fifo-count',
        'reservoir-A', 'reservoir-B', 'reservoir-C',
        'communications-count', 'production',
        'alarmes-count', 'balance-progression'
    ];

    ids.forEach(id => texte(id, '--'));

    document.getElementById('pump')
        ?.classList.remove('running');

    document.querySelectorAll(
        '.water, .progress-bar'
    ).forEach(element => {

        if (element.classList.contains('water')) {
            element.style.height = '0%';
        } else {
            element.style.width = '0%';
        }
    });

    document.querySelectorAll('[data-gauge]')
        .forEach(jauge => {

            jauge.setAttribute(
                'stroke-dasharray',
                '0 100'
            );
        });

    document.querySelectorAll('[data-hopper]')
        .forEach(reservoir => {

            reservoir.setAttribute('height', 0);
            reservoir.setAttribute('y', 150);
        });

    document.getElementById('fifo-table')
        ?.replaceChildren();

    document.getElementById('liste-alarmes')
        ?.replaceChildren();
});

socket.on('connect', () => {

    document.querySelectorAll(
        '[data-command-form] input, ' +
        '[data-command-form] button, ' +
        'button[data-module]'
    ).forEach(element => {

        element.disabled = false;
    });

    if (derniersEtats) {
        actualiserModes(derniersEtats);
    }
});

// ============================================
// Redimensionnement des graphiques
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

// ============================================
// VERROUILLAGE DES COMMANDES REELLES
// ============================================

function verrouillerCommandes() {

    document.querySelectorAll(

        '[data-command-form] input, ' +

        '[data-command-form] button, ' +

        '[data-command-form] select, ' +

        'button[data-module]'

    ).forEach(element => {

        element.disabled = true;
    });
}

verrouillerCommandes();

socket.on('connect', () => {

    // Attendre les nouveaux états du serveur.

    verrouillerCommandes();
});

socket.on('etats', data => {

    if (data.commandesAutorisees !== true) {

        verrouillerCommandes();
    }

    // Ne pas afficher de progression fictive.

    if (!data.simulation) {

        ['0', '1', '2'].forEach(i => {

            barre('dose-barre-' + i, null);
        });

        texte('poids-brut', '--');

        texte('balance-progression', '--');

        barre('balance-progression', null);

        const tableau = document.getElementById(
            'fifo-table'
        );

        if (tableau) {

            tableau.replaceChildren();

            const ligne = tableau.insertRow();

            const cellule = ligne.insertCell();

            cellule.colSpan = 5;

            cellule.textContent =
                'État FIFO non publié par le contrôleur.';
        }
    }
});