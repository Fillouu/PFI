const jetonSession =

    document.querySelector(
        'meta[name="csrf-token"]'
    )?.content;

let derniereActivite = 0;

let activiteEnCours = false;

async function signalerActivite() {

    const maintenant = Date.now();

    if (
        activiteEnCours ||
        maintenant - derniereActivite < 30000
    ) {

        return;
    }

    derniereActivite = maintenant;

    activiteEnCours = true;

    try {

        const reponse = await fetch('/activite', {

            method: 'POST',

            credentials: 'same-origin',

            headers: {

                'X-CSRF-Token': jetonSession
            }
        });

        if (
            reponse.redirected ||
            reponse.status === 401 ||
            reponse.status === 403
        ) {

            window.location.replace('/connexion');
        }

    } catch {

        // Le serveur peut être temporairement indisponible.

    } finally {

        activiteEnCours = false;
    }
}

document.addEventListener(

    'pointerdown',

    signalerActivite
);

document.addEventListener(

    'keydown',

    signalerActivite
);

socket.on('session-expiree', () => {

    window.location.replace('/connexion');
});

socket.on('connect_error', erreur => {

    if (erreur.message === 'AUTH_REQUIRED') {

        window.location.replace('/connexion');
    }
});