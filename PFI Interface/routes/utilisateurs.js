const express = require('express');
const bcrypt = require('bcryptjs');

const db = require('../db/connexion');
const journal = require('../services/journal');

const router = express.Router();

const roles = [

    'administrateur',
    'contremaitre',
    'operateur',
    'invite'
];

function erreurPage(res, message, statut = 400) {

    return res.status(statut).render(

        'pages/error',

        {

            titre: 'Gestion des utilisateurs',

            page: '/utilisateurs',

            message
        }
    );
}

function identifiantValide(identifiant) {

    return typeof identifiant === 'string' &&

        /^[a-zA-Z0-9_.-]{3,50}$/
            .test(identifiant);
}

function nomValide(nom) {

    return typeof nom === 'string' &&

        nom.trim().length > 0 &&

        nom.length <= 100;
}

function motDePasseValide(motDePasse) {

    return typeof motDePasse === 'string' &&

        motDePasse.length >= 8 &&

        Buffer.byteLength(
            motDePasse,
            'utf8'
        ) <= 72;
}

// ============================================
// LISTE DES UTILISATEURS
// ============================================

router.get('/', async (req, res) => {

    try {

        const utilisateurs = await db.executer(

            `SELECT
                id,
                nom,
                identifiant,
                role,
                actif,
                derniere_connexion

             FROM utilisateurs

             ORDER BY identifiant`
        );

        res.render('pages/utilisateurs', {

            titre: 'Gestion des utilisateurs',

            page: '/utilisateurs',

            utilisateurs
        });

    } catch (erreur) {

        console.error('[SQL]', erreur.message);

        erreurPage(
            res,
            'Liste des utilisateurs indisponible.',
            503
        );
    }
});

// ============================================
// CREATION
// ============================================

router.post('/ajouter', async (req, res) => {

    const {
        nom,
        identifiant,
        motDePasse,
        role
    } = req.body;

    if (
        !nomValide(nom) ||
        !identifiantValide(identifiant) ||
        !motDePasseValide(motDePasse) ||
        !roles.includes(role)
    ) {

        return erreurPage(
            res,
            'Informations utilisateur invalides.'
        );
    }

    try {

        const hash = await bcrypt.hash(

            motDePasse,

            12
        );

        await db.executer(

            `INSERT INTO utilisateurs
                (nom, identifiant, mot_de_passe, role)

             VALUES (?, ?, ?, ?)`,

            [
                nom.trim(),

                identifiant,

                hash,

                role
            ]
        );

        await journal.enregistrer(

            req.utilisateur,

            'UTILISATEURS',

            'Création de compte',

            `${identifiant} — ${role}`
        );

        res.redirect('/utilisateurs');

    } catch (erreur) {

        console.error('[SQL]', erreur.message);

        erreurPage(

            res,

            erreur.code === 'ER_DUP_ENTRY'

                ? 'Cet identifiant existe déjà.'

                : 'Impossible de créer cet utilisateur.'
        );
    }
});

// ============================================
// MODIFICATION
// ============================================

router.post('/:id/modifier', async (req, res) => {

    const id = Number(req.params.id);

    const {
        nom,
        role,
        actif,
        motDePasse
    } = req.body;

    if (
        !Number.isSafeInteger(id) ||
        id <= 0 ||
        id === Number(req.utilisateur.id) ||
        !nomValide(nom) ||
        !roles.includes(role) ||
        !['0', '1'].includes(actif) ||
        (
            motDePasse &&
            !motDePasseValide(motDePasse)
        )
    ) {

        return erreurPage(
            res,
            'Modification non autorisée ou invalide.'
        );
    }

    try {

        const parametres = [

            nom.trim(),

            role,

            actif === '1'
        ];

        let sql =

            `UPDATE utilisateurs

             SET nom = ?,
                 role = ?,
                 actif = ?,
                 session_active = NULL`;

        if (motDePasse) {

            sql += ', mot_de_passe = ?';

            parametres.push(

                await bcrypt.hash(motDePasse, 12)
            );
        }

        sql += ' WHERE id = ?';

        parametres.push(id);

        const resultat =

            await db.executer(sql, parametres);

        if (resultat.affectedRows !== 1) {

            return erreurPage(
                res,
                'Utilisateur introuvable.',
                404
            );
        }

        await journal.enregistrer(

            req.utilisateur,

            'UTILISATEURS',

            'Modification de compte',

            `ID ${id} — ${role}`
        );

        res.redirect('/utilisateurs');

    } catch (erreur) {

        console.error('[SQL]', erreur.message);

        erreurPage(
            res,
            'Modification impossible.'
        );
    }
});

// ============================================
// SUPPRESSION
// ============================================

router.post('/:id/supprimer', async (req, res) => {

    const id = Number(req.params.id);

    if (
        !Number.isSafeInteger(id) ||
        id <= 0 ||
        id === Number(req.utilisateur.id)
    ) {

        return erreurPage(
            res,
            'Suppression non autorisée.'
        );
    }

    try {

        const resultat = await db.executer(

            'DELETE FROM utilisateurs WHERE id = ?',

            [id]
        );

        if (resultat.affectedRows !== 1) {

            return erreurPage(
                res,
                'Utilisateur introuvable.',
                404
            );
        }

        await journal.enregistrer(

            req.utilisateur,

            'UTILISATEURS',

            'Suppression de compte',

            `ID ${id}`
        );

        res.redirect('/utilisateurs');

    } catch (erreur) {

        console.error('[SQL]', erreur.message);

        erreurPage(
            res,
            'Suppression impossible.'
        );
    }
});

module.exports = router;