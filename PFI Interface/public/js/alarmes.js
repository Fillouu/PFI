const tableauAlarmes =
    document.getElementById('table-alarmes');

function afficherAlarmes(data) {

    if (!tableauAlarmes) return;

    tableauAlarmes.replaceChildren();

    const peutReconnaitre =

        tableauAlarmes.dataset.reconnaissance
        === 'true';

    if (
        !data.mqtt?.abonne ||
        data.alarmes.length === 0
    ) {

        const ligne =
            tableauAlarmes.insertRow();

        const cellule =
            ligne.insertCell();

        cellule.colSpan =
            peutReconnaitre ? 5 : 4;

        cellule.textContent =
            data.mqtt?.abonne

                ? 'Aucune alarme reçue.'

                : 'Communication MQTT indisponible.';

        return;
    }

    data.alarmes.forEach(alarme => {

        const ligne =
            tableauAlarmes.insertRow();

        ligne.insertCell().textContent =
            alarme.code;

        ligne.insertCell().textContent =
            alarme.description;

        ligne.insertCell().textContent =

            alarme.date

                ? new Date(alarme.date)
                    .toLocaleString('fr-CA')

                : '--';

        const celluleEtat =
            ligne.insertCell();

        celluleEtat.textContent =
            'Signalée';

        celluleEtat.className =
            'text-warning-custom';

        if (peutReconnaitre) {

            const cellule =
                ligne.insertCell();

            const bouton =
                document.createElement('button');

            bouton.className =
                'btn btn-sm btn-outline-warning';

            bouton.textContent =
                'Reconnaître';

            bouton.disabled = true;

            bouton.dataset.module =
                'alarmes';

            bouton.dataset.action =
                'reconnaitre';

            bouton.dataset.value =
                JSON.stringify(alarme.code);

            cellule.appendChild(bouton);
        }
    });
}

socket.on('etats', afficherAlarmes);

socket.on('disconnect', () => {

    if (!tableauAlarmes) return;

    tableauAlarmes.replaceChildren();

    const ligne =
        tableauAlarmes.insertRow();

    const cellule =
        ligne.insertCell();

    cellule.colSpan = 5;

    cellule.textContent =
        'Connexion au serveur perdue.';
});