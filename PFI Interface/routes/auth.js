const express = require('express');
const bcrypt = require('bcryptjs');
const crypto = require('crypto');

const db = require('../db/connexion');
const journal = require('../services/journal');
const securite = require('../services/securite');

const router = express.Router();

const DUREE_SESSION =

    Number(
        process.env.SESSION_TIMEOUT_MIN || 15
    ) * 60000;

const tentatives = new Map();

function regenererSession(req) {

    return new Promise((resolve, reject) => {

        req.session.regenerate(erreur => {

            if (erreur) reject(erreur);
            else resolve();
        });
    });
}

function sauvegarderSession(req) {

    return new Promise((resolve, reject) => {

        req.session.save(erreur => {

            if (erreur) reject(erreur);
            else resolve();
        });
    });
}

function afficherConnexion(
    req,
    res,
    message = '',
    statut = 200
) {

    res.status(statut).render('pages/connexion', {

        titre: 'Connexion',

        erreur: message,

        csrf: req.session.csrf
    });
}

// ============================================
// PAGE DE CONNEXION
// ============================================

router.get('/connexion', (req, res) => {

    afficherConnexion(req, res);
});

// ============================================
// AUTHENTIFICATION
// ============================================

router.post('/connexion', async (req, res) => {

    const identifiant =
        typeof req.body.identifiant === 'string'
            ? req.body.identifiant.trim()
            : '';

    const motDePasse =
        typeof req.body.motDePasse === 'string'
            ? req.body.motDePasse
            : '';

    const cle = req.ip;

    const maintenant = Date.now();

    let tentative = tentatives.get(cle);

    if (
        !tentative ||
        maintenant - tentative.debut > 300000
    ) {

        tentative = {
            debut: maintenant,
            nombre: 0
        };

        tentatives.set(cle, tentative);
    }

    if (tentative.nombre >= 10) {

        return afficherConnexion(

            req,
            res,
            'Trop de tentatives. Réessayez dans quelques minutes.',
            429
        );
    }

    tentative.nombre++;

    try {

        if (
            !identifiant ||
            identifiant.length > 50 ||
            !motDePasse ||
            Buffer.byteLength(
                motDePasse,
                'utf8'
            ) > 72
        ) {

            return afficherConnexion(

                req,
                res,
                'Identifiant ou mot de passe invalide.',
                401
            );
        }

        const lignes = await db.executer(

            `SELECT
                id,
                nom,
                identifiant,
                mot_de_passe,
                role,
                actif

             FROM utilisateurs

             WHERE identifiant = ?

             LIMIT 1`,

            [identifiant]
        );

        const utilisateur = lignes[0];

        const valide =

            utilisateur &&
            utilisateur.actif &&
            await bcrypt.compare(

                motDePasse,
                utilisateur.mot_de_passe
            );

        if (!valide) {

            await journal.enregistrer(

                { identifiant },

                'AUTH',

                'Connexion refusée',

                '',

                false
            );

            return afficherConnexion(

                req,
                res,
                'Identifiant ou mot de passe invalide.',
                401
            );
        }

        await regenererSession(req);

        req.session.utilisateur = {
            id: utilisateur.id
        };

        req.session.expiration =
            Date.now() + DUREE_SESSION;

        req.session.csrf =
            crypto.randomBytes(32).toString('hex');

        await db.executer(

            `UPDATE utilisateurs

             SET session_active = ?,
                 derniere_connexion = NOW()

             WHERE id = ?`,

            [
                req.sessionID,
                utilisateur.id
            ]
        );

        await sauvegarderSession(req);

        tentatives.delete(cle);

        await journal.enregistrer(

            utilisateur,

            'AUTH',

            'Connexion réussie'
        );

        res.redirect('/');

    } catch (erreur) {

        console.error('[AUTH]', erreur.message);

        afficherConnexion(

            req,
            res,
            'Service de connexion indisponible.',
            503
        );
    }
});

// ============================================
// ACTIVITE DE L'UTILISATEUR
// ============================================

router.post(

    '/activite',

    securite.exigerConnexion,

    (req, res) => {

        req.session.expiration =
            Date.now() + DUREE_SESSION;

        res.sendStatus(204);
    }
);

// ============================================
// DECONNEXION
// ============================================

router.post(

    '/deconnexion',

    securite.exigerConnexion,

    async (req, res) => {

        const utilisateur = req.utilisateur;

        try {

            await db.executer(

                `UPDATE utilisateurs

                 SET session_active = NULL

                 WHERE id = ?
                   AND session_active = ?`,

                [
                    utilisateur.id,
                    req.sessionID
                ]
            );

            await journal.enregistrer(

                utilisateur,

                'AUTH',

                'Déconnexion'
            );

        } catch (erreur) {

            console.error(
                '[AUTH]',
                erreur.message
            );
        }

        req.session.destroy(() => {

            res.clearCookie('pfi.sid', {
                path: '/'
            });

            res.redirect('/connexion');
        });
    }
);

module.exports = router;