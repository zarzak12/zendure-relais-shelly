# Page web et adresses de la carte

La page s'ouvre sur `http://ADRESSE_RELAIS/`. Elle montre la mesure réelle et celle vue par Zendure, l'état de la batterie, les commandes et les **réponses à Zendure** sur 1 h ou 24 h : requêtes par minute, temps de réponse et taux d'échec.

Un échec est compté quand Zendure n'a pas reçu la mesure : Shelly muet, demande refusée ou réponse non partie. Une demande perdue avant d'arriver à la carte ne peut pas être comptée : elle apparaît comme un creux dans les barres.

## Lecture, sans clé

| Adresse | Contenu |
|---|---|
| `/etat` | État complet en JSON |
| `/historique` | Puissances des 10 dernières minutes |
| `/zendure?h=1` ou `?h=24` | Statistiques des réponses à Zendure |
| `/journal` | Dernières connexions et événements |
| `/shelly`, `/rpc/…` | Réponses du Shelly, lues par Zendure |

## Commandes, avec la clé

Requêtes `POST`, avec la clé dans l'en-tête `X-Cle`.

| Adresse | Effet |
|---|---|
| `/charge?w=2000&max=9000&soc=100&min=60` | Lance une charge |
| `/charge?stop=1` | Arrête la charge |
| `/relais?permanent=1` | Relais permanent |
| `/relais` | Relais pendant 15 minutes |
| `/relais?stop=1` | Arrête le relais et redémarre la carte |
| `/redemarrer` | Redémarre la carte |

Limites : `w` jusqu'à 4000, `max` de 1000 à 9000, `soc` de 10 à 100, `min` de 1 à 480.

La carte envoie tout en clair : garde-la sur ton réseau local. `/shelly` et `/journal` contiennent l'identifiant du Shelly et des adresses : masque-les avant de les partager.
