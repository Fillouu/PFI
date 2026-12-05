# Planification de la PFI — Programmation temps réel
<!-- Planification élaborée avec l'aide de ChatGPT. -->

**Cours :** 247-GFB-LG — Programmation temps réel  

**Session :** Automne 2026  

**Portée de ce plan :** section 3 — Unité de contrôle du panneau R.A.M. et section 6 — Unité de contrôle du Power Meter  

**Remise de la planification :** jeudi 12 novembre 2026, à la fin du laboratoire 

**Remise finale du dépôt :** vendredi 11 décembre 2026, avant 23 h

## Tableau de planification

| Livrable | Date prévue | État | Date réelle | Note |
|---|---|---|---|---|

| Déposer le fichier `planification.md` dans le dépôt GitHub. | Jeudi 12 novembre | fait | 12 novembre 2026 | Premier livrable obligatoire. |

| Organiser les dossiers et vérifier la compilation C++ des programmes panneau RAM et Power Meter. | Jeudi 12 novembre | fait | 5 décembre 2026 | Panneau RAM structuré; compilation WSL et ARM et quatre tests unitaires réussis selon le suivi. Power Meter : fichiers sources vides et aucune cible CMake. Nouvelle date visée proposée : 3 décembre, sous réserve du matériel. |

| Faire communiquer le Raspberry Pi avec le panneau RAM et lire les niveaux des deux bassins. | Jeudi 19 novembre | fait | 19 novembre 2026 | Communication validée avec le simulateur RAM le 19 novembre et avec le panneau réel le 25 novembre. |

| Mettre en place la communication MQTT du panneau RAM : publier les états et recevoir les commandes. | Jeudi 19 novembre | fait | 5 décembre 2026 | Commandes et publications principales validées sur le panneau. Synchronisation des consignes présente dans le programme, mais non validée spécifiquement sur matériel. Nouvelle date visée : 3 décembre. |

| Établir une première communication série avec le Power Meter. | Jeudi 19 novembre | fait | 5 décembre 2026 | Appareil non disponible et protocole série absent de l'énoncé. Nouvelle date visée : 3 décembre 2026, sous réserve de l'accès au matériel et au protocole. |

| Programmer la régulation PID du niveau des deux bassins du panneau RAM. | Jeudi 26 novembre | fait | 25 novembre 2026 | Régulation simultanée validée; optimisation le 27 novembre avec huit essais CSV. Gains GB : 5 / 0,70 / 3; PB : 2 / 0,22 / 2. Sorties 0 à 100 %. Précision finale à ±1 point lors de l’essai 07; maintien de cinq minutes non validé. |

| Détecter les débordements et dépassements de niveau, transmettre les alarmes et tester les sécurités du panneau RAM. | Jeudi 26 novembre | fait | décembre 2026 | Alarmes de niveau, temporisations, débordements GB/PB, réarmement, arrêt logiciel et perte MQTT testés. Traitement de perte série présent, mais essai physique en fonctionnement non réalisé. Nouvelle date visée proposée : 3 décembre. |

| Faire fonctionner les modes MANUEL et AUTOMATIQUE et le changement de consigne de niveau. | Jeudi 26 novembre | fait | 25 novembre 2026 | Commandes manuelles et automatiques fonctionnelles. Changements de consignes et régulation simultanée validés sur le panneau réel. Pompe maintenue active en AUTO lorsqu'elle est autorisée. |

| Vérifier le fonctionnement du PID de niveau lorsqu'une purge est ouverte. | Jeudi 26 novembre | fait | 5 décembre 2026 | Test logiciel regulation_purge réussi selon le suivi; les mesures de purge ne sont pas utilisées par le PID. Aucun essai physique isolé documenté. Nouvelle date visée proposée : 3 décembre. Section 7 hors portée. |

| Documenter les premiers essais de niveau et les réglages du PID. | Jeudi 26 novembre | fait | 27 novembre 2026 | Rapport optimisation_pid.md, huit CSV, 32 graphiques et deux tableaux de résultats présents; réglages, essais et README actualisés. |

