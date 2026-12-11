const db = require('../db/connexion');

async function enregistrer(
    utilisateur,
    categorie,
    action,
    details = '',
    succes = true
) {

    try {

        await db.executer(

            `INSERT INTO journal (
                utilisateur_id,
                identifiant,
                categorie,
                action,
                details,
                succes
            )
            VALUES (?, ?, ?, ?, ?, ?)`,

            [
                utilisateur?.id || null,

                utilisateur?.identifiant ||
                    'SYSTEME',

                categorie,

                action,

                String(details).slice(0, 2000),

                succes
            ]
        );

        return true;

    } catch (erreur) {

        console.error(
            '[JOURNAL]',
            erreur.message
        );

        return false;
    }
}

async function obtenirJournal() {

    return db.executer(

        `SELECT
            id,
            identifiant,
            categorie,
            action,
            details,
            succes,
            date_evenement

         FROM journal

         ORDER BY id DESC

         LIMIT 500`
    );
}

module.exports = {
    enregistrer,
    obtenirJournal
};