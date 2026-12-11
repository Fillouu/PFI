require('dotenv').config();

const express = require('express');
const http = require('http');
const path = require('path');
const { Server } = require('socket.io');

const app = express();
const server = http.createServer(app);
const io = new Server(server);

const PORT = Number(process.env.PORT || 3000);
const HOST = process.env.HOST || '127.0.0.1';

const SIMULATION =
    process.env.SIMULATION === 'true';

// Accès local obligatoire jusqu'à
// l'intégration de l'authentification.

if (HOST !== '127.0.0.1') {

    throw new Error(
        'Accès réseau non autorisé avant authentification.'
    );
}

// ============================================
// CHOIX DU MODE
// ============================================

const systeme = SIMULATION

    ? require('./services/simulation')

    : require('./services/mqtt');

if (!SIMULATION) {

    systeme.demarrer();
}

// ============================================
// CONFIGURATION EXPRESS
// ============================================

app.set('view engine', 'ejs');

app.set(
    'views',
    path.join(__dirname, 'views')
);

app.use(express.json());

app.use(
    express.urlencoded({ extended: false })
);

app.use(
    express.static(
        path.join(__dirname, 'public')
    )
);

app.use(
    '/bootstrap',

    express.static(
        path.join(
            __dirname,
            'node_modules/bootstrap/dist'
        )
    )
);

app.use(
    '/icons',

    express.static(
        path.join(
            __dirname,
            'node_modules/bootstrap-icons/font'
        )
    )
);

// ============================================
// VARIABLES EJS
// ============================================

app.locals.simulation = SIMULATION;

app.locals.utilisateur = {
    nom: SIMULATION
        ? 'Administrateur DEMO'
        : 'Consultation locale',

    role: SIMULATION
        ? 'Administrateur simulé'
        : 'Lecture seule'
};

app.locals.menu = [

    {
        url: '/',
        nom: 'Tableau de bord',
        icone: 'speedometer2'
    },

    {
        url: '/panneau',
        nom: 'Panneau RAM',
        icone: 'droplet'
    },

    {
        url: '/melangeur',
        nom: 'Mélangeur',
        icone: 'gear'
    },

    {
        url: '/aspiration',
        nom: 'Aspiration',
        icone: 'fan'
    },

    {
        url: '/balance',
        nom: 'Balance',
        icone: 'box-seam'
    },

    {
        url: '/powermeter',
        nom: 'Power Meter',
        icone: 'lightning-charge'
    },

    {
        url: '/camera',
        nom: 'Caméra',
        icone: 'camera-video'
    },

    {
        url: '/eclairage',
        nom: 'Éclairage Hue',
        icone: 'lightbulb'
    },

    {
        url: '/alarmes',
        nom: 'Alarmes',
        icone: 'bell'
    },

    {
        url: '/journal',
        nom: 'Journal',
        icone: 'journal-text'
    },

    {
        url: '/utilisateurs',
        nom: 'Utilisateurs',
        icone: 'people'
    }
];

// ============================================
// ROUTES
// ============================================

const pages = [

    ['/', 'Tableau de bord', 'index'],

    ['/panneau', 'Panneau RAM', 'panneau'],

    ['/melangeur', 'Mélangeur', 'melangeur'],

    ['/aspiration', 'Aspiration', 'aspiration'],

    ['/balance', 'Balance', 'balance'],

    ['/powermeter', 'Power Meter', 'powermeter'],

    ['/camera', 'Caméra', 'camera'],

    ['/eclairage', 'Éclairage Hue', 'eclairage'],

    ['/alarmes', 'Alarmes', 'alarmes'],

    ['/journal', 'Journal', 'journal'],

    ['/utilisateurs', 'Utilisateurs', 'utilisateurs']
];

pages.forEach(([url, titre, vue]) => {

    app.get(url, (req, res) => {

        res.render(`pages/${vue}`, {

            titre,
            page: url
        });
    });
});

// ============================================
// ETATS TRANSMIS AU NAVIGATEUR
// ============================================

function obtenirEtats() {

    return {

        ...systeme.etats,

        simulation: SIMULATION,

        commandesAutorisees: SIMULATION,

        mqtt: SIMULATION

            ? {
                connecte: false,
                abonne: false
            }

            : systeme.etats.mqtt
    };
}

// ============================================
// SOCKET.IO
// ============================================

io.on('connection', socket => {

    console.log(
        '[WEB] Client connecté :',
        socket.id
    );

    socket.emit(
        'etats',
        obtenirEtats()
    );

    socket.on('commande', (donnees, reponse) => {

        const confirmer =
            typeof reponse === 'function'

                ? reponse

                : () => {};

        try {

            if (!SIMULATION) {

                throw new Error(
                    'Commandes réelles verrouillées : lecture seule.'
                );
            }

            if (
                !donnees ||
                typeof donnees !== 'object'
            ) {

                throw new Error('Commande invalide.');
            }

            const {
                module,
                action,
                valeur
            } = donnees;

            systeme.commander(
                module,
                action,
                valeur
            );

            console.log(
                '[SIMULATION]',
                module,
                action,
                valeur
            );

            io.emit(
                'etats',
                obtenirEtats()
            );

            confirmer({

                succes: true,

                message:
                    'Commande simulée acceptée.'
            });

        } catch (erreur) {

            confirmer({

                succes: false,

                message: erreur.message
            });
        }
    });

    socket.on('disconnect', () => {

        console.log(
            '[WEB] Client déconnecté.'
        );
    });
});

// ============================================
// ACTUALISATION
// ============================================

setInterval(() => {

    systeme.actualiser();

    io.emit(
        'etats',
        obtenirEtats()
    );

}, 1000);

// ============================================
// ERREUR 404
// ============================================

app.use((req, res) => {

    res.status(404).render('pages/error', {

        titre: 'Page introuvable',

        page: ''
    });
});

// ============================================
// DEMARRAGE
// ============================================

server.listen(PORT, HOST, () => {

    console.log('====================================');

    console.log('       PFI - RAM CONTROL');

    console.log('====================================');

    console.log(
        `Serveur : http://${HOST}:${PORT}`
    );

    console.log(
        'Mode    :',
        SIMULATION ? 'SIMULATION' : 'REEL'
    );

    console.log(
        'MQTT    :',
        SIMULATION
            ? 'Désactivé'
            : process.env.MQTT_URL
    );

    console.log(
        'Commandes :',
        SIMULATION
            ? 'Simulation uniquement'
            : 'Lecture seule'
    );

    console.log('====================================');
});