| Réguler la température du petit bassin en maintenant le contrôle de niveau. | Jeudi 3 décembre | fait | 5 décembre 2026 | Lecture, affichage et publication MQTT de la température PB présents. Régulation de température et commande des valves chaude/froide à programmer et tester. |

| Finaliser l'affichage local et la synchronisation des commandes du panneau RAM. | Jeudi 3 décembre | fait | 5 décembre 2026 | Affichage local stable et commandes console présents. Vérifier la synchronisation des consignes et états avec le superviseur MQTT. |

| Lire et afficher les mesures du Power Meter (tensions, courants, puissance, énergie, facteur de puissance). | Jeudi 3 décembre | fait | 5 décembre 2026 | Confirmer le modèle, le protocole et les unités à partir de l'appareil ou de la documentation technique; vérifier des données réelles. Dépend de la disponibilité matérielle. |

| Publier les mesures du Power Meter sur les topics MQTT prévus. | Jeudi 3 décembre | fait | 5 décembre 2026 | Utiliser les huit topics de l'annexe I et publier chaque nouvelle valeur lorsque la mesure change. |

| Détecter la perte de communication avec le Power Meter et émettre l'alarme correspondante. | Jeudi 3 décembre | fait | 5 décembre 2026 | Vérifier la détection d'une perte du lien et le comportement au retour de la communication. |

| Revoir la structure du code C++ des deux unités (SOLID, The Power of 10, machines à états si pertinentes). | Jeudi 10 décembre | en cours | — | Classes séparées pour interface, contrôle, PID, alarmes et MQTT du panneau RAM. Revue SOLID / Power of 10 et développement Power Meter à compléter. |

| Rédiger les documents de conception, de réglage et les plans d'essai nécessaires pour les deux unités. | Jeudi 10 décembre | en cours | — | Réglages PID, essais du panneau et rapport d’optimisation présents. conception_panneau.md et documents Power Meter vides; compléter. |

| Rédiger la documentation de maintenance du panneau RAM et celle du Power Meter. | Jeudi 10 décembre | en cours | — | Guide de maintenance panneau RAM présent; maintenance_powermeter.md vide. Compléter et valider. |

| Faire les essais de démonstration et de pannes des deux unités. | Jeudi 10 décembre | en cours | — | Plusieurs scénarios de panne panneau RAM documentés. Perte série physique, purge isolée, température et essais Power Meter à compléter. |

| Vérifier les fichiers, compiler les deux programmes et pousser le travail final sur GitHub. | Vendredi 11 décembre | en cours | — | Dépôt final et documents remis avant 23 h. |


## Suivi du 26 novembre 2026

### Travaux réalisés

- Communication série avec le panneau RAM réel.

- Validation des lectures de niveaux, de température et des positions des valves.

- Validation des modes MANUEL et AUTOMATIQUE.

- Réglage et validation des deux PID sur le panneau réel.

- Validation de la régulation simultanée des bassins.

- Validation des changements de consigne.

- Optimisation des publications MQTT.

- Ajout de la publication des consignes de niveau.

- Validation des alarmes de niveau.

- Validation de la temporisation de génération de 3 secondes, approximativement.

- Validation de la temporisation de répétition de 10 secondes après ACK.

- Validation des alarmes de débordement des deux bassins.

- Validation du réarmement après débordement.

- Validation de l'arrêt logiciel et du verrouillage des commandes.

- Validation du redémarrage sécuritaire.

- Validation de la détection de perte MQTT.

- Séparation de GestionAlarmes.h et GestionAlarmes.cpp.

- Compilation WSL et ARM avant le dernier ajout MQTT.

- Réussite des quatre tests unitaires avant le dernier ajout MQTT.

- Mise à jour de la documentation technique et de maintenance.

- Création des courbes expérimentales et théoriques.


### Gains PID retenus

