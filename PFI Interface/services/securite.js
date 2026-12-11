const db = require('../db/connexion');

const permissions = {

    invite: [
        'consultation'
    ],

    operateur: [
        'consultation',
        'commandes',
        'camera',
        'eclairage'
    ],

    contremaitre: [
        'consultation',
        'commandes',
        'camera',
        'eclairage',
        'alarmes_configuration',
        'alarmes_reconnaissance'
    ],

    administrateur: [
        'consultation',
        'commandes',
        'camera',
        'eclairage',
        'alarmes_configuration',
        'alarmes_reconnaissance',
        'journal',
        'utilisateurs'
    ]
};

function autorise(utilisateur, permission) {

    if (!utilisateur) return false;

    return (
        permissions[utilisateur.role] || []
    ).includes(permission);
}

async function verifierSession(session, sessionId) {

    if (!session?.utilisateur || !sessionId) {

        return null;
    }

    if (
        !session.expiration ||
        Date.now() >= session.expiration
    ) {

        return null;
    }

    const lignes = await db.executer(

        `SELECT id, nom, identifiant, role
         FROM utilisateurs
         WHERE id = ?
           AND actif = TRUE
           AND session_active = ?
         LIMIT 1`,

        [
            session.utilisateur.id,
            sessionId
        ]
    );

    return lignes[0] || null;
}

async function exigerConnexion(req, res, next) {

    try {

        const utilisateur = await verifierSession(

            req.session,
            req.sessionID
        );

        if (!utilisateur) {

            return req.session.destroy(() => {

                res.redirect('/connexion');
            });
        }

        req.utilisateur = utilisateur;

        res.locals.utilisateur = utilisateur;

        next();

    } catch (erreur) {

        console.error('[AUTH]', erreur.message);

        res.status(503).send(
            'Service d’authentification indisponible.'
        );
    }
}

function exigerPermission(permission) {

    return (req, res, next) => {

        if (!autorise(req.utilisateur, permission)) {

            return res.status(403).render(
                'pages/error',
                {
                    titre: 'Accès interdit',
                    page: '',
                    message:
                        'Permissions insuffisantes.'
                }
            );
        }

        next();
    };
}

module.exports = {
    permissions,
    autorise,
    verifierSession,
    exigerConnexion,
    exigerPermission
};