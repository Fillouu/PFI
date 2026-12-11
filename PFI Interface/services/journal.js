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

                String(
                    utilisateur?.identifiant ||
                    'SYSTEME'
                ).slice(0, 50),

                String(categorie).slice(0, 50),

                String(action).slice(0, 100),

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

function dateValide(date) {

    if (
        typeof date !== 'string' ||
        !/^\d{4}-\d{2}-\d{2}$/.test(date)
    ) {

        return false;
    }

    const valeur =
        new Date(date + 'T00:00:00Z');

    return Number.isFinite(valeur.getTime()) &&

        valeur.toISOString().slice(0, 10)
            === date;
}

async function obtenirJournal(filtres = {}) {

    const conditions = [];

    const parametres = [];

    if (dateValide(filtres.debut)) {

        conditions.push(

            'date_evenement >= ?'
        );

        parametres.push(

            filtres.debut + ' 00:00:00'
        );
    }

    if (dateValide(filtres.fin)) {

        conditions.push(

            'date_evenement < DATE_ADD(?, INTERVAL 1 DAY)'
        );

        parametres.push(filtres.fin);
    }

    if (
        typeof filtres.utilisateur === 'string' &&
        filtres.utilisateur.length > 0 &&
        filtres.utilisateur.length <= 50
    ) {

        conditions.push(
            'identifiant = ?'
        );

        parametres.push(
            filtres.utilisateur
        );
    }

    if (
        typeof filtres.categorie === 'string' &&
        filtres.categorie.length > 0 &&
        filtres.categorie.length <= 50
    ) {

        conditions.push(
            'categorie = ?'
        );

        parametres.push(
            filtres.categorie
        );
    }

    let sql = `

        SELECT

            id,
            identifiant,
            categorie,
            action,
            details,
            succes,
            date_evenement

        FROM journal
    `;

    if (conditions.length > 0) {

        sql +=

            ' WHERE ' +

            conditions.join(' AND ');
    }

    sql += ' ORDER BY id DESC LIMIT 500';

    return db.executer(
        sql,
        parametres
    );
}

async function obtenirIdentifiants() {

    return db.executer(`

        SELECT DISTINCT identifiant

        FROM journal

        ORDER BY identifiant
    `);
}

async function obtenirCategories() {

    return db.executer(`

        SELECT DISTINCT categorie

        FROM journal

        ORDER BY categorie
    `);
}

module.exports = {

    enregistrer,

    obtenirJournal,

    obtenirIdentifiants,

    obtenirCategories
};