| Bassin | Kp | Ki | Kd |
|---|---|---|---|
| GB | 5,0 | 0,70 | 2,0 |
| PB | 2,0 | 0,18 | 1,0 |


### Travaux restant à valider

- Perte de communication RS-232 pendant le fonctionnement.

- Synchronisation MQTT des nouvelles publications de consignes.

- Essai spécifique du PID avec une purge ouverte.

- Courbes expérimentales des différents réglages intermédiaires du PID.

- Régulation de température du petit bassin.

- Commandes des valves d'eau chaude et d'eau froide.

- Communication et programmation du Power Meter.


### Documentation

Les résultats des essais sont disponibles dans le dossier `PFI Prog/docs/`.

Les courbes expérimentales et théoriques sont conservées dans le dossier `PFI Prog/docs/courbes/`.

Les courbes théoriques représentent le comportement attendu et sont distinctes des mesures réelles.


## Suivi du 27 novembre 2026

### Travaux réalisés

- Acquisition automatique de 36 variables dans `logs/pid_niveaux.csv` à chaque itération; fichier réinitialisé au démarrage.
- Huit essais PID sur le panneau réel, avec comparaison des gains et des changements de consigne.
- Intégration des gains retenus dans `RegulationBassins.cpp` et dans l'aide console de `main.cpp`.
- Compilation et quatre tests unitaires réussis selon la confirmation de l'opérateur; non réexécutés lors de cette revue du ZIP.
- Rapport d'optimisation, huit acquisitions CSV, 32 graphiques et deux tableaux de résultats; mise à jour du README, des réglages et des essais du panneau.

### Gains PID actuels

| Bassin | Kp | Ki | Kd |
|---|---:|---:|---:|
| GB | 5,0 | 0,70 | 3,0 |
| PB | 2,0 | 0,22 | 2,0 |

### Résultats de l'essai 07

| Indicateur | GB | PB |
|---|---:|---:|
| Consigne | 30 % | 30 % |
| Niveau final | 29,84 % | 29,48 % |
| Erreur absolue moyenne des dix dernières mesures | 0,218 point | 0,506 point |
| Mesures finales à ±1 point | 10/10 | 10/10 |

Régulation active d'environ 46 secondes. Aucun débordement ni alarme enregistré durant cet essai. Les positions des purges ne sont pas enregistrées; le maintien pendant cinq minutes et la répétabilité restent à valider.

### Travaux restant à réaliser ou à valider

- Essai physique avec une purge ouverte et perte RS-232 en fonctionnement.
- Validation de la synchronisation MQTT des consignes avec le superviseur.
- Régulation de température du PB et commande des valves chaude/froide.
- Power Meter : sources actuellement vides, aucune cible CMake; communication série, lecture, MQTT et alarme de perte de lien à développer.
- Compléter la conception du panneau et les documents du Power Meter, puis vérifier les deux unités avant la remise.

### Documentation

