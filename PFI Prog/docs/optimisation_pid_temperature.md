# Optimisation du PID de température — Panneau RAM

**PFI — Programmation temps réel | 5 décembre 2026**

Document préparé avec l'aide d'une IA à partir des mesures expérimentales.

## 1. Objectif

Réguler la température du petit bassin (PB) tout en maintenant la régulation des niveaux GB et PB. Selon l'énoncé du projet (section 3, pages 11–12), les consignes sont accessibles localement et par MQTT. En automatique, le PID thermique module les valves proportionnelles d'eau chaude (EC) et froide (EF). Les deux arrivées sont normalement autorisées; les protections globales demeurent prioritaires. L'annexe VII (p. 36) présente une calibration PB de 5 à 50 °C, sans certifier les limites physiques de sécurité. La précision de niveau demandée est de ±1 point de pourcentage.

## 2. Méthode expérimentale

Les essais ont été effectués sur le panneau réel. Les CSV sont créés automatiquement dans `logs/` et numérotés à chaque démarrage. Les copies originales sont conservées dans `captures/Temp/`. On analyse uniquement les lignes où `pid_temp_autorise=1`. Le temps est ramené à zéro à la première mesure active; la durée est l'écart entre la première et la dernière mesure active. L'erreur absolue moyenne (EAM) est la moyenne de |consigne − température| sur les mesures actives. La conformité des niveaux est la proportion de mesures à ±1 point de leur consigne, et non une garantie de stabilité continue. Les états d'arrivée sont des commandes acceptées, pas des mesures physiques indépendantes.

| Essai | Mesures totales | Mesures actives | Gains Kp / Ki / Kd | Consigne thermique | Durée active |
|---|---:|---:|---|---:|---:|
| 01 | 462 | 424 | 18 / 0.25 / 5 | 20 °C | 437.3 s |
| 02 | 7 | 0 | — | — | — |
| 03 | 999 | 0 | — | — | — |
| 04 | 606 | 504 | 18 / 0.05 / 5 | 20 °C | 520.0 s |
| 05 | 450 | 400 | 5 / 0 / 0 | 21 °C | 412.3 s |

Les essais 02 et 03 sont exclus de la comparaison thermique car aucune mesure active n'est enregistrée. Les consignes GB/PB sont de 10 % pendant chacun des trois essais actifs.

## 3. Résultats

| Indicateur | Essai 01 | Essai 04 | Essai 05 |
|---|---:|---:|---:|
| Température initiale | 22,98 °C | 21,72 °C | 20,22 °C |
| Température minimale | 17,84 °C | 19,79 °C | 20,06 °C |
| Température maximale | 23,51 °C | 21,92 °C | 22,05 °C |
| Température finale | 21,67 °C | 19,79 °C | 22,05 °C |
| Erreur finale absolue | 1,67 °C | 0,21 °C | 1,05 °C |
| EAM thermique | 1,53 °C | 1,02 °C | 0,55 °C |
| GB dans ±1 point | 66,04 % | 71,23 % | 65,75 % |
| PB dans ±1 point | 61,32 % | 90,48 % | 53,25 % |
| Niveau minimal PB | 1,86 % | 6,15 % | 1,43 % |

![Comparaison des erreurs thermiques](captures/Temp/comparaison_temperature.png)

### Essai 01 — 18 / 0,25 / 5

Le PID refroidit puis réchauffe le PB automatiquement. La température descend à 17,84 °C pour une consigne de 20 °C, soit un sous-dépassement de 2,16 °C. Elle remonte ensuite au-dessus de la consigne. L'action intégrale élevée et l'inertie thermique sont des explications plausibles aux oscillations. Le niveau PB descend à 1,86 %.

![Mesures de l'essai 01](captures/Temp/essai_01.png)

### Essai 04 — 18 / 0,05 / 5

Le Ki est réduit de 80 %, sans changer Kp et Kd. La température converge plus progressivement et termine à 19,79 °C pour 20 °C. L'erreur finale est de 0,21 °C et le PB se trouve dans la tolérance de niveau sur 90,48 % des mesures actives. Le niveau minimal est de 6,15 %. Ce réglage offre le meilleur compromis observé entre précision finale et stabilité hydraulique.

![Mesures de l'essai 04](captures/Temp/essai_04.png)

### Essai 05 — 5 / 0 / 0

Le correcteur proportionnel seul donne une erreur moyenne plus faible, mais avec une consigne différente (21 °C) et un écart initial plus faible. La température continue à augmenter après le franchissement de la consigne et termine à 22,05 °C. Le niveau PB descend à 1,43 %. Ce réglage n'est pas retenu.

![Mesures de l'essai 05](captures/Temp/essai_05.png)

## 4. Réglage retenu

| Régulation | Kp | Ki | Kd |
|---|---:|---:|---:|
| GB (réglage précédent) | 5 | 0,70 | 3 |
| PB (réglage précédent) | 2 | 0,22 | 2 |
| Température PB | **18** | **0,05** | **5** |

Entre les essais 01 et 04, l'EAM thermique diminue de 33,4 %. La température initiale et la durée diffèrent; cette comparaison ne permet pas d'attribuer toute l'amélioration au Ki. La stabilité à long terme et le maintien continu des niveaux à ±1 point ne sont pas démontrés. Les trois essais actifs ne présentent aucun indicateur d'alarme, de débordement ou d'arrêt logiciel actif dans les lignes analysées. Les deux arrivées ont été enregistrées comme ouvertes (commandes acceptées) pendant toutes ces lignes. Cela ne constitue pas une validation exhaustive des sécurités physiques.

## 5. Intégration et conclusion

Les gains thermiques retenus sont inscrits dans le constructeur de `RegulationTemperature.cpp`. Le test unitaire thermique configure explicitement ses gains de référence pour rester indépendant du réglage de production. Les compilations WSL et ARM et les cinq tests unitaires sont réussis selon le retour de l'équipe. L'optimisation thermique est terminée pour le projet; aucun nouvel essai de réglage n'est prévu. La validation finale de la synchronisation MQTT et les autres exigences du PFI restent distinctes de cette optimisation.

Données : [synthèse numérique](captures/Temp/synthese_temperature.csv) et fichiers originaux [01](captures/Temp/pid_temperature_essai_01.csv), [02](captures/Temp/pid_temperature_essai_02.csv), [03](captures/Temp/pid_temperature_essai_03.csv), [04](captures/Temp/pid_temperature_essai_04.csv), [05](captures/Temp/pid_temperature_essai_05.csv).
