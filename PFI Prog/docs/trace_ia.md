
# Délimitation et traçabilité des modifications faites avec l'aide d'une IA

**Date :** 23 novembre 2026.

Le travail de départ est celui du dépôt fourni par l'étudiant. Cette version ajoute ou adapte les éléments suivants avec l'assistance d'une IA :

- `src/panneau/main.cpp` : commandes locales non bloquantes, changement mode/consignes/valves/pompe, réglages PID au clavier, abonnement facultatif aux états des purges, suppression de la limitation au seul simulateur, amorçage en état sûr, publication des états de valves et pompe, synchronisation MQTT supplémentaire, prise en compte du temps réel des itérations. Sections ajoutées commentées `DEBUT ... AVEC L'AIDE D'UNE IA` / `FIN ...` ; les changements ponctuels (par ex. les limites manuelles et la pompe) font aussi partie de cette intervention.
- `include/panneau/Pid.h`, `src/panneau/Pid.cpp` : réglage dynamique des gains et dérivée calculée sur la mesure.
- `include/panneau/RegulationBassins.h`, `src/panneau/RegulationBassins.cpp` : paramètres facultatifs de purge, fermeture à consigne atteinte si purge fermée, réduction du seuil d'activation de la pompe, réglages des gains par bassin.
- `include/commun/TopicsMqtt.h` : états MQTT des deux purges.
- `CMakeLists.txt` et `tests/test_regulation_purge.cpp`, `tests/test_pid_derivation.cpp` : nouveaux tests logiciels automatiques.
- `docs/reglages_pid.md`, `docs/essais_panneau.md`, `docs/maintenance_panneau.md`, ce fichier et `README.md` : mise à jour de la documentation.

**Important pour la remise :** les passages assistés doivent rester identifiables conformément au plan de cours. Revoir les changements et leurs raisons, vérifier la conformité avec les consignes du professeur et ne pas présenter les tests de simulateur ou les essais matériels comme réalisés tant qu'ils ne l'ont pas été. Aucun commit ni push Git n'a été effectué par l'assistant.

## Complément du 2 décembre 2026 — Refactorisation du panneau RAM

Les fichiers `src/panneau/main.cpp`, `CMakeLists.txt` et les nouveaux fichiers `.h` / `.cpp` suivants ont été restructurés avec assistance IA à partir du ZIP fourni par l'étudiant :

- `HistoriquePid` : initialisation et écriture CSV (36 colonnes conservées).
- `DemandesPanneau` : demandes partagées entre la console, MQTT et la boucle de contrôle.
- `CommunicationPanneau` : traitement des messages, cache et publication des états.
- `ConsolePanneau` : analyse des commandes, affichage et clavier.
- `CommandesManuelles` : commande des valves GB/PB/EC/EF, des arrivées d'eau et de la pompe.
- `GestionSecurites` : validation des niveaux, débordements, réarmement et alarmes de niveau.
- `CommandesAutomatiques` : application des commandes de niveau calculées par les PID existants.
- `ApplicationPanneau` : initialisation, orchestration de la boucle et arrêt.

Les gains des PID et la bibliothèque matérielle du professeur n'ont pas été modifiés. Les nouveaux fichiers portent des délimiteurs IA. Le code des arrivées d'eau EC/EF déjà présent dans le ZIP a été conservé, sans ajout de la régulation de température.

Vérification effectuée : compilation et édition de liens sur Linux avec un substitut local de Mosquitto (aucune communication réseau), quatre tests CTest réussis, test logiciel du traitement des commandes et du CSV. La compilation avec la vraie bibliothèque Mosquitto, la compilation ARM et les essais du programme refactorisé en simulation et sur le panneau réel restent à effectuer. Les résultats matériels historiques ne constituent pas une validation physique de cette nouvelle version. Aucun commit ou push n'a été effectué dans le dépôt de l'étudiant par l'assistant.


## Complément du 2 décembre 2026 — Régulation de température

Les modifications suivantes ont été réalisées avec
l'assistance de ChatGPT.

### Commandes et sécurités

- InterfacePanneau.h et InterfacePanneau.cpp :
  ajout des commandes EC/EF et mémorisation des
  dernières commandes acceptées des arrivées d'eau.

- DemandesPanneau.h et DemandesPanneau.cpp :
  ajout des demandes de température et centralisation
  de l'annulation des commandes manuelles.

- GestionSecurites.cpp :
  annulation des demandes lors des défauts et du
  réarmement.

- CommandesManuelles.cpp :
  intégration des commandes manuelles EC/EF et
  traitement des erreurs de commande.

### Régulation de température

- ControlePanneau.h et ControlePanneau.cpp :
  validation et mémorisation de la consigne thermique.

- RegulationTemperature.h et RegulationTemperature.cpp :
  utilisation de la classe Pid avec une sortie comprise
  entre -100 et +100 %. Répartition des commandes entre
  le chauffage et le refroidissement.

- CommandesTemperature.h et CommandesTemperature.cpp :
  application et séquencement des commandes des valves
  et arrivées d'eau chaude et froide.

- ApplicationPanneau.cpp :
  intégration du régulateur thermique, des conditions
  d'autorisation et des réinitialisations.

### Interface et communication

- ConsolePanneau.h et ConsolePanneau.cpp :
  commandes de température, réglage des gains et
  affichage des nouveaux paramètres.

- CommunicationPanneau.h et CommunicationPanneau.cpp :
  réception des commandes MQTT de température et
  publication des états des valves et arrivées EC/EF.

### Compilation et tests

- CMakeLists.txt :
  intégration des nouveaux modules et du test unitaire.

- tests/test_regulation_temperature.cpp :
  validation du chauffage, du refroidissement, des
  saturations, des mesures invalides et des gains.

### Vérifications et limites

Les compilations WSL et ARM ainsi que les cinq tests
unitaires ont été confirmés par l'étudiant lors de
l'intégration initiale du PID de température.

La compilation finale des dernières modifications
d'affichage et de MQTT reste à confirmer.

Les essais physiques, les protections thermiques et
hydrauliques ainsi que les gains de température restent
à valider.

La plage logicielle de 5 à 50 degrés Celsius et les
gains initiaux de température sont provisoires.

Aucune bibliothèque matérielle du professeur n'a été
modifiée.

Les modifications doivent être comprises et vérifiées
par l'étudiant. Les commits et les push sont effectués
par l'étudiant.
