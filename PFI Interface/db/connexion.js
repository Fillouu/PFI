require('dotenv').config();

const mariadb = require('mariadb');

const pool = mariadb.createPool({

    host: process.env.DB_HOST || 'localhost',

    port: Number(process.env.DB_PORT || 3306),

    user: process.env.DB_USER || 'pfi',

    password: process.env.DB_PASSWORD || '',

    database: process.env.DB_NAME || 'pfi',

    connectionLimit: 5,

    acquireTimeout: 5000,

    connectTimeout: 3000
});

async function executer(sql, parametres = []) {

    return pool.query(sql, parametres);
}

async function verifierConnexion() {

    try {

        await executer('SELECT 1');

        console.log('[SQL] MariaDB connectée.');

        return true;

    } catch (erreur) {

        console.error(
            '[SQL] Base de données indisponible :',
            erreur.message
        );

        return false;
    }
}

module.exports = {
    pool,
    executer,
    verifierConnexion
};