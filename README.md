# Relais Zendure : charger la batterie depuis Home Assistant, sans couper le HEMS

[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-compatible-18BCF2?logo=homeassistant&logoColor=white)](https://www.home-assistant.io/)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.12%2B-000000?logo=esphome&logoColor=white)](https://esphome.io/)
[![ESP32-S3](https://img.shields.io/badge/ESP32--S3-ESP--IDF-E7352C?logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs/esp32-s3)
[![Licence MIT](https://img.shields.io/badge/licence-MIT-green)](LICENSE)

Un petit ESP32 se place entre un compteur **Shelly Pro 3EM** et une installation **Zendure** (PowerHub et batterie SolarFlow).
Zendure lit l'ESP32 à la place du Shelly. En temps normal, il reçoit la vraie mesure. Pour charger la batterie la nuit, l'ESP32 modifie seulement la puissance affichée, et Zendure charge de lui-même.

**Le HEMS reste actif, le câble RS485 reste branché, et il n'y a rien à changer dans l'application la veille d'une charge.**

```mermaid
flowchart LR
  S[Shelly Pro 3EM<br/>mesure du réseau] -- "câble, chaque seconde" --> R[ESP32<br/>relais]
  Z[Zendure<br/>HEMS] -- "lit le compteur, toutes les 5 s environ" --> R
  B[Batterie<br/>API locale] -- "puissance et niveau" --> R
  HA[Home Assistant] -- "ordre de charge" --> R
  R -- "capteurs, alertes" --> HA
```

## Pourquoi ce projet

Avec une offre comme Tempo, on veut remplir la batterie pendant la nuit qui précède un jour cher. Le HEMS de Zendure gère très bien l'équilibre avec le réseau, mais le piloter depuis Home Assistant oblige en général à le désactiver. Ici, on ne commande jamais la batterie : on change ce que Zendure *voit*, et sa propre régulation fait le reste.

## Ce que ça fait

- **Relais permanent** : en dehors des charges, les mesures du Shelly sont transmises telles quelles.
- **Charge depuis le réseau** : puissance de la batterie hors consommation de la maison (2000 W par exemple), niveau à atteindre et durée.
- **Limite pour la maison** : la charge baisse quand la puissance totale approche du maximum choisi (9000 W au plus).
- **Batterie gardée pleine** : une fois le niveau atteint, elle ne se décharge pas avant la fin prévue.
- **Reprise après redémarrage** : une charge en cours reprend toute seule.
- **Coupure de courant** : détectée par la carte, qui met la charge en pause et prévient Home Assistant.
- **Page web** : mesures en direct, commandes, courbes, temps de réponse, requêtes et échecs.
- **Home Assistant** : entités ESPHome, blueprint de charge Tempo, alertes et retour automatique au vrai Shelly si l'ESP32 tombe en panne.

## Pourquoi toutes les 5 secondes, et pas chaque seconde ?

C'est Zendure qui choisit quand il lit le compteur ; la carte ne peut que lui répondre. Elle a pourtant une mesure neuve chaque seconde.

| Compteur vu par Zendure | Intervalle mesuré |
|---|---|
| Faux HomeWizard P1 | 20,1 s |
| **Relais Shelly (ce projet)** | **environ 5,3 s** |
| Vrai Shelly, sans relais | 5,2 à 5,7 s entre deux corrections |

Le relais ne ralentit donc rien. Tous les essais, y compris ceux qui ont échoué, sont décrits dans [Pourquoi une lecture toutes les 5 secondes ?](docs/rythme-de-lecture.md)

## Matériel

| Élément | Remarque |
|---|---|
| ESP32-S3 | 4 Mo de mémoire flash ou plus |
| Shelly Pro 3EM | En profil monophasé (voies `EM1`), relié **par câble réseau** et déjà ajouté dans l'application Zendure |
| Zendure | Mis au point avec un PowerHub monophasé et une SolarFlow 4000 Mix Pro |
| Home Assistant | Avec ESPHome 2026.12 ou plus récent |

## Documentation

1. [Comment ça marche](docs/fonctionnement.md)
2. [Pourquoi une lecture toutes les 5 secondes ?](docs/rythme-de-lecture.md)
3. [Installation](docs/installation.md)
4. [Page web et adresses de la carte](docs/page-web.md)
5. [Dépannage](docs/depannage.md)

## Contenu du dépôt

```
esphome/
  relais-zendure.yaml              configuration ESPHome
  secrets.example.yaml             modèle des secrets
  components/relais_zendure/       composant C++ et page web
homeassistant/
  configuration-a-ajouter.yaml     commandes de charge (rest_command)
  blueprints/                      charge de nuit selon la couleur Tempo
  packages/zendure_surveillance.yaml   alertes et retour au vrai Shelly
  packages/zendure_delestage.yaml      exemple de délestage pendant une coupure
```

Toutes les adresses `192.0.2.x` sont des **exemples** à remplacer par les tiennes.

## État du projet

| Point | État |
|---|---|
| Relais permanent, lecture par Zendure | En service |
| Charge d'essai de quelques minutes à 2000 W | Validée |
| Détection d'une coupure, retour au vrai Shelly | Essayés avec une première version Arduino, même logique |
| Statistiques de réponse sur la page | Installées, pas encore vues avec de vraies requêtes de Zendure |
| Nuit de charge complète, limite de 9000 W | Calculs testés, pas encore observés en réel |
| Délestage (`zendure_delestage.yaml`) | Exemple, pas encore essayé en réel |

## Avertissements

- Projet personnel, **sans lien avec Zendure ni Shelly**. À utiliser à tes risques.
- La limite de puissance est un réglage logiciel. **Elle ne remplace pas une protection électrique** : adapte-la à ton abonnement et à ton installation.
- Le fonctionnement dépend de la façon dont Zendure lit le compteur. Une mise à jour de Zendure peut le casser.
- Si le relais s'arrête sans que le vrai Shelly reprenne sa place, la batterie reste figée sur sa dernière puissance. Installe la surveillance.
- La page web est en HTTP simple : ne l'expose jamais sur Internet.

## Licence

[MIT](LICENSE) : utilisation, modification et partage libres, en gardant la mention de l'auteur. Sans garantie.
