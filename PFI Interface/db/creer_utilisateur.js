require('dotenv').config();

const bcrypt = require('bcryptjs');
const db = require('./connexion');

async function creerUtilisateur() {

    const identifiant = process.argv[2];
    const nom = process.argv[3];

    const role =
        process.argv[4] || 'administrateur';

    const motDePasse =
        process.env.PFI_NEW_PASSWORD;

    const roles = [
        'administrateur',
        'contremaitre',
        'operateur',
        'invite'
    ];

    try {

        if (!identifiant || !nom || !motDePasse) {

            throw new Error(
                'Identifiant, nom et mot de passe requis.'
            );
        }

        if (
            !/^[a-zA-Z0-9_.-]{3,50}$/
                .test(identifiant)
        ) {

            throw new Error('Identifiant invalide.');
        }

        if (
            motDePasse.length < 8 ||
            Buffer.byteLength(motDePasse, 'utf8') > 72
        ) {

            throw new Error(
                'Mot de passe de 8 caractères minimum et 72 octets maximum.'
            );
        }

        if (!roles.includes(role)) {

            throw new Error('Rôle invalide.');
        }

        const hash = await bcrypt.hash(
            motDePasse,
            12
        );

        await db.executer(

            `INSERT INTO utilisateurs
                (identifiant, nom, mot_de_passe, role)
             VALUES (?, ?, ?, ?)`,

            [
                identifiant,
                nom,
                hash,
                role
            ]
        );

        console.log(
            '[OK] Utilisateur créé :',
            identifiant,
            role
        );

    } catch (erreur) {

        console.error('[ERREUR]', erreur.message);

        process.exitCode = 1;

    } finally {

        await db.pool.end();
    }
}

creerUtilisateur();