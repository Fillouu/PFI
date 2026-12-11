function creerEtats() {

    return {

        ram: {
            NIVGB: null,
            NIVPB: null,
            TMPPB: null,

            VALVEGB: null,
            VALVEPB: null,

            POMPE: null,
            MODE: null,

            consigneGB: null,
            consignePB: null,
            consigneTemperature: null,

            purgeGB: null,
            purgePB: null,

            valveChaude: null,
            valveFroide: null,

            entreeChaude: null,
            entreeFroide: null,

            gainsGB: {
                kp: null,
                ki: null,
                kd: null
            },

            gainsPB: {
                kp: null,
                ki: null,
                kd: null
            }
        },

        melangeur: {
            mode: null,
            recette: null,
            progression: null,

            moteurA: null,
            moteurB: null,
            moteurC: null,

            fifo: null,
            actif: null,
            statut: null,

            quantites: [null, null, null],
            doses: [null, null, null],

            file: [],
            fifoConnue: false
        },

        balance: {
            poids: null,
            tare: null,
            consigne: null,
            unite: null,
            valide: false
        },

        aspiration: {
            niveauA: null,
            niveauB: null,
            niveauC: null,
            actif: null,
            etape: null,
            permis: null,
            securite: null,
            sequence: null
        },

        powermeter: {
            tension: null,
            courant: null,

            van: null,
            vbn: null,
            vab: null,
            ia: null,
            ib: null,

            puissance: null,
            energie: null,
            facteurPuissance: null
        },

        communications: {
            ram: null,
            melangeur: null,
            balance: null,
            powermeter: null,
            purge: null,
            aspiration: null
        },

        receptions: {
            ram: null,
            melangeur: null,
            balance: null,
            powermeter: null,
            purge: null,
            aspiration: null
        },

        alarmes: [],

        parametresAlarmes: {
            seuilGB: null,
            seuilPB: null,
            generationGB: null,
            generationPB: null,
            repetitionGB: null,
            repetitionPB: null
        },

        mqtt: {
            connecte: false,
            abonne: false
        },

        simulation: false
    };
}

const etats = creerEtats();

function reinitialiser() {
    Object.assign(etats, creerEtats());
}

module.exports = {
    etats,
    reinitialiser
};