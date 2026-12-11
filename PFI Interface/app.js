require('dotenv').config();

const express = require('express');
const http = require('http');
const path = require('path');
const crypto = require('crypto');
const session = require('express-session');

const { Server } = require('socket.io');

const db = require('./db/connexion');

const mqtt = require('./services/mqtt');
const securite = require('./services/securite');
const journal = require('./services/journal');
const controleCommandes = require('./services/controle_commandes');

const auth = require('./routes/auth');

const app = express();
const server = http.createServer(app);

const PORT = Number(process.env.PORT || 3000);
const HOST = process.env.HOST || '127.0.0.1';
const SESSION_SECRET =
    process.env.SESSION_SECRET || '';

const SESSION_TIMEOUT =
    Number(process.env.SESSION_TIMEOUT_MIN || 15);

if (SESSION_SECRET.length < 32) {

    throw new Error(
        'SESSION_SECRET doit contenir au moins 32 caractères.'
    );
}

if (
    !Number.isFinite(SESSION_TIMEOUT) ||
    SESSION_TIMEOUT <= 0
) {

    throw new Error(
        'Durée de session invalide.'
    );
}

// Accès local pendant la préparation.

if (HOST !== '127.0.0.1') {

    throw new Error(
        'Le serveur doit rester local pour cette version.'
    );
}

// Aucune commande physique avant validation.

if (process.env.COMMANDES_REELLES === 'true') {

    throw new Error(
        'Les commandes physiques ne sont pas encore validées.'
    );
}

const io = new Server(server);

// ============================================
// CONFIGURATION EXPRESS
// ============================================

app.disable('x-powered-by');

app.set('view engine', 'ejs');

app.set(
    'views',
    path.join(__dirname, 'views')
);

app.use(express.json({ limit: '32kb' }));

app.use(express.urlencoded({

    extended: false,

    limit: '32kb'
}));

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
// SESSIONS
// ============================================

// Stockage local pour le développement.
// La session active est également vérifiée en SQL.

const sessionStore = new session.MemoryStore();

const sessionMiddleware = session({

    name: 'pfi.sid',

    secret: SESSION_SECRET,

    store: sessionStore,

    resave: false,

    saveUninitialized: false,

    cookie: {

        httpOnly: true,

        sameSite: 'strict',

        secure: false,

        maxAge: SESSION_TIMEOUT * 60000
    }
});

app.use(sessionMiddleware);

io.engine.use(sessionMiddleware);

// ============================================
// PROTECTION DES FORMULAIRES
// ============================================

app.use((req, res, next) => {

    res.setHeader(
        'Cache-Control',
        'no-store'
    );

    if (!req.session.csrf) {

        req.session.csrf =
            crypto.randomBytes(32).toString('hex');
    }

    res.locals.csrf = req.session.csrf;

    if (req.method === 'POST') {

        const jeton =

            req.body?.csrf ||

            req.get('X-CSRF-Token');

        if (
            typeof jeton !== 'string' ||
            jeton !== req.session.csrf
        ) {

            return res.status(403).send(
                'Jeton de sécurité invalide.'
            );
        }
    }

    next();
});

// ============================================
// VARIABLES EJS
// ============================================

app.locals.autorise = securite.autorise;

app.locals.commandesAutorisees = false;

app.locals.roles = {

    administrateur: 'Administrateur',

    contremaitre: 'Contremaître',

    operateur: 'Opérateur',

    invite: 'Invité'
};

app.locals.menu = [

    {
        url: '/',
        nom: 'Tableau de bord',
        icone: 'speedometer2',
        permission: 'consultation'
    },

    {
        url: '/panneau',
        nom: 'Panneau RAM',
        icone: 'droplet',
        permission: 'consultation'
    },

    {
        url: '/melangeur',
        nom: 'Mélangeur',
        icone: 'gear',
        permission: 'consultation'
    },

    {
        url: '/aspiration',
        nom: 'Aspiration',
        icone: 'fan',
        permission: 'consultation'
    },

    {
        url: '/balance',
        nom: 'Balance',
        icone: 'box-seam',
        permission: 'consultation'
    },

    {
        url: '/powermeter',
        nom: 'Power Meter',
        icone: 'lightning-charge',
        permission: 'consultation'
    },

    {
        url: '/camera',
        nom: 'Caméra',
        icone: 'camera-video',
        permission: 'camera'
    },

    {
        url: '/eclairage',
        nom: 'Éclairage Hue',
        icone: 'lightbulb',
        permission: 'eclairage'
    },

    {
        url: '/alarmes',
        nom: 'Alarmes',
        icone: 'bell',
        permission: 'consultation'
    },

    {
        url: '/journal',
        nom: 'Journal',
        icone: 'journal-text',
        permission: 'journal'
    },

    {
        url: '/utilisateurs',
        nom: 'Utilisateurs',
        icone: 'people',
        permission: 'utilisateurs'
    }
];

// ============================================
// AUTHENTIFICATION
// ============================================

app.use(auth);

// Toutes les routes suivantes sont protégées.

app.use(securite.exigerConnexion);

// Une navigation authentifiée renouvelle la session.

app.use((req, res, next) => {

    if (req.method === 'GET') {

        req.session.expiration =

            Date.now() + SESSION_TIMEOUT * 60000;
    }

    next();
});

// ============================================
// ROUTES PRINCIPALES
// ============================================

