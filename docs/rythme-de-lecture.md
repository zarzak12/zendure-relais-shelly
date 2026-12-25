# Pourquoi une lecture toutes les 5 secondes ?

**Parce que c'est Zendure qui décide quand il lit le compteur.** Ni le Shelly ni l'ESP32 ne peuvent lui envoyer une mesure : ils répondent quand il la demande. Avec un Shelly Pro 3EM, il la demande toutes les 5,3 secondes environ. Avec un HomeWizard P1, c'est toutes les 20 secondes.

L'objectif de départ était une réaction à la seconde. Voici tout ce qui a été essayé, et pourquoi le projet s'arrête à 5 secondes.

> Mesures faites le 24 décembre 2026 sur **une seule installation** : PowerHub monophasé, SolarFlow 4000 Mix Pro reliée en RS485, Shelly Pro 3EM en profil monophasé. Un autre matériel ou un autre firmware peut donner d'autres valeurs.

## Où passe le temps

| Étape | Durée | Qui décide |
|---|---|---|
| L'ESP32 lit le Shelly | Chaque seconde, en 0,04 s environ | Le relais |
| L'ESP32 répond à une lecture complète | 0,2 à 0,5 s | Le relais |
| **Attente jusqu'à la prochaine lecture de Zendure** | **0 à 5,3 s** | **Zendure** |
| La batterie change de puissance | 1 à 2 s | Zendure |

Une variation qui survient juste après une lecture attend donc presque tout le cycle. C'est ce qui explique des corrections en 3 à 8 secondes, et parfois plus quand Zendure saute un cycle.

## Résumé des essais

| Compteur vu par Zendure | Intervalle | Conclusion |
|---|---|---|
| Faux HomeWizard P1, API v1 | 20,1 s | Minuterie fixe |
| Faux HomeWizard P1, API v2 en envoi continu | Jamais utilisé | L'appareil Zendure reste sur l'API v1 |
| **Relais Shelly (ce projet)** | **5,3 à 5,7 s** | Presque 4 fois plus rapide que le P1 |
| Vrai Shelly, sans relais | 5,2 à 5,7 s entre deux corrections | Le relais ne ralentit rien |

## Les essais en détail

### 1. Faux HomeWizard P1, API v1

La première version de l'ESP32 imitait un HomeWizard P1. Le journal de la carte a montré 7 lectures de `/api/v1/data`, espacées de **20,1 s**.

Nous avons cherché ce qui pouvait changer ce rythme :

| Hypothèse | Essai | Résultat |
|---|---|---|
| La carte répond trop lentement | Réponse passée d'environ 1,2 s à 0,03 s | Toujours 20 s |
| L'application déclenche des lectures | Application fermée, puis ouverte | Toujours 20 s |
| Zendure demande un rythme à la carte | Lecture de toutes ses requêtes | Une seule page demandée, aucun réglage |

### 2. Faux HomeWizard P1, API v2

L'API v2 permet au compteur d'**envoyer** ses mesures par WebSocket, sans attendre d'être lu. L'ESP32 a donc été programmé pour l'imiter : HTTPS, appairage par bouton et envoi continu.

- Depuis un PC, une mesure arrivait toutes les **1,1 s** environ.
- L'application Zendure a accepté l'appairage.
- L'appareil Zendure, lui, n'a **jamais** essayé l'API v2. Même avec l'API v1 coupée et le compteur ajouté de nouveau, il a continué à demander `/api/v1/data` toutes les 20 s.

Le blocage vient donc de l'appareil Zendure, pas de la carte. Cette piste a été abandonnée.

### 3. Relais Shelly

L'ESP32 a pris l'adresse du Shelly. Zendure l'a lu aussitôt, avec `GET /rpc/Shelly.GetStatus`.

- **Premier essai :** de 1,8 à 8,2 s entre deux lectures. Home Assistant interrogeait la même adresse et bloquait la carte, qui ne gérait qu'une connexion à la fois.
- **Après correction, avec plusieurs connexions possibles :** **5,5 s** en moyenne sur 20 lectures, 5,7 s au maximum.
- **En service :** environ **5,3 s**, de façon régulière. La version ESPHome donne la même valeur, 5,2 s en moyenne.

Les intervalles de 1,8 s du début ne se sont jamais reproduits. Ce n'est donc pas un rythme sur lequel compter.

### 4. Vrai Shelly, sans relais

Pour savoir si le relais ralentissait quelque chose, le vrai Shelly a repris sa place. Le firmware du Shelly ne permet pas de voir ses lecteurs : nous avons donc mesuré les **corrections de la batterie** pendant des variations d'environ 400 à 1200 W.

- L'intervalle le plus court est de **5,2 s**, et les plus courants de 5,2 à 5,7 s.
- D'autres sont d'environ 11 ou 17 s : Zendure a sauté une ou deux corrections.
- Les quatre variations les plus nettes ont été corrigées en 3 à 8 s.

C'est le même rythme qu'avec le relais. Le lien avec les lectures est ici **déduit** des corrections, pas observé directement.

### 5. Commander la batterie directement

Un ancien script, exécuté dans le Shelly, envoyait ses ordres à la batterie sans passer par le HEMS. Il était réglé pour décider **chaque seconde** (réglage lu dans son code, vitesse réelle non mesurée ici).

Quand le RS485 est branché, le PowerHub **annule ces ordres en 1 à 4 s** environ. Pour garder le contrôle, il faudrait débrancher le RS485 et perdre le secours de la maison en cas de coupure. C'est justement ce que ce projet veut éviter.

## Est-ce gênant ?

- **Pour la charge de nuit, non.** Lors de l'essai à 2000 W, la batterie est restée stable à environ 1950 W.
- **En journée, l'effet est faible.** Corriger 2000 W en 5 s au lieu de 1 s représente environ 2 Wh. Même avec 100 variations de ce type par jour, cela fait environ 0,2 kWh.

## Ce qu'on ne sait pas

- **Pourquoi Zendure a choisi 5 et 20 secondes.** Son firmware n'est pas public et nous n'avons trouvé aucun réglage.
- **Le rythme avec le compteur intégré du PowerHub.** Il n'a pas encore été mesuré.
- **Ce que feront les prochains firmwares.** Si Zendure lit un jour plus souvent, le relais suivra : il a déjà une nouvelle mesure chaque seconde.

## Vérifier chez toi

Ouvre la page de la carte, partie « Réponses à Zendure ». À 5,3 s d'intervalle, tu dois voir 11 à 12 requêtes par minute. Une valeur nettement plus basse indique plutôt un problème de Wi-Fi ou de compteur choisi dans l'application.