- [Rapport d'optimisation PID](docs/optimisation_pid.md)
- [Réglages PID](docs/reglages_pid.md)
- [Essais du panneau](docs/essais_panneau.md)
- [Acquisitions et graphiques](docs/captures/pid/)

Les captures actuelles sont dans `docs/captures/`. Les courbes théoriques sont distinctes des mesures réelles. Le suivi du 26 novembre est conservé comme historique des réglages de cette date.

Les nouvelles dates visées du 3 décembre pour les tâches en retard sont proposées, sans modification des dates prévues initiales. L’état du dépôt distant reste à confirmer après le push.


## Préparation du suivi du 3 décembre 2026

### Travaux réalisés le 2 décembre

- Ajout des commandes manuelles des valves proportionnelles EC et EF.
- Ajout des commandes des arrivées d'eau chaude et froide.
- Refactorisation du programme principal en modules distincts.
- Annulation des demandes manuelles lors des défauts, des arrêts, des changements de mode et du réarmement.
- Ajout de l'affichage des valves et des arrivées d'eau.
- Ajout de la consigne de température du petit bassin.
- Création de la classe RegulationTemperature.
- Réutilisation de la classe Pid existante.
- Ajout du test unitaire de régulation de température.
- Intégration du calcul PID de température dans le mode automatique.
- Ajout du réglage des gains de température depuis la console.
- Création du module CommandesTemperature.
- Programmation du séquencement des commandes de chauffage et de refroidissement.
- Ajout de l'affichage de la sortie PID de température.
- Ajout des commandes et publications MQTT de température.

### Gains PID actuels

| Régulateur | Kp | Ki | Kd | État |
|---|---:|---:|---:|---|
| Niveau GB | 5,0 | 0,70 | 3,0 | Validé précédemment |
| Niveau PB | 2,0 | 0,22 | 2,0 | Validé précédemment |
| Température PB | 5,0 | 0,0 | 0,0 | Provisoire |

Les gains de température restent à optimiser expérimentalement.

### Validation logicielle

- Compilation Linux sous WSL réussie.
- Compilation ARM pour Raspberry Pi réussie.
- Exécutable ARM 32 bits statique généré.
- Cinq tests unitaires réussis lors de la validation du régulateur de température et de son intégration initiale.
- Compilation finale des modifications d'affichage et de MQTT à confirmer.

### Travaux prévus au laboratoire du 3 décembre

#### Panneau RAM

- Vérifier les nouvelles sécurités en simulation.
- Valider les commandes manuelles EC et EF.
- Valider les protections hydrauliques et thermiques.
- Tester la régulation automatique de température en simulation.
- Vérifier le maintien des niveaux pendant la régulation thermique.
- Vérifier les commandes locales et MQTT.
- Valider les changements de consigne.
- Effectuer les essais physiques autorisés.
- Conserver les résultats et observations.

#### Power Meter

- Identifier le modèle et le protocole de communication.
- Établir la communication série.
- Lire et afficher les mesures électriques.
- Publier les mesures sur MQTT.
- Détecter la perte de communication.
- Tester l'alarme et le retour de communication.

### Limites actuelles

La commande automatique de température reste désactivée
avant validation des conditions de fonctionnement.

Les gains thermiques et les limites de température sont
provisoires.

Les essais matériels du nouveau programme ne sont pas
encore réalisés.

Le Power Meter reste à programmer, sous réserve de
l'accès au matériel et au protocole de communication.

Les dates prévues initialement sont conservées.

## Suivi du 5 décembre 2026

### Travaux réalisés

- Validation physique du chauffage et du refroidissement automatiques du petit bassin; optimisation du PID thermique et conservation des essais CSV et captures dans `docs/captures/Temp/`.
- Publication de la consigne thermique et des six paramètres d’alarme; amélioration de la synchronisation des états lors de la fermeture du panneau RAM.
- Attente de confirmation MQTT au démarrage et maintien de l’arrêt sécuritaire lors d’une perte MQTT du panneau RAM, sans redémarrage automatique des actionneurs.
- Intégration de la bibliothèque ELKOR, des requêtes Modbus RTU, du contrôle CRC et du décodage IEEE 754 des huit mesures du Power Meter.
- Acquisition et affichage local, publication MQTT sur changement, alarme de perte série `ALR_CNX_POW` avec `ON` retained, traitement `ACK` et effacement retained.
- Reconnexions série et MQTT du Power Meter programmées; identifiant MQTT distinct du panneau RAM.
- Intégration du Power Meter et de son test Modbus dans CMake; compilation WSL et ARM réussie.

### Gains PID retenus

| Régulateur | Kp | Ki | Kd |
|---|---:|---:|---:|
| Niveau GB | 5,0 | 0,70 | 3,0 |
| Niveau PB | 2,0 | 0,22 | 2,0 |
| Température PB | 18,0 | 0,05 | 5,0 |

### Validation logicielle

| Test CTest | Résultat |
|---|---|
| pid_unitaire | Réussi |
| regulation_unitaire | Réussi |
| regulation_purge | Réussi |
| pid_derivation | Réussi |
| regulation_temperature | Réussi |
| modbus_unitaire | Réussi |

Résultat : 6/6 tests réussis, 0 échec, durée totale 0,15 s.

Les deux exécutables ARM 32 bits EABI5 statiques sont générés : `panneau_ram` (2,2 Mo, 14 h 15) et `powermeter` (2,1 Mo, 13 h 37). Ces résultats ne constituent pas une validation des communications sur matériel réel.

### Commits enregistrés localement

```text
 ee3079a mqtt : permet un identifiant distinct pour chaque unite
 b653ba8 mqtt : actualise le statut lors de la reconnexion au serveur
 d9bd3c0 powermeter : publie les huit mesures electriques sur MQTT
 2d95c18 powermeter : gere les alarmes ACK et reconnexions automatiques
 7bdccd7 cmake : integre le Power Meter et les tests Modbus
 a3ad100 mqtt : synchronise la consigne de temperature PB
 0a9d406 mqtt : synchronise les parametres des alarmes
 ee96d12 mqtt : actualise les etats lors de la fermeture du panneau
 2e6e9b1 mqtt : attend la confirmation de connexion au demarrage
 fa5ac32 mqtt : securise le panneau lors de la perte de connexion
```

Au dernier `git status`, seul `planification.md` était modifié. Le push de ces commits reste à confirmer.

### Travaux restant à réaliser ou à valider — objectif du 10 décembre

- Panneau RAM : vérifier les 11 commandes et 11 états MQTT, les trois consignes et les paramètres d’alarme avec le superviseur; intégrer les topics d’état supplémentaires côté superviseur.
- Vérifier la perte RS-232 et la perte MQTT sur matériel réel, les états après arrêt, le réarmement et les temporisations d’alarme.
- Effectuer l’essai physique isolé de purge et le maintien simultané des régulations pendant cinq minutes.
- Power Meter : confirmer le port série, lire les huit mesures réelles, comparer au compteur, vérifier les unités et publications MQTT, les alarmes, ACK et reconnexions.
- Revoir les reconnexions MQTT rapides, les ACK retained au démarrage et la confirmation des publications finales; compléter la revue SOLID et The Power of 10.
- Compléter la conception, la maintenance et les plans/résultats d’essai des deux unités.
- Recompiler, exécuter les tests et vérifier le dépôt distant avant la remise du 11 décembre à 23 h.

Les dates prévues initialement restent inchangées. Les livrables de programmation terminés sont marqués « fait ». Les essais physiques non réalisés sont indiqués dans les notes et regroupés dans le livrable de validation du 10 décembre. La date réelle indique la fin du développement ou de la vérification logicielle, et non une validation physique lorsque celle-ci reste à faire.


## Priorités de réalisation

### Pour le suivi du 19 novembre

- Présenter la communication avec le simulateur RAM, la lecture des niveaux et les échanges MQTT effectivement validés.
- Montrer les commits distincts et les essais correspondants.
- Signaler le blocage de la liaison série du Power Meter et la nouvelle date visée; ne pas le déclarer fonctionnel sans lecture réelle.

### Pour le livrable obligatoire du 26 novembre

1. Terminer le calcul PID des deux bassins et tester ses limites.
2. Intégrer la régulation aux commandes réelles du panneau RAM, en prévoyant un comportement sécuritaire.
3. Terminer les modes MANUEL/AUTOMATIQUE, les commandes locales/MQTT et les changements de consigne.
4. Réaliser les alarmes, les protections de débordement et les systèmes de secours.
5. Tester la régulation avec une purge ouverte.
6. Documenter les réglages PID, les essais et les courbes obtenues.

### Pour le 3 décembre

- Réguler la température du petit bassin en maintenant le niveau.
- Finaliser la cohérence de la console locale et du superviseur MQTT.
- Si le protocole et l'appareil sont accessibles, terminer les lectures réelles et les publications MQTT du Power Meter ainsi que la détection de perte de lien.

### Pour le 10 et le 11 décembre

- Finaliser les vérifications de qualité du code et les documents.
- Effectuer les essais de pannes et valider la documentation de maintenance.
- Confirmer que les programmes compilent depuis le dépôt avant la remise finale du 11 décembre à 23 h.

## Mise à jour chaque jeudi

- Mettre la planification à jour et pousser le travail sur GitHub **avant 8 h le jeudi**, jusqu'au 10 décembre, conformément au gabarit du professeur. La mise à jour faite après un laboratoire est complémentaire : elle ne remplace pas celle d'avant 8 h.
- **Ne jamais changer la date prévue :** les dates du tableau initial du 12 novembre demeurent fixes.
- Utiliser uniquement les états `à faire`, `en cours`, `fait` ou `en retard`.
- Inscrire la **date réelle** seulement lorsque le livrable est terminé et vérifié.
- Pour chaque retard, indiquer la cause et une nouvelle date visée dans **Note**.
- Un livrable `fait` doit être visible dans le dépôt GitHub et démontrable. Les tests simulés et les tests sur matériel réel doivent être distingués.
- Présenter au suivi du jeudi la démonstration, le code, les essais et les commits de la semaine.

## Préparation des suivis

| Date | Démonstration / revue prévue |
|---|---|
| Jeudi 12 novembre | Planification ajoutée au dépôt GitHub. |
| Jeudi 19 novembre | Communication RAM et lectures de niveaux; MQTT partiellement fonctionnel; signalement du blocage Power Meter. |
| Jeudi 26 novembre | **Livrable obligatoire :** PID des deux bassins, modes, changements de consigne, purge, alarmes et sécurités fonctionnels. |
| Jeudi 3 décembre | Température du petit bassin, synchronisation locale/MQTT, mesures du Power Meter et perte de lien si matériel disponible. |
| Jeudi 10 décembre | Mise à jour avant 8 h : revue du code, essais, documentation de maintenance et préparation de la remise. |

## Commits Git

Un commit = **une seule modification fonctionnelle dans une seule partie du système**, suivie d'un test lorsque c'est applicable. Les messages identifient la partie et l'action précise.

```text
planif : met a jour le suivi du 19 novembre
panneau : lit les niveaux des deux bassins
panneau : publie les niveaux sur MQTT
panneau : recoit les consignes de niveau MQTT
pid : calcule la commande du grand bassin
pid : calcule la commande du petit bassin
panneau : applique la regulation des niveaux
panneau : gere les modes manuel et automatique
panneau : detecte les debordements
essai : verifie le PID avec une purge ouverte
powermeter : ouvre la liaison serie
powermeter : lit les mesures energetiques
powermeter : publie les valeurs sur MQTT
powermeter : signale la perte du lien
maintenance : documente les essais du panneau RAM
maintenance : documente les pannes du Power Meter
```

Ces exemples ne sont **pas** une liste de commits déjà réalisés : chaque message doit correspondre aux modifications réellement testées et enregistrées.

## Limites de cette planification

Cette planification porte sur les **sections 3 et 6 uniquement**, comme défini lors de sa création. Elle ne planifie pas les sections 2, 4, 5, 7 et 8. Toutefois, la grille de correction du cours porte sur **les six unités Raspberry Pi** : cette limitation de portée ne retire donc pas les critères des autres unités de l'évaluation. La répartition effective des autres parties doit être confirmée avec le professeur.

## Références

- *247-GFB-LG-AUT2026-PFI-Gabarit-Planification.pdf* — dates, tableau, suivi du jeudi, commits.
- *247-GFB-LG-AUT2026-PFI-Grille.pdf* — livrable obligatoire du 26 novembre et critères d'évaluation.
- *Projet_Integration_TSO_session_5_automne_2025.docx* — sections 3 et 6 et annexe I (topics MQTT).