const pages = [

    ['/', 'Tableau de bord', 'index', 'consultation'],

    ['/panneau', 'Panneau RAM', 'panneau', 'consultation'],

    ['/melangeur', 'Mélangeur', 'melangeur', 'consultation'],

    ['/aspiration', 'Aspiration', 'aspiration', 'consultation'],

    ['/balance', 'Balance', 'balance', 'consultation'],

    ['/powermeter', 'Power Meter', 'powermeter', 'consultation'],

    ['/camera', 'Caméra', 'camera', 'camera'],

    ['/eclairage', 'Éclairage Hue', 'eclairage', 'eclairage'],

    ['/alarmes', 'Alarmes', 'alarmes', 'consultation']
];

pages.forEach(([url, titre, vue, permission]) => {

    app.get(

        url,

        securite.exigerPermission(permission),

        (req, res) => {

            res.render(`pages/${vue}`, {

                titre,

                page: url
            });
        }
    );
});

// ============================================
// JOURNAL
// ============================================

app.get(

    '/journal',

    securite.exigerPermission('journal'),

    async (req, res) => {

        try {

            function filtre(cle) {

                return typeof req.query[cle]
                    === 'string'

                    ? req.query[cle].slice(0, 50)

                    : '';
            }

            const filtres = {

                debut: filtre('debut'),

                fin: filtre('fin'),

                utilisateur: filtre('utilisateur'),

                categorie: filtre('categorie')
            };

            const [
                evenements,

                identifiants,

                categories

            ] = await Promise.all([

                journal.obtenirJournal(filtres),

                journal.obtenirIdentifiants(),

                journal.obtenirCategories()
            ]);

            res.render('pages/journal', {

                titre: 'Journal d’activité',

                page: '/journal',

                evenements,

                identifiants,

                categories,

                filtres
            });

        } catch (erreur) {

            console.error(

                '[JOURNAL]',

                erreur.message
            );

            res.status(503).send(

                'Journal indisponible.'
            );
        }
    }
);

// ============================================
// UTILISATEURS
// ============================================

app.use(

    '/utilisateurs',

    securite.exigerPermission('utilisateurs'),

    require('./routes/utilisateurs')
);

// ============================================
// CONNEXION MQTT
// ============================================

mqtt.demarrer();

function obtenirEtats() {

    return {

        ...mqtt.etats,

        commandesAutorisees: false
    };
}

// ============================================
// AUTHENTIFICATION SOCKET.IO
// ============================================

function chargerSession(id) {

    return new Promise((resolve, reject) => {

        sessionStore.get(id, (erreur, resultat) => {

            if (erreur) reject(erreur);

            else resolve(resultat);
        });
    });
}

io.use(async (socket, next) => {

    try {

        const utilisateur =

            await securite.verifierSession(

                socket.request.session,

                socket.request.sessionID
            );

        if (!utilisateur) {

            return next(
                new Error('AUTH_REQUIRED')
            );
        }

        socket.data.utilisateur = utilisateur;

        socket.data.sessionId =
            socket.request.sessionID;

        next();

    } catch {

        next(new Error('AUTH_REQUIRED'));
    }
});

// ============================================
// SOCKET.IO
// ============================================

io.on('connection', socket => {

    console.log(

        '[WEB] Client authentifié :',

        socket.data.utilisateur.identifiant
    );

    let actualisationEnCours = false;

    async function transmettreEtats() {

        if (actualisationEnCours) return;

        actualisationEnCours = true;

        try {

            const sessionActuelle =
                await chargerSession(
                    socket.data.sessionId
                );

            const utilisateur =
                await securite.verifierSession(

                    sessionActuelle,

                    socket.data.sessionId
                );

            if (!utilisateur) {

                socket.emit('session-expiree');

                socket.disconnect(true);

                return;
            }

            socket.data.utilisateur = utilisateur;

            socket.emit(
                'etats',
                obtenirEtats()
            );

        } catch {

            socket.emit('session-expiree');

            socket.disconnect(true);

        } finally {

            actualisationEnCours = false;
        }
    }

    transmettreEtats();

    const minuterie = setInterval(

        transmettreEtats,

        1000
    );

    // Les commandes réelles restent verrouillées.
    socket.on('commande', async (donnees, reponse) => {

    if (typeof reponse !== 'function') {
        return;
    }

    try {

        const sessionActuelle =

            await chargerSession(
                socket.data.sessionId
            );

        const utilisateur =

            await securite.verifierSession(

                sessionActuelle,

                socket.data.sessionId
            );

        if (!utilisateur) {

            reponse({

                succes: false,

                message: 'Session expirée.'
            });

            socket.emit('session-expiree');

            socket.disconnect(true);

            return;
        }

        if (
            donnees?.csrf !==
            sessionActuelle.csrf
        ) {

            reponse({

                succes: false,

                message: 'Jeton de sécurité invalide.'
            });

            return;
        }

        const resultat =

            await controleCommandes.traiterCommande(

                utilisateur,

                donnees
            );

        reponse(resultat);

    } catch (erreur) {

        console.error(
            '[COMMANDES]',
            erreur.message
        );

        reponse({

            succes: false,

            message:
                'Service de commande indisponible.'
        });
    }
});

    socket.on('disconnect', () => {

        clearInterval(minuterie);

        console.log(
            '[WEB] Client déconnecté.'
        );
    });
});

setInterval(() => {

    mqtt.actualiser();

}, 250);

// ============================================
// ERREUR 404
// ============================================

app.use((req, res) => {

    res.status(404).render('pages/error', {

        titre: 'Page introuvable',

        page: '',

        message: 'Cette page n’existe pas.'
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
        'Mode    : SUPERVISION MQTT'
    );

    console.log(
        'MQTT    :',
        process.env.MQTT_URL
    );

    console.log(
        'Commandes : VERROUILLEES'
    );

    console.log('====================================');

    db.verifierConnexion();
});